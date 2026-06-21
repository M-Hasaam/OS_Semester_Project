#ifndef SIGNALS_H
#define SIGNALS_H

                                                               
                                                        
                                   
                                                                  

#include <pthread.h>
#include "common.h"

                                                 
                                                     
                                                           
  
                                                               
                                                          
                                                                    
                                                      
   
int join_all_threads(const char *name, pthread_t threads[],
                     int created[], int count);

                                                                 
         
                            
                         
                                                 
                                                 
                                  
  
                                  
                                                         
                                                                
                                                                 
   
void cleanup_resources(const char *name, ParkingLot *lot,
                       int pipe_read_fd, int pipe_write_fd);

#endif                
