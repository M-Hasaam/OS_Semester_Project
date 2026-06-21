                                                               
                                                     
                                    
  
                    
                                    
                                                     
                                                       
                                               
                                             
                                                          
                                                   
  
                                             
                                                                
                                                         
                                                         
                                                            
                                                                  

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>

#include "vehicles.h"
#include "parking.h"
#include "traffic.h"
#include "common.h"
#include "output.h"

                                                                   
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

                                                                    

                                                      
static const struct {
    const char *name;
    int         priority;
} VEHICLE_TYPES[] = {
    { "Ambulance", 3 },                            
    { "Firetruck", 3 },                            
    { "Bus",       2 },                
    { "Car",       1 },                
    { "Bike",      1 },                
    { "Tractor",   1 },                
};
#define NUM_TYPES        6
#define NUM_EMERG_TYPES  2                                  
#define NUM_NORMAL_TYPES 4                                  

static const char *ORIGINS[]       = { "NORTH", "SOUTH", "EAST",  "WEST"    };
static const char *DESTINATIONS[]  = { "STRAIGHT", "LEFT", "RIGHT"           };
#define NUM_ORIGINS       4
#define NUM_DESTINATIONS  3

                                                                 
static int can_park(const Vehicle *v)
{
    return (strcmp(v->type, "Car")     == 0 ||
            strcmp(v->type, "Bike")    == 0 ||
            strcmp(v->type, "Tractor") == 0 ||
            strcmp(v->type, "Bus")     == 0);
}

                                                      
static int is_emergency(const Vehicle *v)
{
    return (strcmp(v->type, "Ambulance") == 0 ||
            strcmp(v->type, "Firetruck") == 0);
}

                                                                 
                   
                                                        
                                                                    
