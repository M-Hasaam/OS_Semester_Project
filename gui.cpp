                                                                   
                                                      
                                                        
  
                                                               
                                                             
                                                                
                                   
  
                      
                                                                  
                                                                  
                                                                 
                                                                  
                                                                  
                                                                  
                                                                  
                                                                  
                                                                  
                                                                  
                                                                  
  
                           
              
               
                                                                      

#include <SFML/Graphics.hpp>
#include <thread>
#include <mutex>
#include <atomic>
#include <string>
#include <vector>
#include <deque>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <unistd.h>

                                                                     
extern "C" {
#include "common.h"
#include "controller.h"
#include "ipc.h"
#include "output.h"
#include "parking.h"
#include "signals.h"
#include "traffic.h"
#include "vehicles.h"

                                                                     
volatile sig_atomic_t running = 1;
}

                                                                     
static const int WIN_W  = 1400;
static const int WIN_H  = 900;
static const int HDR_H  = 78;
static const int LOG_H  = 150;
static const int MAIN_H = WIN_H - HDR_H - LOG_H;                  
static const int PNL_W  = 590;                                      
static const int CTR_X  = PNL_W;                                   
static const int CTR_W  = WIN_W - 2*PNL_W;                         
static const int R_X    = CTR_X + CTR_W;                           

                                                                      
static const float CX   = 295.f;
static const float CY   = 265.f;
static const float RH   = 26.f;
static const float IH   = 58.f;
static const float LANE = RH * 0.5f;                                        

                                                                     
                                                                            
                                                                          
                                                                               
static sf::Vector2f armEntry(int a)
{
    switch (a & 3) {
    case 0: return {CX - LANE,        16.f             };
    case 1: return {CX + LANE,  (float)MAIN_H - 16.f  };
    case 2: return {16.f,             CY + LANE        };
    default:return {(float)PNL_W-16.f, CY + LANE       };
    }
}
static sf::Vector2f armStop(int a)
{
    switch (a & 3) {
    case 0: return {CX - LANE,   CY - IH - 18.f};
    case 1: return {CX + LANE,   CY + IH + 18.f};
    case 2: return {CX-IH-18.f,  CY + LANE     };
    default:return {CX+IH+18.f,  CY + LANE     };
    }
}

                                                                     
static const sf::Color C_BG       {10,  14,  26 };
static const sf::Color C_HDR_T    {22,  34,  72 };
static const sf::Color C_HDR_B    {10,  14,  32 };
static const sf::Color C_PANEL    {14,  20,  38 };
static const sf::Color C_GRASS    {20,  55,  28 };
static const sf::Color C_ROAD     {50,  56,  66 };
static const sf::Color C_ISEC     {36,  42,  54 };
static const sf::Color C_LANE     {210, 190, 55, 155};
static const sf::Color C_WALK     {230, 230, 230, 65 };
static const sf::Color C_EMERG    {220, 50,  50 };
static const sf::Color C_BUS      {220, 175, 45 };
static const sf::Color C_NORM     {50,  140, 225};
static const sf::Color C_GREEN_LT {38,  218, 78 };
static const sf::Color C_RED_LT   {218, 50,  50 };
static const sf::Color C_IPC      {150, 80,  230};
static const sf::Color C_TEXT     {195, 200, 215};
static const sf::Color C_DIM      {105, 110, 130};
static const sf::Color C_SPOT_OK  {30,  100, 50 };
static const sf::Color C_SPOT_USE {155, 55,  55 };
static const sf::Color C_LOG_BG   {8,   11,  22 };
static const sf::Color C_CTR_BG   {12,  16,  30 };
static const sf::Color C_BADGE    {16,  64,  132};
static const sf::Color C_BADGE_BD {50,  120, 200};

                                                                        
enum LightState { LS_RED, LS_YELLOW, LS_GREEN };

                                                                          
                                                                        
enum LightPhase {
    LP_N_GREEN, LP_N_YELLOW,
    LP_S_GREEN, LP_S_YELLOW,
    LP_E_GREEN, LP_E_YELLOW,
    LP_W_GREEN, LP_W_YELLOW
};

                                                                      
enum VehState { APPROACHING, WAITING, CROSSING, EXITING };

struct VehicleAnim {
    int         id       = 0;
    int         priority = 1;
    int         entryArm = 0;                                               
    std::string label;
    sf::Vector2f entry;
    sf::Vector2f stop;
    sf::Vector2f exitPt;
    float       progress = 0.f;
    float       speed    = 0.22f;
    VehState    state    = APPROACHING;
    float       waitLeft = 0.f;
    bool        done         = false;
    bool        transit      = false;                                                 
    bool        crossGranted = false;                                                    
    bool        simGranted   = false;                                                    
};

                                                                      
struct LogEntry { std::string text; sf::Color col; };

                                                                       
struct ParkSpot {
    bool  occupied = false;                          
    bool  leaving  = false;                                 
    int   id       = 0;
    int   priority = 1;
    char  label[14]= {};                          
    float anim     = 0.f;                                          
};

                                                                       
struct DrivewayVeh {
    int   id       = 0;
    int   priority = 1;
    float t        = 0.f;                                                     
    char  label[14]= {};
};

                                                                       
struct ISCState {
    std::string name;
    bool        greenLight      = true;
    bool        emergencyActive = false;
    std::string flowDir         = "ANY";
    int         spawned         = 0;
    int         crossed         = 0;
    int         parkedCount     = 0;
    ParkSpot    parkSpots[10];
    std::vector<DrivewayVeh> drivewayVehs;                                        
    bool        ipcSending      = false;
    float       ipcTimer        = 0.f;
    bool        ipcIsEmerg      = false;
    float       emergFlash      = 0.f;
    int         emergArm        = -1;
    float       emergHoldTimer  = 0.f;                                               
    int         crossingCount   = 0;                               
    LightPhase  tlPhase         = LP_N_GREEN;                                        
    float       tlTimer         = 5.0f;                                            
    std::vector<VehicleAnim> vehicles;
    std::string activity;
    sf::Color   activityCol     = C_TEXT;
    float       activityFade    = 0.f;
};

                                                                     
static std::mutex           g_mtx;
static ISCState             g_isc[2];                             
static std::deque<LogEntry> g_log;
static std::atomic<bool>    g_alive{true};
static std::atomic<bool>    g_simDone{false};
static int                  g_phase     = 0;
static std::string          g_phaseName = "Initialising";

                                                                     
static sf::Color prioColor(int p)
{ return p==3 ? C_EMERG : p==2 ? C_BUS : C_NORM; }

                                                        
                                                                                
static ISCState& iscOf(const char *name)
{ return (name && name[2]=='1') ? g_isc[1] : g_isc[0]; }

                                          
static void addLog(const std::string& text, sf::Color col)
{
    g_log.push_back({text, col});
    if (g_log.size() > 80) g_log.pop_front();
}

                                                                   
                                                         
                                                
                                                                      

static void gui_on_spawn(const char *isc, const Vehicle *v)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(isc);
    st.spawned++;

    int entArm = traffic_origin_arm(v->origin);
    int extArm = traffic_exit_arm(v->origin, v->destination);

    VehicleAnim va;
    va.id       = v->id;
    va.priority = v->priority;
    va.entryArm = entArm;
    va.label    = vehicle_short_label(v->type);
    va.entry    = armEntry(entArm);
    va.stop     = armStop(entArm);
    va.exitPt   = armEntry(extArm);
    va.speed    = 0.18f + 0.06f * v->priority;
    st.vehicles.push_back(va);

    if (v->priority == 3) {
                                                                           
                                                                         
        st.emergArm        = entArm;
        st.emergencyActive = true;
        st.emergFlash      = 99.f;
        st.activity        = std::string("!! ") + v->type + " - ALL OTHER ARMS HOLD";
        st.activityCol     = C_EMERG;
        st.activityFade    = 99.f;
        char buf[64];
        std::snprintf(buf, sizeof(buf), "[%s] EMERGENCY V%02d %s - preemption NOW", isc, v->id, v->type);
        addLog(buf, C_EMERG);
    } else {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "[%s] V%02d %s arrived", isc, v->id, v->type);
        addLog(buf, prioColor(v->priority));
    }
}

