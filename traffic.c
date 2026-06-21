                                                               
                                                           
                                   
  
                    
                              
                                                            
                                                     
                                                      
                                                              
                                                                 
                                                                
  
                                  
                                                           
                                                          
                                                                  

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include "traffic.h"
#include "common.h"
#include "output.h"
#include "ipc.h"

                                                                   
#define _RST   "\033[0m"
#define _BOLD  "\033[1m"
#define _DIM   "\033[2m"
#define _BRED  "\033[91m"
#define _BGRN  "\033[92m"
#define _BYLW  "\033[93m"
#define _BBLU  "\033[94m"
#define _BCYN  "\033[96m"
#define _BWHT  "\033[97m"
#define _MAG   "\033[35m"

                                                                    
typedef enum {
    FLOW_ANY = 0,                                                       
    FLOW_NS  = 1,                                                      
    FLOW_EW  = 2                                                       
} FlowDir;

                                                                     
pthread_mutex_t intersection_lock;                                                  
static pthread_cond_t  intersection_cond;
int             g_pipe_write_fd    = -1;                                           
static int      g_emergency_active = 0;
static int      g_active_crossings = 0;
static int      g_bus_queued       = 0;
static FlowDir  current_flow       = FLOW_ANY;

                                                                      
static pthread_mutex_t intersection_lock_1;
static pthread_cond_t  intersection_cond_1;
static int             g_pipe_write_fd_1    = -1;
static int             g_emergency_active_1 = 0;
static int             g_active_crossings_1 = 0;
static int             g_bus_queued_1       = 0;
static FlowDir         current_flow_1       = FLOW_ANY;

                                                                   
typedef struct {
    pthread_mutex_t *lock;
    pthread_cond_t  *cond;
    int             *pipe_fd;
    int             *emerg;
    int             *active;
    int             *bus_q;
    FlowDir         *flow;
} TSlot;

