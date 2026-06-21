#ifndef COMMON_H
#define COMMON_H

                                                               
                                                      
                                            
                          
                                                                  

#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <signal.h>

                                                                   
#define NUM_VEHICLES   15                                            
#define PARKING_SPOTS  10                                            
#define QUEUE_LIMIT     5                                            
#define PARK_STAY_SECS  2                                            

                                                                   
typedef struct {
    int    id;                                                       
    char   type[16];                                                 
                                                                     
    char   origin[8];                                                
    char   destination[12];                                          
    int    priority;                                                 
    time_t arrival_time;                                             

                                                                     
    void  *intersection;                                             
} Vehicle;

                                                                   
typedef struct {
    sem_t spots;                                                     
    sem_t wait_queue;                                                
    int   spot_count;                                                
    int   queue_limit;                                               
} ParkingLot;

                                                                   
typedef struct {
    char        name[8];                                             
    ParkingLot *lot;                                                 
    int         pipe_write_fd;                                       
    int         pipe_read_fd;                                        
} Intersection;

                                                                   
typedef struct {
    char from[8];                                                    
    char type[20];                                                   
    int  vehicle_id;
} PipeMessage;

                                                                    
extern volatile sig_atomic_t running;

                                                                    
void request_crossing(Vehicle *v);

                                                                  
void send_pipe_message(int fd, PipeMessage msg);

                                                                    
                                                                    
                                                                    
typedef struct {
    void (*on_spawn)   (const char *isc, const Vehicle *v);
    void (*on_cross)   (const char *isc, const Vehicle *v);                         
    void (*on_done)    (const char *isc, const Vehicle *v);                         
    void (*on_park)    (const char *isc, const Vehicle *v);
    void (*on_unpark)  (const char *isc, const Vehicle *v);
    void (*on_signal)  (const char *isc, const char *dir, const char *state);
    void (*on_ipc_send)(const char *from, int is_emerg, int vid);
    void (*on_ipc_recv)(const char *to, const char *from, int is_emerg, int vid);
    void (*on_phase)   (int num, const char *title);
    void (*on_sim_done)(void);
} GuiHooks;

extern GuiHooks g_gui_hooks;

#endif               
