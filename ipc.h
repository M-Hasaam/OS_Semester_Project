#ifndef IPC_H
#define IPC_H

                                                               
                                                    
                                   
                                                                  

#include "common.h"

                                                                    
extern int pipe_f10_to_f11[2];                                     
extern int pipe_f11_to_f10[2];                                     

                                                                    
void send_pipe_message(int fd, PipeMessage msg);

                                                                    
                                                                    
int receive_pipe_message(int fd, PipeMessage *msg);

#endif            
