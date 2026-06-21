                                                               
                                                        
                                   
  
                                                               
                                                            
                                                                  

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#include "signals.h"
#include "traffic.h"
#include "parking.h"
#include "output.h"
#include "common.h"

                                                                   
#define _RST   "\033[0m"
#define _BOLD  "\033[1m"
#define _DIM   "\033[2m"
#define _BGRN  "\033[92m"
#define _BRED  "\033[91m"
#define _BWHT  "\033[97m"

                                                                 
                   
                                                                
                                                              
                                                                    
int join_all_threads(const char *name, pthread_t threads[],
                     int created[], int count)
{
    int joined = 0;

    for (int i = 0; i < count; i++) {
        if (created[i]) {
            pthread_join(threads[i], NULL);
            joined++;
                 printf(_BGRN "  [OK] [%s] V%02d joined  (%2d / %d)\n" _RST,
                   name, i + 1, joined, count);
        }
    }

    return joined;
}

                                                                 
                    
                                                              
                                                        
                                                                    
void cleanup_resources(const char *name, ParkingLot *lot,
                       int pipe_read_fd, int pipe_write_fd)
{
                               
    printf(_DIM "  [%s] Destroying parking semaphores...\n" _RST, name);
    destroy_parking(lot);

                                    
    printf(_DIM "  [%s] Destroying traffic mutex + condvar...\n" _RST, name);
    destroy_traffic(name);

                                  
    if (pipe_read_fd >= 0) {
        close(pipe_read_fd);
        printf(_BGRN "  [OK] [%s] pipe_read_fd  (%d) closed.\n" _RST,
               name, pipe_read_fd);
    }
    if (pipe_write_fd >= 0) {
        close(pipe_write_fd);
        printf(_BGRN "  [OK] [%s] pipe_write_fd (%d) closed.\n" _RST,
               name, pipe_write_fd);
    }

                           
    print_cleanup_banner(name);
}
