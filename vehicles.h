#ifndef VEHICLES_H
#define VEHICLES_H

#include <string.h>
#include "common.h"

static inline const char *vehicle_short_label(const char *type)
{
    if (!type) return "UNK";
    if (strcmp(type, "Ambulance") == 0) return "AMB";
    if (strcmp(type, "Firetruck") == 0) return "FTK";
    if (strcmp(type, "Bus") == 0) return "BUS";
    if (strcmp(type, "Car") == 0) return "CAR";
    if (strcmp(type, "Bike") == 0) return "BIK";
    if (strcmp(type, "Tractor") == 0) return "TRC";
    return (strlen(type) >= 3) ? "TYP" : type;
}

static inline int vehicle_is_emergency_type(const char *type)
{
    return type && (strcmp(type, "Ambulance") == 0 || strcmp(type, "Firetruck") == 0);
}

static inline int vehicle_can_park_type(const char *type)
{
    return type && (strcmp(type, "Car") == 0 || strcmp(type, "Bike") == 0 ||
                    strcmp(type, "Tractor") == 0 || strcmp(type, "Bus") == 0);
}

                                                               
                                           
                                    
                                                                  

                                                                
                                                    
                                                             
                                                                 
   
void populate_vehicle(Vehicle *v, int id, int type_idx, const char *isc_name);

                                                                    
                                                                      
                                                                      
                                                                      
                                                                       
                                                                    
                                                                        
  
                                                                 
                                                                  
   
void spawn_vehicles(Intersection *intersection,
                    pthread_t    threads[],
                    Vehicle      vehicles[],
                    int          created[]);

                                                
                                                             
                                                    
                                                                             
   
void *vehicle_thread(void *arg);

#endif                 
