                                                               
                                            
                                   
  
                                                    
                                                              
                                                              
                                                
                                                                  

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include "controller.h"
#include "common.h"
#include "vehicles.h"
#include "parking.h"
#include "ipc.h"
#include "traffic.h"
#include "output.h"
#include "signals.h"

                                                                   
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

                                                                    
typedef struct { int fd; char name[8]; } ListenerArg;

                                                                   
static void print_phase(int n, const char *title)
{
    debug_log("PHASE %d - %s", n, title);
}

                                                                 
                       
                                                             
                                                           
                                                                    
static void *pipe_listener_thread_fn(void *arg)
{
    ListenerArg *la     = (ListenerArg *)arg;
    int          read_fd = la->fd;
    PipeMessage  msg;

    debug_log("[PIPE-LISTENER] started for %s on fd=%d", la->name, read_fd);

    while (running) {
        int n = receive_pipe_message(read_fd, &msg);
        if (n <= 0) {
            break;                                             
        }

                if (strcmp(msg.type, "EMERGENCY_ALERT") == 0) {
                                 debug_log("[PIPE-RCV] %s received EMERGENCY_ALERT from %s for V%02d", la->name, msg.from, msg.vehicle_id);
            if (g_gui_hooks.on_ipc_recv)
                g_gui_hooks.on_ipc_recv(la->name, msg.from, 1, msg.vehicle_id);
        } else if (strcmp(msg.type, "CLEAR") == 0) {
                                 debug_log("[PIPE-RCV] %s received CLEAR from %s", la->name, msg.from);
            if (g_gui_hooks.on_ipc_recv)
                g_gui_hooks.on_ipc_recv(la->name, msg.from, 0, msg.vehicle_id);
        } else {
                                 debug_log("[PIPE-RCV] %s received unknown type: %s from %s", la->name, msg.type, msg.from);
        }
    }

    return NULL;
}

                                                                 
                 
                                                           
                                                                    
void run_controller(const char *name, int pipe_read_fd, int pipe_write_fd)
{
                                                                   
    print_phase(1, "Traffic Initialisation");
    if (g_gui_hooks.on_phase) g_gui_hooks.on_phase(1, "Traffic Initialisation");
    init_traffic(name);
    debug_log("[%s] Traffic mutex initialised.", name);

                                                                  
     print_phase(2, "Parking Lot Initialisation");
    ParkingLot lot;
    init_parking(&lot);
     debug_log("Intersection : %s", name);
     debug_log("Parking spots : %d", PARKING_SPOTS);
     debug_log("Max waiters   : %d", QUEUE_LIMIT);

                                                                  
    Intersection isc;
    strncpy(isc.name, name, sizeof(isc.name) - 1);
    isc.name[sizeof(isc.name) - 1] = '\0';
    isc.lot           = &lot;
    isc.pipe_write_fd = pipe_write_fd;
    isc.pipe_read_fd  = pipe_read_fd;

                                                                       
                                                                           

                                                                  
    print_phase(3, "IPC Pipe Listener");
    debug_log("[%s] Starting background pipe listener thread...", name);

    pthread_t  listener_tid;
    ListenerArg listener_arg;
    listener_arg.fd = pipe_read_fd;
    strncpy(listener_arg.name, name, sizeof(listener_arg.name) - 1);
    listener_arg.name[sizeof(listener_arg.name) - 1] = '\0';
    pthread_create(&listener_tid, NULL, pipe_listener_thread_fn, &listener_arg);
    debug_log("[%s] Pipe listener thread created (read_fd=%d)", name, pipe_read_fd);

                                                                  
    print_phase(4, "Spawning Vehicle Threads");
    if (g_gui_hooks.on_phase) g_gui_hooks.on_phase(4, "Spawning Vehicle Threads");
    debug_log("Random inter-arrival delay : 0-2 s");
    debug_log("Parking eligible           : Car / Bike / Tractor / Bus");
    debug_log("Parking excluded           : Ambulance / Firetruck");

    pthread_t threads[NUM_VEHICLES];
    Vehicle   vehicles[NUM_VEHICLES];
    int       created[NUM_VEHICLES];

    spawn_vehicles(&isc, threads, vehicles, created);

                                                                  
    print_phase(5, "Joining Vehicle Threads");
    debug_log("[%s] Waiting for every vehicle thread to complete...", name);

    int joined = 0;
    for (int i = 0; i < NUM_VEHICLES; i++) {
        if (created[i]) {
                        pthread_join(threads[i], NULL);
                        joined++;
                        debug_log("V%02d joined  (%2d / %d complete)", i + 1, joined, NUM_VEHICLES);
        }
    }

                                                                  
        print_phase(6, "Resource Cleanup");
        if (g_gui_hooks.on_phase) g_gui_hooks.on_phase(6, "Resource Cleanup");
        debug_log("[%s] Destroying parking semaphores...", name);
        destroy_parking(&lot);

        debug_log("[%s] Destroying traffic mutex...", name);
        destroy_traffic(name);

        debug_log("[%s] Cancelling pipe listener thread...", name);
        pthread_cancel(listener_tid);
        pthread_join(listener_tid, NULL);
        debug_log("[%s] Pipe listener joined.", name);

        debug_log("[%s] Closing pipe fds (%d, %d)...", name, pipe_read_fd, pipe_write_fd);
        close(pipe_read_fd);
        close(pipe_write_fd);
        debug_log("[%s] Pipe fds closed.", name);

                                                                  
    print_cleanup_banner(name);
    debug_log("[%s] Controller exiting cleanly.", name);
}
