                                                               
                                                        
                                   
  
                                                            
                                                              
                                                          
                                                                  

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>

#include "output.h"
#include "common.h"

                                                                    
GuiHooks g_gui_hooks = {0};

                                                                   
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

                                                                 
              
                                                              
                
                                                      
                                                                    
void print_light(const char *intersection, const char *direction,
                 const char *state)
{
    const char *circle;
    const char *col;

       if (strcmp(state, "GREEN") == 0) {
              circle = "[G]";
        col    = _BGRN;
    } else if (strcmp(state, "RED") == 0) {
              circle = "[R]";
        col    = _BRED;
    } else {
              circle = "[Y]";
        col    = _BYLW;
    }

       printf(_BOLD "%s[SIGNAL] %s %-4s  %-8s  ->  %s\n" _RST,
           col, circle, intersection, direction, state);
}

                                                                 
                         
                                                     
                                                                    
void print_crossing_request(const Vehicle *v)
{
       printf(_DIM "  ---------------------------------------------------\n" _RST);
    printf(_DIM "  [TRAFFIC] V%02d %s requesting crossing...\n" _RST,
           v->id, v->type);
}

                                                                 
                        
                                                            
                                                                    
void print_emergency_clear(void)
{
    printf(_BOLD _BRED
                 "  +--------------------------------------------------+\n"
                 "  |  [ALERT] EMERGENCY ALERT RECEIVED - CLEARING PATH |\n"
                 "  +--------------------------------------------------+\n"
           _RST);
}

                                                                 
                       
                                                                  
                                                  
                                                                    
void print_cleanup_banner(const char *intersection_name)
{
    printf(_BOLD _BGRN
           "\n  +--------------------------------------------------+\n"
           _RST);
    printf(_BOLD _BGRN
           "  |  " _BWHT "CLEANUP COMPLETE" _BGRN
           "  -  %-5s" _BGRN
           "                          |\n" _RST,
           intersection_name);
    printf(_BOLD _BGRN
           "  +--------------------------------------------------+\n"
           _RST);
    printf(_BOLD _BGRN
           "  |  " _BWHT "[OK] Semaphores destroyed" _BGRN
           "                              |\n" _RST);
    printf(_BOLD _BGRN
           "  |  " _BWHT "[OK] Mutex+condvar destroyed" _BGRN
           "                           |\n" _RST);
    printf(_BOLD _BGRN
           "  |  " _BWHT "[OK] Pipe fds closed" _BGRN
           "                                   |\n" _RST);
    printf(_BOLD _BGRN
           "  |  " _BWHT "[OK] All resources freed" _BGRN
           "                               |\n" _RST);
    printf(_BOLD _BGRN
           "  +--------------------------------------------------+\n"
           _RST);
    printf("\n");
}

                                                                 
                            
                                                            
          
                                                                         
                                                                    
void print_intersection_status(const char *name, int active,
                                int emergency, int bus_waiting)
{
    const char *icon;
    const char *label;
    const char *col;

    if (emergency) {
              icon  = "[R]";
        label = "EMERGENCY";
        col   = _BRED;
    } else if (active > 0) {
              icon  = "[Y]";
        label = "ACTIVE   ";
        col   = _BYLW;
    } else {
              icon  = "[G]";
        label = "FREE     ";
        col   = _BGRN;
    }

    printf(_BOLD "%s[STATUS] %-4s | %s %s | active:%d | bus_q:%d\n" _RST,
           col, name, icon, label, active, bus_waiting);
}

/* Debug logging implementation */
static int g_debug_log = 0;

void set_debug_log(int on)
{
       g_debug_log = on ? 1 : 0;
}

void debug_log(const char *fmt, ...)
{
       if (!g_debug_log) return;
       va_list ap;
       va_start(ap, fmt);
       time_t now = time(NULL);
       struct tm tm_buf;
#if defined(_WIN32)
       localtime_s(&tm_buf, &now);
#else
       localtime_r(&now, &tm_buf);
#endif
       char ts[32];
       snprintf(ts, sizeof(ts), "%02d:%02d:%02d", tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
       printf("[DEBUG %s pid:%d] ", ts, (int)getpid());
       vprintf(fmt, ap);
       printf("\n");
       va_end(ap);
}