void populate_vehicle(Vehicle *v, int id, int type_idx, const char *isc_name)
{
    v->id           = id;
    v->priority     = VEHICLE_TYPES[type_idx].priority;
    v->arrival_time = time(NULL);

    strncpy(v->type, VEHICLE_TYPES[type_idx].name, sizeof(v->type) - 1);

                                                                  
                                                                   
                                                                      
    const char *valid[NUM_ORIGINS];
    int n = 0;
    for (int i = 0; i < NUM_ORIGINS; i++) {
        if (strcmp(isc_name, "F10") == 0 && strcmp(ORIGINS[i], "EAST") == 0) continue;
        if (strcmp(isc_name, "F11") == 0 && strcmp(ORIGINS[i], "WEST") == 0) continue;
        valid[n++] = ORIGINS[i];
    }
    strncpy(v->origin, valid[rand() % n], sizeof(v->origin) - 1);

    strncpy(v->destination, DESTINATIONS[rand() % NUM_DESTINATIONS], sizeof(v->destination) - 1);

    v->type[sizeof(v->type)               - 1] = '\0';
    v->origin[sizeof(v->origin)           - 1] = '\0';
    v->destination[sizeof(v->destination) - 1] = '\0';
}

                                                                 
                 
                                        
                                                            
  
                     
                                   
                                                           
                                                         
                                     
                                                        
                          
  
                   
                                                               
                                                         
                                                            
                                                        
                                                                    
void *vehicle_thread(void *arg)
{
    Vehicle      *v   = (Vehicle *)arg;
    Intersection *isc = (Intersection *)v->intersection;
    ParkingLot   *lot = isc ? isc->lot : NULL;

                                                                   
    (void)v; /* silence unused in some build configs; detailed debug via debug_log() */

     debug_log("VEHICLE ARRIVED: V%02d %s from %s -> %s (prio=%d)", v->id, v->type, v->origin, v->destination, v->priority);

                                                                  
    int did_park = 0;

    if (!is_emergency(v) && lot != NULL && can_park(v)) {
                if (rand() % 2 == 0) {
                                 debug_log("[PARK] V%02d %s wants to park -> calling park_vehicle()", v->id, v->type);
            did_park = park_vehicle(v, lot);
        } else {
                                 debug_log("[SKIP] V%02d %s chose not to park this trip.", v->id, v->type);
        }
    } else if (is_emergency(v)) {
                debug_log("[EMERG] V%02d %s - EMERGENCY: parking skipped entirely.", v->id, v->type);
    }

                                                                   
    debug_log("[ATTEMPT] V%02d attempting crossing from %s -> %s", v->id, v->origin, v->destination);
    request_crossing(v);

                                                                   
    debug_log("[GO] V%02d %s crossing intersection...", v->id, v->type);
    sleep(1);
    finish_crossing(v);                                          
    debug_log("[OK] V%02d %s has crossed the intersection.", v->id, v->type);
                                                                                      
    if (v->priority != 3 && g_gui_hooks.on_done) {
        Intersection *isc = (Intersection *)v->intersection;
        g_gui_hooks.on_done(isc ? isc->name : "F10", v);
    }

                                                                  
    if (did_park && lot != NULL) {
         debug_log("[PARK] V%02d %s leaving parking lot (after crossing)", v->id, v->type);
        sleep(2);
        unpark_vehicle(v, lot);
    }

                                                                    
    debug_log("[END] V%02d %s thread exiting.", v->id, v->type);

    pthread_exit(NULL);
}

                                                                 
                 
                                                               
                                                                
                                     
  
                                                               
                                              
  
                                                      
                                                             
                                                    
                                                                    
void spawn_vehicles(Intersection *intersection,
                    pthread_t     threads[],
                    Vehicle       vehicles[],
                    int           created[])
{
                                                  
    srand((unsigned int)(time(NULL) ^ (unsigned long)intersection));

                                             
    memset(created, 0, sizeof(int) * (size_t)NUM_VEHICLES);

                                                                        
                                                                         
    int type_pool[NUM_VEHICLES];
    type_pool[0] = rand() % NUM_EMERG_TYPES;                                        
    for (int i = 1; i < NUM_VEHICLES; i++)
        type_pool[i] = NUM_EMERG_TYPES + rand() % NUM_NORMAL_TYPES;
                              
    for (int i = NUM_VEHICLES - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = type_pool[i]; type_pool[i] = type_pool[j]; type_pool[j] = tmp;
    }

    debug_log("Starting to spawn %d vehicles for %s", NUM_VEHICLES, intersection->name);

    for (int i = 0; i < NUM_VEHICLES; i++) {

                                                                         
        if (!running) {
                                 debug_log("%s SIGINT flag set - stopping at V%d.", intersection->name, i + 1);
            return;
        }

                                                                 
        populate_vehicle(&vehicles[i], i + 1, type_pool[i], intersection->name);
        vehicles[i].intersection = (void *)intersection;

                                                            
        int delay = rand() % 3;
        if (delay > 0) {
            sleep(delay);
        }

                                                                         
                                                                               
        const char *tcol = (vehicles[i].priority == 3) ? _BRED :
                           (vehicles[i].priority == 2) ? _BYLW : _BGRN;
           debug_log("[SPAWN] %s[%s] V%02d %s from %s -> %s prio:%d", tcol, intersection->name, i + 1, vehicles[i].type,
               vehicles[i].origin, vehicles[i].destination, vehicles[i].priority);
        if (g_gui_hooks.on_spawn)
            g_gui_hooks.on_spawn(intersection->name, &vehicles[i]);

                               
        int rc = pthread_create(&threads[i], NULL,
                                vehicle_thread, &vehicles[i]);
        if (rc != 0) {
            fprintf(stderr,
                "[%s] pthread_create FAILED for V%02d (rc=%d)\n",
                intersection->name, i + 1, rc);
            created[i] = 0;
            continue;
        }

        created[i] = 1;
    }

    debug_log("All %d vehicle threads spawned for %s", NUM_VEHICLES, intersection->name);
}
