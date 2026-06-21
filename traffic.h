#ifndef TRAFFIC_H
#define TRAFFIC_H

                                                               
                                           
                                   
                                                                  

#include <string.h>
#include "common.h"

static inline int traffic_origin_arm(const char *origin)
{
	if (!origin) return 3;
	if (strcmp(origin, "NORTH") == 0) return 0;
	if (strcmp(origin, "SOUTH") == 0) return 1;
	if (strcmp(origin, "WEST") == 0) return 2;
	return 3;
}

static inline int traffic_exit_arm(const char *origin, const char *destination)
{
	int e = traffic_origin_arm(origin);
	if (destination && strcmp(destination, "STRAIGHT") == 0) return (e + 2) & 3;
	if (destination && strcmp(destination, "LEFT") == 0) return (e + 1) & 3;
	return (e + 3) & 3;
}

                                                                    
                                                                    
void init_traffic(const char *name);
void destroy_traffic(const char *name);

                                                                    
                                                                    
                                        

                                                                    
void finish_crossing(Vehicle *v);

                                                                    
void clear_intersection(void);

#endif                