static TSlot s0 = {
    &intersection_lock,  &intersection_cond,
    &g_pipe_write_fd,    &g_emergency_active,
    &g_active_crossings, &g_bus_queued, &current_flow
};
static TSlot s1 = {
    &intersection_lock_1, &intersection_cond_1,
    &g_pipe_write_fd_1,   &g_emergency_active_1,
    &g_active_crossings_1,&g_bus_queued_1, &current_flow_1
};

                                                                       
static TSlot *get_slot(const Vehicle *v)
{
    Intersection *isc = (Intersection *)v->intersection;
    return (isc && isc->name[1] == '1') ? &s1 : &s0;
}

                                                         
static TSlot *get_slot_by_name(const char *name)
{
    return (name && name[1] == '1') ? &s1 : &s0;
}

                                                                 
                                                               
                                                                    
static FlowDir vehicle_flow(const Vehicle *v)
{
    if (strcmp(v->destination, "STRAIGHT") != 0)
        return FLOW_ANY;
    if (strcmp(v->origin, "NORTH") == 0 || strcmp(v->origin, "SOUTH") == 0)
        return FLOW_NS;
    if (strcmp(v->origin, "EAST") == 0 || strcmp(v->origin, "WEST") == 0)
        return FLOW_EW;
    return FLOW_ANY;
}

                                                                 
                                               
                                                                    
static int can_join(const Vehicle *v, TSlot *S)
{
    if (*S->active == 0)    return 1;
    if (*S->emerg)          return 0;
    FlowDir vf = vehicle_flow(v);
    if (vf == FLOW_ANY)     return 0;
    if (vf == *S->flow)     return 1;
    return 0;
}

                                                                 
                                          
                                                                    
void clear_intersection(void)
{
    debug_log("[ALERT] CLEARING PATH FOR EMERGENCY VEHICLE");
}

                                                                 
                                                           
                                                                    
void init_traffic(const char *name)
{
    TSlot *S = get_slot_by_name(name);
    pthread_mutex_init(S->lock, NULL);
    pthread_cond_init(S->cond, NULL);
    debug_log("[TRAFFIC] Intersection mutex + condvar initialised.");
}

                                                                 
                                                           
                                                                    
void destroy_traffic(const char *name)
{
    TSlot *S = get_slot_by_name(name);
    pthread_cond_destroy(S->cond);
    pthread_mutex_destroy(S->lock);
    debug_log("[TRAFFIC] Intersection mutex destroyed.");
    debug_log("[TRAFFIC] Intersection condvar destroyed.");
}

                                                                 
                   
                                                          
                                                           
                                                              
                                                           
                                                                  
                                                 
                                                                    
void request_crossing(Vehicle *v)
{
    TSlot       *S   = get_slot(v);
    Intersection *isc = (Intersection *)v->intersection;
    const char   *iname = isc ? isc->name : "???";

    debug_log("[TRAFFIC] V%02d %s requesting crossing from %s -> %s", v->id, v->type, v->origin, v->destination);

    pthread_mutex_lock(S->lock);

                                                                    
    if (v->priority == 3) {

        while (*S->active > 0) {
            debug_log("V%02d (EMERGENCY) waiting for drain (%d active)", v->id, *S->active);
            clear_intersection();
            pthread_cond_wait(S->cond, S->lock);
        }

        *S->emerg  = v->id;
        *S->active = 1;
        *S->flow   = FLOW_ANY;

                debug_log("EMERGENCY PREEMPTION: Vehicle V%02d %s priority=%d origin=%s dest=%s", v->id, v->type, v->priority, v->origin, v->destination);

                                                                             
        int pfd = isc ? isc->pipe_write_fd : g_pipe_write_fd;
        if (pfd >= 0) {
            PipeMessage msg;
            memset(&msg, 0, sizeof(msg));
            strncpy(msg.from,  iname,           sizeof(msg.from)  - 1);
            strncpy(msg.type,  "EMERGENCY_ALERT",sizeof(msg.type)  - 1);
            msg.vehicle_id = v->id;
            debug_log("[IPC SEND] fd=%d EMERGENCY_ALERT from %s for V%02d", pfd, iname, v->id);
            send_pipe_message(pfd, msg);
        }

            debug_log("[SIGNAL] [R] %s ALL -> RED", iname);

                      
        if (g_gui_hooks.on_signal)
            g_gui_hooks.on_signal(iname, "ALL", "RED");
        if (g_gui_hooks.on_ipc_send)
            g_gui_hooks.on_ipc_send(iname, 1, v->id);
        if (g_gui_hooks.on_cross)
            g_gui_hooks.on_cross(iname, v);

                                                                    
    } else if (v->priority == 2) {

        (*S->bus_q)++;

        while (*S->emerg || !can_join(v, S)) {
                                 debug_log("[TRAFFIC] V%02d %s (BUS): holding - emergency=%d, active=%d", v->id, v->type, *S->emerg, *S->active);
            pthread_cond_wait(S->cond, S->lock);
        }

        (*S->bus_q)--;
        (*S->active)++;
        if (*S->active == 1)
            *S->flow = vehicle_flow(v);

         static const char *arm_names[] = {"N", "S", "W", "E"};
         int arm_idx = traffic_origin_arm(v->origin);
         const char *arm_str = arm_names[arm_idx & 3];

         debug_log("[BUS] BUS PRIORITY CROSSING: V%02d %s prio=%d arm=%s active=%d origin=%s dest=%s", v->id, v->type, v->priority, arm_str, *S->active, v->origin, v->destination);
         debug_log("[SIGNAL] [G] %s %s -> GREEN", iname, arm_str);

         if (g_gui_hooks.on_signal)
             g_gui_hooks.on_signal(iname, arm_str, "GREEN");
        if (g_gui_hooks.on_cross)
            g_gui_hooks.on_cross(iname, v);

                                                                    
    } else {

        while (*S->emerg || *S->bus_q > 0 || !can_join(v, S)) {
                                 debug_log("[TRAFFIC] V%02d %s (NORMAL): holding - emergency=%d, bus_q=%d, active=%d", v->id, v->type, *S->emerg, *S->bus_q, *S->active);
            pthread_cond_wait(S->cond, S->lock);
        }

        (*S->active)++;
        if (*S->active == 1)
            *S->flow = vehicle_flow(v);

         static const char *arm_names[] = {"N", "S", "W", "E"};
         int arm_idx2 = traffic_origin_arm(v->origin);
         const char *arm_str2 = arm_names[arm_idx2 & 3];

         debug_log("[CAR] NORMAL CROSSING GRANTED: V%02d %s prio=%d arm=%s active=%d origin=%s dest=%s", v->id, v->type, v->priority, arm_str2, *S->active, v->origin, v->destination);
         debug_log("[SIGNAL] [G] %s %s -> GREEN", iname, arm_str2);

         if (g_gui_hooks.on_signal)
             g_gui_hooks.on_signal(iname, arm_str2, "GREEN");
        if (g_gui_hooks.on_cross)
            g_gui_hooks.on_cross(iname, v);
    }

    pthread_mutex_unlock(S->lock);

    debug_log("----- end request_crossing for V%02d -----", v->id);
}

                                                                 
                  
                                                            
         
                                                                    
void finish_crossing(Vehicle *v)
{
    TSlot       *S   = get_slot(v);
    Intersection *isc = (Intersection *)v->intersection;

    pthread_mutex_lock(S->lock);

    (*S->active)--;

    if (v->priority == 3) {
        *S->emerg = 0;
        debug_log("[TRAFFIC] Emergency V%02d cleared intersection (active now=%d)", v->id, *S->active);

        int pfd = isc ? isc->pipe_write_fd : g_pipe_write_fd;
        if (pfd >= 0) {
            PipeMessage msg;
            memset(&msg, 0, sizeof(msg));
            strncpy(msg.from,  isc ? isc->name : "F10", sizeof(msg.from)  - 1);
            strncpy(msg.type,  "CLEAR",                  sizeof(msg.type)  - 1);
            msg.vehicle_id = v->id;
            debug_log("[IPC SEND] fd=%d CLEAR from %s for V%02d", pfd, isc ? isc->name : "F10", v->id);
            send_pipe_message(pfd, msg);
        }

        if (g_gui_hooks.on_ipc_send)
            g_gui_hooks.on_ipc_send(isc ? isc->name : "F10", 0, v->id);
        if (g_gui_hooks.on_done)
            g_gui_hooks.on_done(isc ? isc->name : "F10", v);
    }

    if (*S->active == 0)
        *S->flow = FLOW_ANY;

    pthread_cond_broadcast(S->cond);

    pthread_mutex_unlock(S->lock);
}