static void gui_on_cross(const char *isc, const Vehicle *v)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(isc);
    st.crossed++;

                                                                         
    int entArm = -1;
    for (const auto& va : st.vehicles)
        if (!va.done && va.id == v->id) { entArm = va.entryArm; break; }

    if (entArm >= 0) {
                                                                                   
                                                                                
                                                    
                                                                               
                                                                                 
        for (auto& va : st.vehicles)
            if (!va.done && va.id == v->id) {
                va.crossGranted = true;
                va.simGranted   = true;
                break;
            }
    }

    if (v->priority == 3) {
        char buf[48]; std::snprintf(buf, sizeof(buf), "[%s] EMERGENCY V%02d crossing", isc, v->id);
        addLog(buf, C_EMERG);
    } else if (v->priority == 2) {
        st.activity     = "Bus crossing granted";
        st.activityCol  = C_BUS;
        st.activityFade = 3.f;
        char buf[48]; std::snprintf(buf, sizeof(buf), "[%s] Bus V%02d crossing", isc, v->id);
        addLog(buf, C_BUS);
    } else {
        st.activity     = "Crossing granted";
        st.activityCol  = C_NORM;
        st.activityFade = 2.f;
        char buf[48]; std::snprintf(buf, sizeof(buf), "[%s] V%02d crossing", isc, v->id);
        addLog(buf, C_NORM);
    }
}

static void gui_on_done(const char *isc, const Vehicle *v)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(isc);
    if (v->priority == 3) {
                                                                               
                                                                            
                                                                                 
        st.emergHoldTimer  = 5.0f;
        st.activity        = "Emergency crossed - holding green for 5 s";
        st.activityCol     = C_EMERG;
        st.activityFade    = 99.f;                                        
        char buf[56]; std::snprintf(buf, sizeof(buf), "[%s] Emergency V%02d crossed - 5 s hold", isc, v->id);
        addLog(buf, C_EMERG);
    }
}

static void gui_on_park(const char *isc, const Vehicle *v)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(isc);

                                                          
                                                              
    DrivewayVeh dv;
    dv.id       = v->id;
    dv.priority = v->priority;
    std::snprintf(dv.label, sizeof(dv.label), "%s V%02d",
                  vehicle_short_label(v->type), v->id);
    st.drivewayVehs.push_back(dv);

    st.activity    = std::string("Parking: ") + vehicle_short_label(v->type)
                     + " V" + std::to_string(v->id) + " -> lot";
    st.activityCol = C_BUS;
    st.activityFade = 3.f;
    char buf[56]; std::snprintf(buf, sizeof(buf), "[%s] V%02d %s entering parking lot", isc, v->id, v->type);
    addLog(buf, C_BUS);
}

static void gui_on_unpark(const char *isc, const Vehicle *v)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(isc);

    for (int i = 0; i < 10; i++) {
        if (st.parkSpots[i].occupied && st.parkSpots[i].id == v->id) {
            st.parkSpots[i].leaving = true;                                        
            if (st.parkedCount > 0) st.parkedCount--;
            break;
        }
    }

    char buf[48]; std::snprintf(buf, sizeof(buf), "[%s] V%02d %s left lot", isc, v->id, v->type);
    addLog(buf, sf::Color(150, 150, 75));
}

static void gui_on_signal(const char *isc, const char *dir, const char *state)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(isc);
    st.greenLight = (strcmp(state, "GREEN") == 0);
    print_light(isc, dir, state);
    
    if (strcmp(dir, "N") == 0) st.flowDir = "N";
    else if (strcmp(dir, "S") == 0) st.flowDir = "S";
    else if (strcmp(dir, "E") == 0) st.flowDir = "E";
    else if (strcmp(dir, "W") == 0) st.flowDir = "W";
    else st.flowDir = "ANY";
}

static void gui_on_ipc_send(const char *from, int is_emerg, int vid)
{
    (void)vid;
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(from);
    st.ipcSending = true;
    st.ipcTimer   = 2.0f;
    st.ipcIsEmerg = (is_emerg != 0);
    const char *msg = is_emerg ? "EMERGENCY_ALERT" : "CLEAR";
    st.activity    = std::string("Sending IPC: ") + msg + " to partner";
    st.activityCol = C_IPC;
    st.activityFade = 2.f;
    char buf[48]; std::snprintf(buf, sizeof(buf), "[%s] IPC -> %s", from, msg);
    addLog(buf, C_IPC);
}

static void gui_on_ipc_recv(const char *to, const char *from, int is_emerg, int vid)
{
    (void)vid;
    std::lock_guard<std::mutex> lk(g_mtx);
    ISCState& st = iscOf(to);
                                                                           
                                                                             
                                           
    if (is_emerg) {
        st.emergFlash   = 2.5f;
        st.activity     = "IPC: EMERGENCY at partner intersection";
        st.activityCol  = C_IPC;
        st.activityFade = 3.f;
        char buf[64]; std::snprintf(buf, sizeof(buf), "[%s] EMERGENCY_ALERT from %s", to, from);
        addLog(buf, C_IPC);
    } else {
        st.emergFlash   = 0.f;
        st.activity     = "IPC: CLEAR from partner";
        st.activityCol  = C_GREEN_LT;
        st.activityFade = 2.f;
        char buf[64]; std::snprintf(buf, sizeof(buf), "[%s] CLEAR from %s", to, from);
        addLog(buf, C_GREEN_LT);
    }
}

static void gui_on_phase(int num, const char *title)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    g_phase     = num;
    g_phaseName = std::string(title);
    char buf[64]; std::snprintf(buf, sizeof(buf), "Phase %d: %s", num, title);
    addLog(buf, sf::Color(100, 200, 255));
}

static void gui_on_sim_done(void)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    g_simDone = true;
    addLog("Simulation complete", sf::Color(80, 220, 80));
}

                                                                   
                   
                                                                      
static sf::RectangleShape mkRect(float x,float y,float w,float h,sf::Color c,
                                  float outline=0.f, sf::Color oc={0,0,0})
{
    sf::RectangleShape r({w,h}); r.setPosition(x,y); r.setFillColor(c);
    if (outline>0.f) { r.setOutlineThickness(outline); r.setOutlineColor(oc); }
    return r;
}

static void drawTxt(sf::RenderWindow& w, sf::Font& f, const std::string& s,
                    float x, float y, unsigned sz, sf::Color c, bool bold=false)
{
    sf::Text t(s,f,sz); t.setPosition(x,y); t.setFillColor(c);
    if (bold) t.setStyle(sf::Text::Bold);
    w.draw(t);
}

static void drawGradV(sf::RenderWindow& w,float x,float y,float W,float H,
                      sf::Color top,sf::Color bot)
{
    sf::VertexArray q(sf::Quads,4);
    q[0]={{x,   y  },top}; q[1]={{x+W,y  },top};
    q[2]={{x+W, y+H},bot}; q[3]={{x,  y+H},bot};
    w.draw(q);
}

static void drawGlow(sf::RenderWindow& w,float x,float y,float r,sf::Color c)
{
    sf::CircleShape g(r); g.setOrigin(r,r); g.setPosition(x,y);
    g.setFillColor({c.r,c.g,c.b,35}); w.draw(g);
    sf::CircleShape g2(r*.55f); g2.setOrigin(r*.55f,r*.55f); g2.setPosition(x,y);
    g2.setFillColor({c.r,c.g,c.b,70}); w.draw(g2);
}

static void drawArrow(sf::RenderWindow& w, float x, float y, float rot, sf::Color c,
                      float sz=8.f)
{
    sf::ConvexShape a(3);
    a.setPoint(0,{0,   -sz}); a.setPoint(1,{-sz*.6f, sz*.5f});
    a.setPoint(2,{sz*.6f, sz*.5f});
    a.setFillColor(c); a.setOrigin(0,0);
    a.setPosition(x,y); a.setRotation(rot);
    w.draw(a);
}

