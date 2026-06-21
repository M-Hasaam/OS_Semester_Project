                                                               
                                                    
                                   
  
                                                        
                                                               
                                                                  

#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "ipc.h"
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

                                                                     
int pipe_f10_to_f11[2];
int pipe_f11_to_f10[2];

                                                                 
                    
                                                            
                                                                    
void send_pipe_message(int fd, PipeMessage msg)
{
    debug_log("[IPC] %s -> other | %s | vehicle: V%02d", msg.from, msg.type, msg.vehicle_id);

    ssize_t n = write(fd, &msg, sizeof(PipeMessage));
    if (n == -1) {
        perror("  [IPC] write() failed");
    }
}

                                                                 
                       
                                                             
                                          
                                                                    
int receive_pipe_message(int fd, PipeMessage *msg)
{
    ssize_t n = read(fd, msg, sizeof(PipeMessage));

    if (n <= 0) {
        return -1;                     
    }

    debug_log("[IPC RECV] fd=%d type=%s from=%s vehicle=%d bytes=%d", fd, msg->type, msg->from, msg->vehicle_id, (int)n);
    return (int)n;
}
