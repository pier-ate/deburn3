// Menu-flow state C_vt_003AC104 (g_menuFlow+0x2B0) (config/tu_split.csv, 0x67E50-0x68620).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/feheap.h"
#include "frontend/felobby.h"
#include "frontend/widgetmgr.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00067e50
// Screen C_vt_003ABE24 (g_screenMgr+0xFF0): entering shows it; the choices 0 and 2 set the race
// flags 0x4D5378/0x4D53BF, choice 3 goes on to state +0x290.
void C_vt_003AC104::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s0FF0.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
        case 2:
            reinterpret_cast<char *>(&g_game)[0x2E21F] = 1;                 // 0x4D53BF
            reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                 // 0x4D5378
            break;
        case 3:
            g_menuFlow.SetState(kState_290, 0);
            break;
        }
        break;
    }
}

// ---- 0x67EB0 C_vt_003AC11C::OnMessage: the movie / intro-screen step state ----
struct SClassMenu;
bool OpenClassMenu7B970(SClassMenu *screen);            // 0x7B970 (screens_015.cpp)
extern float g_feMovieFadeB;                            // 0x0056B0F4 (runtime-set 510/29.97)

struct SFlowState11C : CState
{
    char m_done;                        // +0x18 set once a step was started
};

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

// Screen 0x55CB74 (g_screenMgr.m_s37E4, a CMovieScreen): +4 dword, +8 float, +0xC..+0xF flags.
#define MOVIESCREEN     (&g_screenMgr.m_s37E4)
#define CLASSMENU       (reinterpret_cast<SClassMenu *>(&g_screenMgr.m_s0F98))     // 0x55A328
#define g_fe_55a330     FieldAt<int>(&g_screenMgr.m_s0F98, 8)                      // 0x55A330 selects the step

// One step screen (inlined five times, tag 0x1B..0x1F, caption string 0xCA5..0xCA9): makes the movie
// screen current, stops the loader's movie, sets up the front-end widgets and the caption.
static __forceinline void StartStep(SFlowState11C *s, int tag, int caption)
{
    SetCurrentScreen(MOVIESCREEN);
    FieldAt<char>(MOVIESCREEN, 0xF) = 0;
    if (g_fe_4D4244 != 0x18 && g_fe_4D4244 != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    FieldAt<float>(MOVIESCREEN, 8) = g_feMovieFadeB;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;          // esc112: one read per index, +1 first
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    FieldAt<char>(&g_widgetMgr, 0x64) = g_feFlag_55927D;
    FieldAt<char>(&g_widgetMgr, 0xA) = 1;
    FieldAt<char>(&g_widgetMgr, 0xB) = 0;
    FieldAt<char>(&g_widgetMgr, 0x69) = 4;
    FieldAt<float>(&g_widgetMgr, 0x5C) = -1.0f;
    FieldAt<float>(&g_widgetMgr, 0x60) = -1.0f;
    FieldAt<char>(&g_widgetMgr, 0x68) = 0;
    g_feTexDict.m_layers[hi].mode = 0x10;
    g_feTexDict.m_layers[lo].mode = 8;
    g_widgetMgr.m_w0000.Start(0);
    g_widgetMgr.m_w0000.Update();
    FieldAt<int>(&g_game, 0x2D0A8) = tag;                                           // 0x4D4248
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    FieldAt<char>(MOVIESCREEN, 0xE) = 1;
    if (FieldAt<char>(MOVIESCREEN, 0xF) != 0)
        g_widgetMgr.m_w7580.Func_C3370(true);
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[caption]);
    g_widgetMgr.m_w0A7C.Refresh();
    FieldAt<int>(MOVIESCREEN, 4) = 0;
    FieldAt<char>(MOVIESCREEN, 0xC) = 0;
    FieldAt<char>(MOVIESCREEN, 0xD) = 0;
    s->m_done = 1;
}

// FUNCTION: 0x00067eb0 ?OnMessage@C_vt_003AC11C@@ (NONMATCHING the game has a 16-aligned frame (`and esp,-16`, `this` saved in a stack slot, five full StartStep copies) where ours realigns to 8 (`and esp,-8`); CONV_ALIGN16_OBJ gives the 16 frame but breaks 0x67E50's MATCH (SetState stand-in id pushes become movs), so CONV_ALIGN_NEED is kept; tried: CONV_ALIGN_NEED, CONV_ALIGN16_OBJ; behaviour follows the disassembly)
// msg 3 (enter) clears the step and opens the class menu; msg 5 with result 0/2 starts the next step
// screen (g_fe_55a330: 0..4 the five caption screens, 5..7 play movie 0/1/2), result 3 goes on to the
// next state. A result that arrives while a step is running reopens the menu.
void C_vt_003AC11C::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();      // the original holds a 16-aligned temporary here (deleted)
    SFlowState11C *s = static_cast<SFlowState11C *>(static_cast<CState *>(this));
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (s->m_done != 0)
                goto Menu;
            g_menuFlow.SetState(kState_138, 0);
            break;
        case 0:
        case 2:
            if (s->m_done != 0)
                goto Menu;
            switch (g_fe_55a330) {
            case 0:
                StartStep(s, 0x1B, 0xCA5);
                break;
            case 1:
                StartStep(s, 0x1C, 0xCA6);
                break;
            case 2:
                StartStep(s, 0x1D, 0xCA7);
                break;
            case 3:
                StartStep(s, 0x1E, 0xCA8);
                break;
            case 4:
                StartStep(s, 0x1F, 0xCA9);
                break;
            case 7:
                reinterpret_cast<CMovieScreen *>(MOVIESCREEN)->Play(2, 8, 1);
                s->m_done = 1;
                break;
            case 5:
                reinterpret_cast<CMovieScreen *>(MOVIESCREEN)->Play(0, 8, 1);
                s->m_done = 1;
                break;
            case 6:
                reinterpret_cast<CMovieScreen *>(MOVIESCREEN)->Play(1, 8, 1);
                s->m_done = 1;
                break;
            default:
                g_menuFlow.SetState(kState_138, 0);
                break;
            }
            break;
        }
        break;

    case FLOW_MSG_ENTER:
        g_fe_55a330 = 0;
Menu:
        OpenClassMenu7B970(CLASSMENU);
        s->m_done = 0;
        break;
    }
}