static void drawLight(sf::RenderWindow& w, float ax, float ay, LightState ls)
{
    w.draw(mkRect(ax+7, ay+58, 4, 22, {40,40,40}));
    w.draw(mkRect(ax-3, ay+78, 24, 4, {50,50,50}));
    w.draw(mkRect(ax,ay,18,56,{28,28,32},1,{70,70,80}));

    bool red_on = (ls == LS_RED);
    bool yel_on = (ls == LS_YELLOW);
    bool grn_on = (ls == LS_GREEN);

    if (red_on) drawGlow(w,ax+9,ay+10,12,C_RED_LT);
    sf::CircleShape r(6); r.setOrigin(6,6); r.setPosition(ax+9,ay+10);
    r.setFillColor(red_on ? C_RED_LT : sf::Color(50,12,12)); w.draw(r);

    if (yel_on) drawGlow(w,ax+9,ay+28,10,{220,185,50});
    sf::CircleShape y(6); y.setOrigin(6,6); y.setPosition(ax+9,ay+28);
    y.setFillColor(yel_on ? sf::Color(220,185,50) : sf::Color(52,46,10)); w.draw(y);

    if (grn_on) drawGlow(w,ax+9,ay+46,12,C_GREEN_LT);
    sf::CircleShape g(6); g.setOrigin(6,6); g.setPosition(ax+9,ay+46);
    g.setFillColor(grn_on ? C_GREEN_LT : sf::Color(10,38,14)); w.draw(g);
}


