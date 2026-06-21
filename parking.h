#ifndef PARKING_H
#define PARKING_H

#include "common.h"

                                                               
                                       
                                    
                                                                  

                                               
                                                
                                                     
                                                        
   
void init_parking(ParkingLot *lot);

                             
                                                                
                                                                      
                                                         
                                                             
                                                            
  
                                                                          
  
                                                                         
                                                                 
   
int park_vehicle(Vehicle *v, ParkingLot *lot);

                                    
                                                                           
                                
   
void unpark_vehicle(Vehicle *v, ParkingLot *lot);

                           
                                                                 
   
void destroy_parking(ParkingLot *lot);

#endif                
