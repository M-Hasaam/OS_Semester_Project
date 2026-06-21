#ifndef OUTPUT_H
#define OUTPUT_H

                                                               
                                                        
                                   
                                                                  

#include "common.h"

                                      
                                 
                                                        
                                              
   
void print_light(const char *intersection, const char *direction,
                 const char *state);

                                                                 
                 
   
void print_crossing_request(const Vehicle *v);

                                                                            
void print_emergency_clear(void);

                                                                  
                                 
                                      
   
void print_cleanup_banner(const char *intersection_name);

                                                       
                              
                                         
                                                    
                                     
   
void print_intersection_status(const char *name, int active,
                                int emergency, int bus_waiting);

/* Debug logging: disabled by default. Call set_debug_log(1) to enable. */
void set_debug_log(int on);
void debug_log(const char *fmt, ...);

#endif               