static void drawVehicle(sf::RenderWindow& win, sf::Font& fnt,
                        float panelX, float panelY,
                        const VehicleAnim& v, bool flash,
                        LightState armLight)
{
    if (v.done) return;

    sf::Vector2f pos;
    float radius = 10.f;
    if (v.state == APPROACHING) {
        pos = v.entry + (v.stop - v.entry) * v.progress;
    } else if (v.state == WAITING) {
        pos = v.stop;
        pos.y += std::sin(v.waitLeft * 5.f) * 2.f;
        radius = 9.f;
    } else if (v.state == CROSSING) {
        sf::Vector2f isecCtr = {CX, CY};
        pos = v.stop + (isecCtr - v.stop) * v.progress;
        radius = 11.f;
    } else {
        sf::Vector2f isecCtr = {CX, CY};
        pos = isecCtr + (v.exitPt - isecCtr) * v.progress;
    }

    float ax = panelX + pos.x;
    float ay = panelY + pos.y;
    sf::Color col = prioColor(v.priority);

    if (v.priority==3 && flash) drawGlow(win,ax,ay,18,col);

    sf::CircleShape dot(radius); dot.setOrigin(radius,radius);
    dot.setPosition(ax,ay); dot.setFillColor(col);
    dot.setOutlineThickness(1.5f); dot.setOutlineColor({255,255,255,90});
    win.draw(dot);

    if (v.priority==3) {
        sf::CircleShape inner(4.f,5); inner.setOrigin(4,4); inner.setPosition(ax,ay);
        inner.setFillColor({255,255,255,200}); win.draw(inner);
    } else if (v.priority==2) {
        sf::CircleShape inner(3.5f); inner.setOrigin(3.5f,3.5f); inner.setPosition(ax,ay);
        inner.setFillColor({255,255,255,150}); win.draw(inner);
    }

    sf::Text lbl(v.label, fnt, 9);
    lbl.setPosition(ax - lbl.getLocalBounds().width/2.f - 1, ay - radius - 13.f);
    lbl.setFillColor({235,235,235,200});
    win.draw(lbl);

                                                                     
                                                                                    
                                                                           
    if (!v.transit && (v.state == APPROACHING || v.state == WAITING)) {
        sf::Color dotCol = (armLight == LS_GREEN)  ? sf::Color{50, 220, 80}  :
                           (armLight == LS_YELLOW) ? sf::Color{255, 200, 50} :
                                                     sf::Color{218, 50,  50};
        sf::CircleShape ind(3.5f); ind.setOrigin(3.5f, 3.5f);
        ind.setPosition(ax + radius + 3, ay - radius);
        ind.setFillColor(dotCol);
        ind.setOutlineThickness(0.8f);
        ind.setOutlineColor({255, 255, 255, 80});
        win.draw(ind);
    }
}

                                                                     
static void drawParkingLot(sf::RenderWindow& win, sf::Font& fnt,
                           float px, float py, const ISCState& st)
{
                                                                    
                                                       
                                                                              
    bool        rs   = (st.name.size() > 2 && st.name[2] == '1');
    const float LW   = 250.f;
    const float LH   = 174.f;
    const float LX   = rs ? px + 332.f : px + 8.f;
    const float LY   = py + (float)MAIN_H - LH - 6.f;
    const float HDR  = 18.f;                            
    const float LNH  = 20.f;                               
    const float COLS = 5.f;
    const float BW   = (LW - 14.f) / COLS;                                
    const float BH   = (LH - HDR - LNH - 4.f) / 2.f;                     
    const float B0X  = LX + 7.f;
    const float B0Y  = LY + HDR + LNH;

                     
    win.draw(mkRect(LX, LY, LW, LH, {7, 15, 32}, 1.5f, {40, 80, 145}));

                                                                       
    win.draw(mkRect(LX, LY, LW, HDR, {10, 26, 58}));
    drawTxt(win, fnt, "PARKING LOT", LX+5, LY+2, 9, {90,150,215}, true);
    {
        char buf[16]; std::snprintf(buf, sizeof(buf), "%d / 10", st.parkedCount);
        sf::Text ct(buf, fnt, 10);
        ct.setPosition(LX + LW - ct.getLocalBounds().width - 8, LY+2);
        ct.setFillColor(st.parkedCount >= 8 ? sf::Color{220,80,50} :
                        st.parkedCount >= 5 ? C_BUS : C_GREEN_LT);
        win.draw(ct);
    }

                                                                        
    win.draw(mkRect(LX, LY+HDR, LW, LNH, {26, 34, 52}));
    if (!rs) {
                                                                   
        for (float lx = LX+20; lx < LX+LW-10; lx += 12)
            win.draw(mkRect(lx, LY+HDR+LNH/2.f-0.5f, 7, 1, {55, 85, 130}));
        drawArrow(win, LX+10,     LY+HDR+LNH/2.f, 270, {55, 110, 185}, 4.f);
        drawTxt(win, fnt, "DRIVE IN", LX+16, LY+HDR+4, 8, {75, 120, 175});
        drawArrow(win, LX+LW-14, LY+HDR+LNH/2.f,  90, {75, 110, 180}, 4.f);
    } else {
                                                                     
        for (float lx = LX+10; lx < LX+LW-20; lx += 12)
            win.draw(mkRect(lx, LY+HDR+LNH/2.f-0.5f, 7, 1, {55, 85, 130}));
        drawArrow(win, LX+14,     LY+HDR+LNH/2.f, 270, {75, 110, 180}, 4.f);
        drawTxt(win, fnt, "DRIVE IN", LX+LW-78, LY+HDR+4, 8, {75, 120, 175});
        drawArrow(win, LX+LW-10, LY+HDR+LNH/2.f,  90, {55, 110, 185}, 4.f);
    }

                                                                       
    win.draw(mkRect(B0X, B0Y+BH, LW-14, 2, {16, 30, 60}));

                                                                       
    for (int c = 0; c <= (int)COLS; c++)
        win.draw(mkRect(B0X + c*BW - 0.5f, B0Y, 1, BH*2+2, {20, 38, 70}));

                                                                       
    for (int i = 0; i < 10; i++) {
        int   row  = i / 5, col = i % 5;
        float bx   = B0X + col * BW;
        float by   = B0Y + row * (BH + 2);
        const ParkSpot& sp = st.parkSpots[i];

                       
        win.draw(mkRect(bx, by, BW-1, BH, {9, 19, 40}));

                                                   
        char n[4]; std::snprintf(n, sizeof(n), "%d", i+1);
        drawTxt(win, fnt, n, bx+BW-10, by+2, 7, {30, 50, 85});

        if (sp.occupied) {
            sf::Color carCol = prioColor(sp.priority);

                                                            
                                                                      
                                                                          
            const float CW   = BW - 10.f;
            const float CH   = 22.f;
            const float laneY = LY + HDR + LNH/2.f - CH/2.f;                
            const float bayY  = by + (BH - CH) / 2.f;                        
            float carX = bx + 5.f;
            float carY = laneY + sp.anim * (bayY - laneY);

                                                                              
            float visTop = std::max(carY, B0Y);                                    
            float visBot = std::min(carY + CH, by + BH);
            float visH   = visBot - visTop;
            if (visH > 0) {
                              
                win.draw(mkRect(carX, visTop, CW, visH, carCol, 1.f, {255,255,255,45}));

                                                                              
                if (carY >= B0Y - 2.f && visH > 6.f)
                    win.draw(mkRect(carX+3, visTop+2, CW-6, std::min(6.f, visH-2),
                                    {(sf::Uint8)(carCol.r/4),
                                     (sf::Uint8)(carCol.g/4),
                                     (sf::Uint8)(carCol.b/4), 200}));

                                                                              
                if (sp.anim > 0.65f) {
                    float wY = carY + CH - 4.f;
                    if (wY+4 <= by+BH) {
                        win.draw(mkRect(carX+1,    wY, 5, 4, {12,12,12}));
                        win.draw(mkRect(carX+CW-6, wY, 5, 4, {12,12,12}));
                    }
                }
            }

                                                                   
            if (sp.anim > 0.6f) {
                float alpha = std::min(1.f, (sp.anim - 0.6f) / 0.4f) * 220.f;
                sf::Text lt(sp.label, fnt, 8);
                lt.setPosition(bx + (BW - lt.getLocalBounds().width) / 2.f,
                               bayY + CH + 2.f);
                lt.setFillColor({195, 210, 235, (sf::Uint8)alpha});
                win.draw(lt);
            }

        } else {
            (void)bx;
        }
    }
}

                                                                     
static void drawPanel(sf::RenderWindow& win, sf::Font& fnt,
                      float px, const ISCState& st, float t, bool flash)
{
    float py = (float)HDR_H;
    float cx = px + CX;
    float cy = py + CY;

    drawGradV(win, px, py, PNL_W, MAIN_H, {16,22,40},{10,14,28});
    win.draw(mkRect(px, py, PNL_W, MAIN_H, C_GRASS));

    win.draw(mkRect(cx-RH, py,      RH*2, cy-IH-py,               C_ROAD));
    win.draw(mkRect(cx-RH, cy+IH,   RH*2, py+MAIN_H-(cy+IH),      C_ROAD));
    win.draw(mkRect(px,    cy-RH,   cx-IH-px, RH*2,               C_ROAD));
    win.draw(mkRect(cx+IH, cy-RH,   px+PNL_W-(cx+IH), RH*2,       C_ROAD));

    win.draw(mkRect(cx-IH, cy-IH, IH*2, IH*2, C_ISEC));

                                                                       
                                                                      
                                                                       
                                                                    
    {
        bool        drs   = (st.name.size() > 2 && st.name[2] == '1');
        const float DV_W  = 16.f;
        const float DV_INSET = 56.f;
        const float DV_X  = drs ? px + (float)PNL_W - DV_INSET - DV_W
                                 : px + DV_INSET;
        const float DV_Y0 = cy + RH;                                         
        const float DV_Y1 = py + (float)MAIN_H - 174.f - 6.f + 18.f;

                              
        win.draw(mkRect(DV_X, DV_Y0, DV_W, DV_Y1 - DV_Y0, C_ROAD));
                           
        for (float dy = DV_Y0 + 6; dy < DV_Y1 - 5; dy += 13)
            win.draw(mkRect(DV_X + DV_W/2.f - 0.5f, dy, 1, 7, C_LANE));

                                                        
        sf::CircleShape ps(8.f); ps.setOrigin(8, 8);
        ps.setPosition(DV_X + DV_W/2.f, DV_Y0 - 13.f);
        ps.setFillColor({12, 58, 145});
        ps.setOutlineThickness(1.5f); ps.setOutlineColor({55, 130, 230});
        win.draw(ps);
        sf::Text pt("P", fnt, 11); pt.setStyle(sf::Text::Bold);
        pt.setPosition(DV_X + DV_W/2.f - 4.f, DV_Y0 - 18.f);
        pt.setFillColor({240, 245, 255}); win.draw(pt);

                                                               
        drawArrow(win, DV_X + DV_W/2.f, DV_Y0 + (DV_Y1-DV_Y0)*0.5f,
                  180, {120,155,195,160}, 5.f);
    }

    for (int i=0;i<3;++i) {
        win.draw(mkRect(cx-IH+4+i*16, cy+IH-12, 11,12, C_WALK));
        win.draw(mkRect(cx-IH+4+i*16, cy-IH,    11,12, C_WALK));
        win.draw(mkRect(cx-IH,  cy-IH+4+i*16, 12,11, C_WALK));
        win.draw(mkRect(cx+IH-12,cy-IH+4+i*16,12,11, C_WALK));
    }

    for (float dy=py+6; dy<cy-IH-4; dy+=17)
        win.draw(mkRect(cx-1,dy,2,10,C_LANE));
    for (float dy=cy+IH+6; dy<py+MAIN_H-8; dy+=17)
        win.draw(mkRect(cx-1,dy,2,10,C_LANE));
    for (float dx=px+6; dx<cx-IH-4; dx+=17)
        win.draw(mkRect(dx,cy-1,10,2,C_LANE));
    for (float dx=cx+IH+6; dx<px+PNL_W-8; dx+=17)
        win.draw(mkRect(dx,cy-1,10,2,C_LANE));

    sf::Color arrowC{180,180,180,130};
    drawArrow(win, cx,          py+40,        180, arrowC);
    drawArrow(win, cx,          py+MAIN_H-45, 0,   arrowC);
    drawArrow(win, px+45,       cy,            90,  arrowC);
    drawArrow(win, px+PNL_W-45, cy,            270, arrowC);

    sf::Color dirCol{210,210,210,200};
    drawTxt(win,fnt,"N", cx-5,         py+4,         13, dirCol, true);
    drawTxt(win,fnt,"S", cx-5,         py+MAIN_H-20, 13, dirCol, true);
    drawTxt(win,fnt,"W", px+4,         cy-9,         13, dirCol, true);
    drawTxt(win,fnt,"E", px+PNL_W-14, cy-9,         13, dirCol, true);

                                                                      
    LightState lN = st.emergencyActive ? (st.emergArm == 0 ? LS_GREEN : LS_RED) :
                    (st.tlPhase == LP_N_GREEN ? LS_GREEN : st.tlPhase == LP_N_YELLOW ? LS_YELLOW : LS_RED);
    LightState lS = st.emergencyActive ? (st.emergArm == 1 ? LS_GREEN : LS_RED) :
                    (st.tlPhase == LP_S_GREEN ? LS_GREEN : st.tlPhase == LP_S_YELLOW ? LS_YELLOW : LS_RED);
    LightState lW = st.emergencyActive ? (st.emergArm == 2 ? LS_GREEN : LS_RED) :
                    (st.tlPhase == LP_W_GREEN ? LS_GREEN : st.tlPhase == LP_W_YELLOW ? LS_YELLOW : LS_RED);
    LightState lE = st.emergencyActive ? (st.emergArm == 3 ? LS_GREEN : LS_RED) :
                    (st.tlPhase == LP_E_GREEN ? LS_GREEN : st.tlPhase == LP_E_YELLOW ? LS_YELLOW : LS_RED);

                                                                           
                                                                          
                                                                         
    drawLight(win, cx+RH+2,    cy-IH-84,   lN);
    drawTxt(win,fnt,"N", cx+RH+5,  cy-IH-88, 10, {200,220,255,200}, true);
    drawLight(win, cx-RH-22,   cy+IH+4,    lS);
    drawTxt(win,fnt,"S", cx-RH-19, cy+IH+2, 10, {200,220,255,200}, true);
    drawLight(win, cx-IH-26,   cy-RH-82,   lW);
    drawTxt(win,fnt,"W", cx-IH-23, cy-RH-86,10, {200,220,255,200}, true);
    drawLight(win, cx+IH+4,    cy-RH-82,   lE);
    drawTxt(win,fnt,"E", cx+IH+7,  cy-RH-86,10, {200,220,255,200}, true);

    {
        static const char* phaseNames[] = {
            "N GREEN", "N YELLOW", "S GREEN", "S YELLOW",
            "E GREEN", "E YELLOW", "W GREEN", "W YELLOW"
        };
        const char* ltxt;
        bool isGreenPhase = false;
        if (st.emergencyActive) {
            ltxt = "EMERGENCY";
        } else {
            ltxt = phaseNames[st.tlPhase];
            isGreenPhase = (st.tlPhase == LP_N_GREEN || st.tlPhase == LP_S_GREEN ||
                            st.tlPhase == LP_E_GREEN || st.tlPhase == LP_W_GREEN);
        }
        sf::Color lcol = st.emergencyActive ? C_EMERG :
                         isGreenPhase        ? C_GREEN_LT : sf::Color(220,185,50);
        drawTxt(win,fnt,ltxt, cx-34, cy-IH-90, 10, lcol, true);
    }

    if (st.emergencyActive) {
        win.draw(mkRect(cx-IH,cy-IH,IH*2,IH*2,{220,50,50,(sf::Uint8)(flash?55:20)}));
        sf::RectangleShape bdr({IH*2,IH*2});
        bdr.setPosition(cx-IH,cy-IH); bdr.setFillColor({0,0,0,0});
        bdr.setOutlineThickness(2.5f);
        bdr.setOutlineColor({220,50,50,(sf::Uint8)(flash?210:90)});
        win.draw(bdr);
    }

    {
        std::string flowArm;
        if (st.emergencyActive) {
            flowArm = "EMERGENCY";
        } else {
            int activeArm = -1;
            switch (st.tlPhase) {
            case LP_N_GREEN: case LP_N_YELLOW: activeArm = 0; break;
            case LP_S_GREEN: case LP_S_YELLOW: activeArm = 1; break;
            case LP_W_GREEN: case LP_W_YELLOW: activeArm = 2; break;
            case LP_E_GREEN: case LP_E_YELLOW: activeArm = 3; break;
            }
            static const char* aname[] = {"N","S","W","E"};
            flowArm = (activeArm >= 0) ? aname[activeArm] : "---";
        }
        std::string fl = std::string("Flow: ") + flowArm;
        sf::Text ft(fl,fnt,12); ft.setOrigin(ft.getLocalBounds().width/2.f,0);
        ft.setPosition(cx,cy-8); ft.setFillColor({200,185,55,170});
        win.draw(ft);

                                                                               
        if (!st.emergencyActive) {
            bool gph = (st.tlPhase == LP_N_GREEN || st.tlPhase == LP_S_GREEN ||
                        st.tlPhase == LP_E_GREEN || st.tlPhase == LP_W_GREEN);
            float maxT = gph ? 5.0f : 1.5f;
            float frac = std::max(0.f, std::min(1.f, st.tlTimer / maxT));
            float bx = cx - 34, by = cy + 8, bw = 68.f, bh = 5.f;
            win.draw(mkRect(bx, by, bw, bh, {18, 22, 40}));
            if (frac > 0.f)
                win.draw(mkRect(bx, by, bw * frac, bh,
                                gph ? C_GREEN_LT : sf::Color(220, 185, 50)));
        }
    }

    for (const auto& v : st.vehicles) {
        LightState armLt;
        switch (v.entryArm & 3) {
        case 0: armLt = lN; break;
        case 1: armLt = lS; break;
        case 2: armLt = lW; break;
        default: armLt = lE; break;
        }
        drawVehicle(win, fnt, px, py, v, flash, armLt);
    }

    drawParkingLot(win, fnt, px, py, st);

                                                                      
                                                                     
    {
        bool        dvrs = (st.name.size() > 2 && st.name[2] == '1');
        const float DV_INSET = 56.f;
        const float DVX  = dvrs ? px + (float)PNL_W - DV_INSET - 24.f
                                : px + DV_INSET;
        const float DVY0 = cy + RH;
        const float DVY1 = py + (float)MAIN_H - 174.f - 6.f + 18.f;
        for (const auto& dv : st.drivewayVehs) {
            float midY = DVY0 + dv.t * (DVY1 - DVY0);
            sf::Color vc = prioColor(dv.priority);
                                               
            win.draw(mkRect(DVX+3,  midY-7, 10, 14, vc, 1.f, {255,255,255,50}));
                            
            win.draw(mkRect(DVX+5,  midY-5,  6,  4,
                {(sf::Uint8)(vc.r/5),(sf::Uint8)(vc.g/5),(sf::Uint8)(vc.b/5),210}));
                             
            win.draw(mkRect(DVX+2,  midY-4,  3,  3, {12,12,12}));
            win.draw(mkRect(DVX+11, midY-4,  3,  3, {12,12,12}));
            win.draw(mkRect(DVX+2,  midY+3,  3,  3, {12,12,12}));
            win.draw(mkRect(DVX+11, midY+3,  3,  3, {12,12,12}));
        }
    }

    win.draw(mkRect(px,py,PNL_W,28,{12,16,34}));
    {
        char buf[80];
        std::snprintf(buf,sizeof(buf),
            "Spawned: %d / 15   Crossed: %d   Parked: %d / 10",
            st.spawned, st.crossed, st.parkedCount);
        drawTxt(win,fnt,buf, px+8,py+6, 11,C_DIM);
    }

    {
        float pbx = px+8, pby = py+28, pbw = PNL_W-16.f;
        win.draw(mkRect(pbx,pby,pbw,5,{22,26,45}));
        float prog = std::min(1.f, st.crossed/15.f);
        if (prog>0) win.draw(mkRect(pbx,pby,pbw*prog,5,
                                    prog>=1.f?sf::Color{40,200,80}:C_NORM));
    }

    {
        float centerX = px + PNL_W/2.f;
        float by = py + 36;
        std::string badge = st.name + " INTERSECTION";
        sf::Text btxt(badge, fnt, 13);
        btxt.setStyle(sf::Text::Bold);
        float tw = btxt.getLocalBounds().width;
        const float padX = 12.f;
        const float rectW = tw + padX*2.f;
        const float rectH = 28.f;
        const float rx = centerX - rectW/2.f;
        const float ry = by - 6.f;
        win.draw(mkRect(rx, ry, rectW, rectH, C_BADGE, 2, C_BADGE_BD));
        btxt.setPosition(centerX - tw/2.f, by);
        btxt.setFillColor({170,215,255});
        win.draw(btxt);
    }

    if (st.emergencyActive) {
        sf::Text em("!! EMERGENCY - ALL STOP !!", fnt, 14);
        em.setOrigin(em.getLocalBounds().width/2.f, 0);
        em.setPosition(px+PNL_W/2.f, py+64);
        em.setFillColor({220,55,55,(sf::Uint8)(flash?255:130)});
        em.setStyle(sf::Text::Bold);
        win.draw(em);
    }

    if (st.activityFade > 0.f) {
        float alpha = std::min(255.f, st.activityFade / 4.f * 255.f);
        sf::Color ac = st.activityCol; ac.a = (sf::Uint8)alpha;
        sf::Text at(st.activity, fnt, 12);
        at.setOrigin(at.getLocalBounds().width/2.f, 0);
        at.setPosition(px+PNL_W/2.f, py + MAIN_H - 118);
        at.setFillColor(ac);
        win.draw(at);
    }

    if (st.ipcSending) {
        std::string itxt = std::string(">>> IPC: ")
                         + (st.ipcIsEmerg ? "EMERGENCY_ALERT" : "CLEAR")
                         + " >>>";
        sf::Color ic = st.ipcIsEmerg ? C_EMERG : C_GREEN_LT;
        float ix = (px < CTR_X) ? px + PNL_W - 175 : px + 8;
        win.draw(mkRect(ix-4,py+64,170,18,{8,8,8,160}));
        drawTxt(win,fnt,itxt, ix,py+66, 11,ic,true);
    }
}

                                                                    
static void drawCenter(sf::RenderWindow& win, sf::Font& fnt,
                       float simTime, bool flash)
{
    float x = 0.f;
    float y = (float)HDR_H;
    float W = (float)CTR_W;
    float H = (float)MAIN_H;

    drawGradV(win,x,y,W,H,{8,12,26},{5,8,18});
    win.draw(mkRect(x,    y, 1, H, {35,45,80}));
    win.draw(mkRect(x+W-1,y, 1, H, {35,45,80}));

    float mx = x + W/2.f;

    win.draw(mkRect(x+6, y+6, W-12, 100, {10, 14, 28, 140}, 1.2f, {58, 44, 98}));
    drawTxt(win,fnt,"IPC CHANNEL", x+12, y+9, 12,{165,125,235},true);
    win.draw(mkRect(x+6,y+26,W-12,1,{50,35,90}));

    win.draw(mkRect(x+W-98, y+10, 84, 18, {20, 24, 42}, 1.f, {85, 68, 145}));
    drawTxt(win,fnt,"LIVE RELAY", x+W-90, y+11, 8, {160, 175, 210}, true);
    drawTxt(win,fnt,"F10 <> F11", x+12, y+31, 8, {115, 135, 185});

    float pipe1y = y + 60;
    float pipe2y = y + 95;
    float pipeX0 = x + 12, pipeX1 = x + W - 12;

    {
        win.draw(mkRect(pipeX0,pipe1y-1,pipeX1-pipeX0,2,{60,40,100}));
        win.draw(mkRect(pipeX0-1,pipe1y-8,28,16,{18,22,42},1.f,{70,55,120}));
        win.draw(mkRect(pipeX1-27,pipe1y-8,28,16,{18,22,42},1.f,{70,55,120}));
        drawTxt(win,fnt,"F10",pipeX0+4,pipe1y-3,9,{140,110,195},true);
        drawTxt(win,fnt,"F11",pipeX1-23,pipe1y-3,9,{140,110,195},true);
        drawArrow(win,mx+4,pipe1y,90,{120,85,190},6.f);

        if (g_isc[0].ipcSending) {
            float ph = std::fmod(simTime*2.5f,1.f);
            float dx = pipeX0 + ph*(pipeX1-pipeX0);
            sf::Color pc = g_isc[0].ipcIsEmerg ? C_EMERG : C_GREEN_LT;
            drawGlow(win,dx,pipe1y,8,pc);
            sf::CircleShape pkt(4.f); pkt.setOrigin(4,4); pkt.setPosition(dx,pipe1y);
            pkt.setFillColor(pc); win.draw(pkt);
            drawTxt(win,fnt, g_isc[0].ipcIsEmerg?"EMERG":"CLEAR",
                    dx-14,pipe1y+5,8,pc,true);
        }
    }
    {
        win.draw(mkRect(pipeX0,pipe2y-1,pipeX1-pipeX0,2,{60,40,100}));
        win.draw(mkRect(pipeX0-1,pipe2y-8,28,16,{18,22,42},1.f,{70,55,120}));
        win.draw(mkRect(pipeX1-27,pipe2y-8,28,16,{18,22,42},1.f,{70,55,120}));
        drawArrow(win,mx-4,pipe2y,270,{120,85,190},6.f);

        if (g_isc[1].ipcSending) {
            float ph = std::fmod(simTime*2.5f,1.f);
            float dx = pipeX1 - ph*(pipeX1-pipeX0);
            sf::Color pc = g_isc[1].ipcIsEmerg ? C_EMERG : C_GREEN_LT;
            drawGlow(win,dx,pipe2y,8,pc);
            sf::CircleShape pkt(4.f); pkt.setOrigin(4,4); pkt.setPosition(dx,pipe2y);
            pkt.setFillColor(pc); win.draw(pkt);
            drawTxt(win,fnt, g_isc[1].ipcIsEmerg?"EMERG":"CLEAR",
                    dx-14,pipe2y+5,8,pc,true);
        }
    }
    win.draw(mkRect(x+6,y+114,W-12,1,{40,30,70}));

    drawTxt(win,fnt,"VEHICLE TYPES",x+8,y+122,11,{150,150,180},true);
    struct LegItem { sf::Color c; const char* n; const char* desc; };
    LegItem items[3] = {
        {C_EMERG, "EMERGENCY", "Ambulance / Firetruck"},
        {C_BUS,   "BUS      ", "Priority 2 - Medium"},
        {C_NORM,  "NORMAL   ", "Car / Bike / Tractor"},
    };
    for (int i=0;i<3;++i) {
        float ly = y+138+i*26;
        drawGlow(win,x+18,ly+6,10,items[i].c);
        sf::CircleShape dot(6); dot.setOrigin(6,6);
        dot.setPosition(x+18,ly+6); dot.setFillColor(items[i].c);
        win.draw(dot);
        drawTxt(win,fnt,items[i].n,  x+28,ly,   10,items[i].c,true);
        drawTxt(win,fnt,items[i].desc,x+28,ly+11,9,C_DIM);
    }
    win.draw(mkRect(x+6,y+220,W-12,1,{40,30,70}));

    drawTxt(win,fnt,"TRAFFIC LIGHTS",x+8,y+227,11,{150,150,180},true);
    drawGlow(win,x+18,y+246,8,C_GREEN_LT);
    sf::CircleShape gr(6); gr.setOrigin(6,6); gr.setPosition(x+18,y+246);
    gr.setFillColor(C_GREEN_LT); win.draw(gr);
    drawTxt(win,fnt,"GREEN = Normal flow", x+28,y+239,10,{150,200,160});
    drawGlow(win,x+18,y+264,8,C_RED_LT);
    sf::CircleShape rd(6); rd.setOrigin(6,6); rd.setPosition(x+18,y+264);
    rd.setFillColor(C_RED_LT); win.draw(rd);
    drawTxt(win,fnt,"RED   = Emergency / Stop", x+28,y+257,10,{200,140,140});
    win.draw(mkRect(x+6,y+280,W-12,1,{40,30,70}));

    drawTxt(win,fnt,"VEHICLE STATES",x+8,y+287,11,{150,150,180},true);
    sf::CircleShape ap(5); ap.setOrigin(5,5); ap.setPosition(x+18,y+304);
    ap.setFillColor(C_NORM); win.draw(ap);
    drawTxt(win,fnt,"Approaching", x+28,y+296, 10,C_TEXT);
    drawTxt(win,fnt,"Moving toward intersection",x+28,y+307,9,C_DIM);
    sf::CircleShape wt(5); wt.setOrigin(5,5); wt.setPosition(x+18,y+326);
    wt.setFillColor({255,200,50}); win.draw(wt);
    drawTxt(win,fnt,"Waiting",x+28,y+318,10,{255,200,50});
    drawTxt(win,fnt,"Queued at intersection edge",x+28,y+329,9,C_DIM);
    sf::CircleShape cr(5); cr.setOrigin(5,5); cr.setPosition(x+18,y+348);
    cr.setFillColor({50,220,80}); win.draw(cr);
    drawTxt(win,fnt,"Crossing",x+28,y+340,10,{50,220,80});
    drawTxt(win,fnt,"Through intersection centre",x+28,y+351,9,C_DIM);
    win.draw(mkRect(x+6,y+364,W-12,1,{40,30,70}));

    drawTxt(win,fnt,"SIM PHASE",x+8,y+372,11,{150,150,180},true);
    {
        char ph[8]; std::snprintf(ph,sizeof(ph),"  %d / 6",g_phase);
        drawTxt(win,fnt,ph,x+8,y+387,16,{160,200,255},true);
        std::string pn = g_phaseName;
        if (pn.size() > 22) { pn = pn.substr(0,21); pn += "."; }
        drawTxt(win,fnt,pn,x+8,y+408,10,C_DIM);
    }
    win.draw(mkRect(x+6,y+425,W-12,1,{40,30,70}));

    drawTxt(win,fnt,"PROGRESS",x+8,y+432,11,{150,150,180},true);
    float pbW = W - 24;

    auto drawBar = [&](float bx,float by,float bw,float bh,
                       float val,float maxv,sf::Color fill,const char* label)
    {
        win.draw(mkRect(bx,by,bw,bh,{20,25,45},1,{40,50,80}));
        float fr = val/maxv;
        if (fr>0) win.draw(mkRect(bx+1,by+1,fr*(bw-2),bh-2,fill));
        char buf[24]; std::snprintf(buf,sizeof(buf),"%s %.0f/%.0f",label,val,maxv);
        drawTxt(win,fnt,buf,bx,by-13,10,C_DIM);
    };

    float f10cross = (float)g_isc[0].crossed, f11cross = (float)g_isc[1].crossed;
    drawBar(x+10,y+460,pbW,10,f10cross,15.f,C_NORM,"F10 crossed");
    drawBar(x+10,y+487,pbW,10,f11cross,15.f,sf::Color{80,160,220},"F11 crossed");
    float total = f10cross + f11cross;
    drawBar(x+10,y+514,pbW,12,total,30.f,
            total>=30?sf::Color{50,220,90}:C_NORM,"TOTAL");

    win.draw(mkRect(x+6,y+536,W-12,1,{40,30,70}));
    drawTxt(win,fnt,"PARKING",x+8,y+550,11,{150,150,180},true);
    {
        char buf[32];
        std::snprintf(buf,sizeof(buf),"F10: %d/10  F11: %d/10",
                      g_isc[0].parkedCount, g_isc[1].parkedCount);
        drawTxt(win,fnt,buf,x+8,y+566,10,C_DIM);
    }
    drawBar(x+10,y+596,pbW,8,(float)g_isc[0].parkedCount,10.f,C_BUS,"F10");
    drawBar(x+10,y+618,pbW,8,(float)g_isc[1].parkedCount,10.f,C_BUS,"F11");

    if (g_simDone) {
        float alpha = 180.f + 70.f*std::sin(simTime*3.f);
        win.draw(mkRect(x+6,y+622,W-12,36,{15,50,25},2,{40,160,70}));
        drawTxt(win,fnt,"SIMULATION",x+28,y+626,13,
                {60,220,90,(sf::Uint8)alpha},true);
        drawTxt(win,fnt,"COMPLETE",  x+32,y+641,13,
                {60,220,90,(sf::Uint8)alpha},true);
    }

    (void)flash;
}

                                                                     
static void drawHeader(sf::RenderWindow& win, sf::Font& fnt, float t)
{
    drawGradV(win,0,0,WIN_W,HDR_H,C_HDR_T,C_HDR_B);
    win.draw(mkRect(0,HDR_H-2,WIN_W,2,{36,58,128}));

    drawTxt(win,fnt,
            "OS Project Spring 2026  -  Two-Intersection Traffic Simulation",
            WIN_W/2.f-285, 8, 20, {175,215,255}, true);
    drawTxt(win,fnt,
            "Sohaib: System Architecture  |  Shaiman: Concurrency & Parking  |  Hassam: Traffic Control & Cleanup",
            WIN_W/2.f-385, 40, 12, C_DIM);

    if (!g_simDone) {
        float pulse = 150.f + 105.f*std::sin(t*4.f);
        drawTxt(win,fnt,"LIVE", WIN_W-65, 18, 18,
                {80,200,100,(sf::Uint8)pulse}, true);
    } else {
        float alpha = 180.f + 75.f*std::sin(t*3.f);
        win.draw(mkRect(WIN_W-185,10,178,30,{10,40,20},2,{35,140,60}));
        drawTxt(win,fnt,"  COMPLETE", WIN_W-182, 16, 15,
                {60,220,90,(sf::Uint8)alpha}, true);
    }
}

                                                                     
static void drawLog(sf::RenderWindow& win, sf::Font& fnt,
                    const std::deque<LogEntry>& log)
{
    float y0 = (float)(HDR_H + MAIN_H);
    drawGradV(win,0,y0,WIN_W,LOG_H,C_LOG_BG,{4,6,14});
    win.draw(mkRect(0,y0,WIN_W,1,{32,42,78}));

    drawTxt(win,fnt,"SIMULATION LOG", 10, y0+5, 12,{65,85,145},true);
    win.draw(mkRect(10,y0+21,WIN_W-20,1,{28,36,66}));

    int lineH = 17;
    int maxR  = (LOG_H - 28) / lineH;
    int col2x = WIN_W/2 + 10;

    int total  = (int)log.size();
    int col1n  = std::min(total, maxR);
    int col2n  = std::min(total - col1n, maxR);

    int col1s  = total - col1n;
    for (int i=col1s; i<total; ++i) {
        float ty = y0+26+(i-col1s)*lineH;
        float a  = 100.f + 155.f*(float)(i-col1s)/(float)col1n;
        sf::Color c = log[i].col; c.a=(sf::Uint8)std::min(255.f,a);
        sf::Text t(log[i].text,fnt,11); t.setPosition(10,ty); t.setFillColor(c);
        win.draw(t);
    }

    if (col2n > 0) {
        int col2s = col1s - col2n;
        for (int i=col2s; i<col1s; ++i) {
            float ty = y0+26+(i-col2s)*lineH;
            sf::Color c = log[i].col; c.a=70;
            sf::Text t(log[i].text,fnt,11); t.setPosition(col2x,ty); t.setFillColor(c);
            win.draw(t);
        }
    }
}

                                                                     
                                                                 
                                                      
                                                                      
