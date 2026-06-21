                                                               
                                                      
                                    
  
                    
                            
                                                                
                                                             
                                                                  
                                                     
                                          
                                                                  

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "parking.h"
#include "common.h"

                                                                   
#define _RST   "\033[0m"
#define _BOLD  "\033[1m"
#define _DIM   "\033[2m"
#define _BGRN  "\033[92m"
#define _BYLW  "\033[93m"
#define _BRED  "\033[91m"
#define _BCYN  "\033[96m"
#define _BWHT  "\033[97m"

                                                                 
               
                                                         
                           
                                                                    
void init_parking(ParkingLot *lot)
{
    lot->spot_count  = PARKING_SPOTS;
    lot->queue_limit = QUEUE_LIMIT;

                                                             
                                                
                                                                  
    if (sem_init(&lot->spots, 0, (unsigned int)PARKING_SPOTS) != 0) {
        perror("[PARKING] sem_init(spots) failed");
    }

                                                        
                                                          
                                                                    
    if (sem_init(&lot->wait_queue, 0, (unsigned int)QUEUE_LIMIT) != 0) {
        perror("[PARKING] sem_init(wait_queue) failed");
    }

        printf(_BOLD _BCYN "  [PARKING] " _BWHT "Lot ready" _RST
            _BCYN "  |  spots=%d  wait_queue=%d\n" _RST,
           PARKING_SPOTS, QUEUE_LIMIT);
}

                                                                 
               
  
                                                              
                                                     
  
                                     
                                                               
                                                                
                                                
                                                                 
                                                           
                                   
  
                             
                                                             
                                                               
                                                                 
                         
  
                                  
                                                                 
                                                              
  
                                       
                                                           
                                                             
  
                                                  
                                                                    
int park_vehicle(Vehicle *v, ParkingLot *lot)
{
                                                                  
    if (sem_trywait(&lot->wait_queue) == -1) {
                                                                   
        if (errno == EAGAIN) {
                 printf(_BRED "  [PARKING] V%02d %-10s  queue FULL - skipping parking.\n" _RST,
                   v->id, v->type);
            return 0;                                                  
        }
                                           
        perror("[PARKING] sem_trywait(wait_queue) error");
        return 0;
    }

    printf(_BYLW "  [PARKING] V%02d %-10s  joined queue - waiting for spot...\n" _RST,
           v->id, v->type);

                                                                   
    if (sem_wait(&lot->spots) != 0) {
        perror("[PARKING] sem_wait(spots) error");
                                                                    
        sem_post(&lot->wait_queue);
        return 0;
    }

                                                                    
    sem_post(&lot->wait_queue);

                                                                     
    printf(_BOLD _BGRN "  [PARKING] V%02d %-10s  PARKED  |  staying %ds\n" _RST,
           v->id, v->type, PARK_STAY_SECS);

    if (g_gui_hooks.on_park) {
        Intersection *isc = (Intersection *)v->intersection;
        g_gui_hooks.on_park(isc ? isc->name : "F10", v);
    }

    sleep(PARK_STAY_SECS);

    return 1;                            
}

                                                                 
                 
                                                             
                                                            
           
                                                                    
void unpark_vehicle(Vehicle *v, ParkingLot *lot)
{
                                                      
    if (sem_post(&lot->spots) != 0) {
        perror("[PARKING] sem_post(spots) error");
    }

    printf(_BCYN "  [PARKING] V%02d %-10s  LEFT lot  |  spot released.\n" _RST,
           v->id, v->type);
    if (g_gui_hooks.on_unpark) {
        Intersection *isc = (Intersection *)v->intersection;
        g_gui_hooks.on_unpark(isc ? isc->name : "F10", v);
    }
}

                                                                 
                  
                                                              
                                                               
                                                                    
void destroy_parking(ParkingLot *lot)
{
    if (sem_destroy(&lot->spots) != 0) {
        perror("[PARKING] sem_destroy(spots) failed");
    }
    if (sem_destroy(&lot->wait_queue) != 0) {
        perror("[PARKING] sem_destroy(wait_queue) failed");
    }

    printf(_BOLD _BGRN "  [PARKING] " _BWHT "sem_destroy() called on spots + wait_queue.  [OK]\n" _RST);
}