static VehicleAnim makeTransit(const VehicleAnim& src, int entryArm)
{
    VehicleAnim tr;
    tr.id       = src.id;
    tr.priority = std::min(src.priority, 2);                                         
    tr.entryArm = entryArm;
    tr.label    = src.label;
    tr.entry    = armEntry(entryArm);                                   
    tr.stop     = armStop (entryArm);                                   
    tr.exitPt   = armEntry(entryArm ^ 1);                              
    tr.speed    = src.speed;                                           
    tr.state    = APPROACHING;
    tr.progress = 0.f;
    tr.done     = false;
    tr.transit  = true;                                            
    return tr;
}

                                                                               
static bool isArmGreen(const ISCState& st, int arm)
{
    if (st.emergencyActive) return st.emergArm == arm;
    
    const char *armName[] = {"N", "S", "W", "E"};
    const char *thisArm = armName[arm & 3];
    
    if (st.greenLight && strcmp(st.flowDir.c_str(), thisArm) == 0)
        return true;
    
    switch (arm & 3) {
    case 0: return st.tlPhase == LP_N_GREEN;
    case 1: return st.tlPhase == LP_S_GREEN;
    case 2: return st.tlPhase == LP_W_GREEN;
    case 3: return st.tlPhase == LP_E_GREEN;
    }
    return false;
}

                                                                       
                                                                         
static bool isArmActive(const ISCState& st, int arm)
{
    if (st.emergencyActive) return st.emergArm == arm;
    
    const char *armName[] = {"N", "S", "W", "E"};
    const char *thisArm = armName[arm & 3];
    
    if (st.greenLight && strcmp(st.flowDir.c_str(), thisArm) == 0)
        return true;
    
    switch (arm & 3) {
    case 0: return st.tlPhase == LP_N_GREEN || st.tlPhase == LP_N_YELLOW;
    case 1: return st.tlPhase == LP_S_GREEN || st.tlPhase == LP_S_YELLOW;
    case 2: return st.tlPhase == LP_W_GREEN || st.tlPhase == LP_W_YELLOW;
    case 3: return st.tlPhase == LP_E_GREEN || st.tlPhase == LP_E_YELLOW;
    }
    return false;
}

                                                                     
static void update(float dt)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    for (int si = 0; si < 2; ++si) {
        ISCState& st = g_isc[si];
        if (st.ipcTimer > 0) {
            st.ipcTimer -= dt;
            if (st.ipcTimer <= 0) { st.ipcTimer=0; st.ipcSending=false; }
        }
        if (!st.emergencyActive && st.activityFade > 0) st.activityFade -= dt;
        if (!st.emergencyActive && st.emergFlash   > 0) st.emergFlash   -= dt;

                                                                              
                                                                            
                                                                     
                                                                                   
        if (st.emergencyActive && st.emergHoldTimer > 0.f) {
            st.emergHoldTimer -= dt;
            if (st.emergHoldTimer <= 0.f) {
                st.emergHoldTimer  = 0.f;
                st.emergencyActive = false;
                st.emergArm        = -1;
                st.emergFlash      = 0.f;
                st.tlTimer         = 5.0f;                                        
                st.activity        = "Emergency cleared - normal cycle resumed";
                st.activityCol     = C_GREEN_LT;
                st.activityFade    = 3.f;
            }
        }

                                                                           
                                                                                  
        if (!st.emergencyActive) {
            st.tlTimer -= dt;
            if (st.tlTimer <= 0.f) {
                switch (st.tlPhase) {
                case LP_N_GREEN:  st.tlPhase = LP_N_YELLOW; st.tlTimer = 1.5f; break;
                case LP_N_YELLOW: st.tlPhase = LP_S_GREEN;  st.tlTimer = 5.0f; break;
                case LP_S_GREEN:  st.tlPhase = LP_S_YELLOW; st.tlTimer = 1.5f; break;
                case LP_S_YELLOW: st.tlPhase = LP_E_GREEN;  st.tlTimer = 5.0f; break;
                case LP_E_GREEN:  st.tlPhase = LP_E_YELLOW; st.tlTimer = 1.5f; break;
                case LP_E_YELLOW: st.tlPhase = LP_W_GREEN;  st.tlTimer = 5.0f; break;
                case LP_W_GREEN:  st.tlPhase = LP_W_YELLOW; st.tlTimer = 1.5f; break;
                case LP_W_YELLOW: st.tlPhase = LP_N_GREEN;  st.tlTimer = 5.0f; break;
                }
            }
        }

                                                                            
                                                                        
        {
            auto it = st.drivewayVehs.begin();
            while (it != st.drivewayVehs.end()) {
                it->t = std::min(1.f, it->t + dt * 0.55f);                        
                if (it->t >= 1.f) {
                                                            
                    for (int i = 0; i < 10; i++) {
                        if (!st.parkSpots[i].occupied) {
                            ParkSpot& sp = st.parkSpots[i];
                            sp.occupied = true;  sp.leaving = false;
                            sp.id       = it->id; sp.priority = it->priority;
                            std::memcpy(sp.label, it->label, sizeof(sp.label));
                            sp.anim = 0.f;
                            st.parkedCount++;
                            break;
                        }
                    }
                    it = st.drivewayVehs.erase(it);
                } else {
                    ++it;
                }
            }
        }

                                               
        for (int pi = 0; pi < 10; pi++) {
            ParkSpot& sp = st.parkSpots[pi];
            if (!sp.occupied) continue;
            if (!sp.leaving) {
                sp.anim = std::min(1.f, sp.anim + dt * 0.65f);                      
            } else {
                sp.anim -= dt * 0.65f;
                if (sp.anim <= 0.f) sp = ParkSpot{};                          
            }
        }

        for (auto& v : st.vehicles) {
            if (v.done) continue;
            switch (v.state) {
            case APPROACHING:
                v.progress += v.speed * dt;
                if (v.progress >= 1.f) {
                    v.progress = 0.f;
                    /* Enter WAITING only after reaching the stop line.
                     * Actual crossing is still gated by the light below. */
                    if (v.priority == 3) {
                        if (v.crossGranted || isArmGreen(st, v.entryArm)) {
                            v.state = CROSSING;
                            v.crossGranted = false;
                            if (!v.transit) st.crossingCount++;
                        } else {
                            v.state = WAITING;
                            v.waitLeft = 0.f;
                        }
                    } else if (v.transit) {
                        if (isArmGreen(st, v.entryArm)) {
                            v.state = CROSSING;
                            if (!v.transit) st.crossingCount++;
                        } else {
                            v.state = WAITING;
                            v.waitLeft = 0.f;
                        }
                    } else {
                        if (isArmGreen(st, v.entryArm)) {
                            v.state = CROSSING;
                            v.crossGranted = false;
                            if (!v.transit) st.crossingCount++;
                        } else {
                            v.state = WAITING;
                            v.waitLeft = 0.f;
                        }
                    }
                }
                break;
            case WAITING:
                v.waitLeft += dt;
                {
                    bool canGo;
                    if (v.priority == 3)
                        canGo = v.crossGranted || isArmGreen(st, v.entryArm);
                    else if (v.transit)
                        canGo = isArmGreen(st, v.entryArm);
                    else
                        canGo = isArmGreen(st, v.entryArm);
                    if (canGo) {
                        v.state = CROSSING; v.progress = 0.f;
                        v.crossGranted = false;
                        if (!v.transit) st.crossingCount++;
                    }
                }
                break;
            case CROSSING: {
                               
                                                                               
                                                                            
                                                                              
                                                                                    
                float spd;
                if (v.transit) {
                    spd = v.speed * 1.6f;
                } else if (st.emergencyActive && st.emergArm != v.entryArm) {
                    spd = v.speed * 8.0f;
                } else if (v.simGranted || isArmActive(st, v.entryArm)) {
                    spd = v.speed * 1.6f;
                } else {
                    spd = v.speed * 8.0f;
                }
                v.progress += spd * dt;
                if (v.progress >= 1.f) {
                    v.state = EXITING; v.progress = 0.f;
                    if (!v.transit && st.crossingCount > 0) st.crossingCount--;
                }
                break;
            }
            case EXITING:
                v.progress += v.speed * 1.2f * dt;
                if (v.progress >= 1.f) {
                                                                           
                                                       
                                                                             
                    if (!v.transit) {
                        bool exitEast = v.exitPt.x > (float)PNL_W - 20.f;
                        bool exitWest = v.exitPt.x <            20.f;
                        if (si == 0 && exitEast && g_isc[1].vehicles.size() < 14)
                            g_isc[1].vehicles.push_back(makeTransit(v, 2));
                        else if (si == 1 && exitWest && g_isc[0].vehicles.size() < 14)
                            g_isc[0].vehicles.push_back(makeTransit(v, 3));
                    }
                    v.done = true;
                }
                break;
            }
        }
        st.vehicles.erase(
            std::remove_if(st.vehicles.begin(),st.vehicles.end(),
                           [](const VehicleAnim& v){return v.done;}),
            st.vehicles.end());
                                                                                  
        if (st.vehicles.size() > 30) {
            int excess = (int)st.vehicles.size() - 30;
            for (int ei = 0; ei < excess; ei++)
                if (st.vehicles[(size_t)ei].state == CROSSING && st.crossingCount > 0)
                    st.crossingCount--;
            st.vehicles.erase(st.vehicles.begin(),
                              st.vehicles.begin() + excess);
        }
    }
}

                                                                   
        
                                                                      
int main()
{
    g_isc[0].name = "F10";
    g_isc[1].name = "F11";

                                                                    
    g_gui_hooks.on_spawn    = gui_on_spawn;
    g_gui_hooks.on_cross    = gui_on_cross;
    g_gui_hooks.on_done     = gui_on_done;
    g_gui_hooks.on_park     = gui_on_park;
    g_gui_hooks.on_unpark   = gui_on_unpark;
    g_gui_hooks.on_signal   = gui_on_signal;
    g_gui_hooks.on_ipc_send = gui_on_ipc_send;
    g_gui_hooks.on_ipc_recv = gui_on_ipc_recv;
    g_gui_hooks.on_phase    = gui_on_phase;
    g_gui_hooks.on_sim_done = gui_on_sim_done;

                                                                    
    if (pipe(pipe_f10_to_f11) != 0 || pipe(pipe_f11_to_f10) != 0) {
        perror("[GUI] pipe() failed");
        return 1;
    }

                                                                     
    std::thread simThread([] {
        std::thread t10([] {
            run_controller("F10", pipe_f11_to_f10[0], pipe_f10_to_f11[1]);
        });
        std::thread t11([] {
            run_controller("F11", pipe_f10_to_f11[0], pipe_f11_to_f10[1]);
        });
        t10.join();
        t11.join();
        if (g_gui_hooks.on_sim_done) g_gui_hooks.on_sim_done();
    });
    simThread.detach();

                                                                    
    sf::Font font;
    const char* fontPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        nullptr
    };
    bool fontOK = false;
    for (int i=0; fontPaths[i]; ++i)
        if (font.loadFromFile(fontPaths[i])) { fontOK=true; break; }

                                                                    
    sf::RenderWindow win(
        sf::VideoMode(WIN_W,WIN_H),
            "OS Project 2026  -  Traffic Simulation  |  F10 & F11",
        sf::Style::Titlebar | sf::Style::Close
    );
    win.setFramerateLimit(60);

    sf::Clock clock;
    float totalTime = 0.f;

    while (win.isOpen()) {
        sf::Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type==sf::Event::Closed ||
               (ev.type==sf::Event::KeyPressed &&
                ev.key.code==sf::Keyboard::Escape)) {
                running = 0;
                g_alive = false;
                win.close();
            }
        }

        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) dt = 0.1f;
        totalTime += dt;
        bool flash = ((int)(totalTime*5)&1)==0;

        update(dt);

        win.clear(C_BG);

        {
            std::lock_guard<std::mutex> lk(g_mtx);
            drawPanel (win,font, (float)CTR_W,           g_isc[0], totalTime, flash);
            drawPanel (win,font, (float)(CTR_W + PNL_W), g_isc[1], totalTime, flash);
            drawCenter(win,font, totalTime, flash);
        }

        if (fontOK) {
            drawHeader(win,font,totalTime);
            std::lock_guard<std::mutex> lk(g_mtx);
            drawLog(win,font,g_log);
        }

        win.display();
    }

    running = 0;
    g_alive = false;
    return 0;
}
