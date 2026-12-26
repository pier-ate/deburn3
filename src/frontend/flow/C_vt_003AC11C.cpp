// C_vt_003AC11C: the game's source file of row 147 of config/xcu/header_profiles.csv. Part of flow_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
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

// ---- 0x67EB0 C_vt_003AC11C::OnMessage: the movie / intro-screen step state ----
struct SClassMenu;
bool OpenClassMenu7B970(SClassMenu *screen);            // 0x7B970 (screens_015.cpp)
extern const float krIntroMovieSeconds;                 // 0x0056B0F4 (510 frames; screens/C_vt_003ABFEC.cpp)

struct SFlowState11C : CState
{
    char m_done;                        // +0x18 set once a step was started
};

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

// Screen 0x55CB74 (g_screenMgr.m_s37E4, a CMovieScreen): +4 dword, +8 float, +0xC..+0xF flags.
#define MOVIESCREEN     (&g_screenMgr.m_s37E4)
#define CLASSMENU       (reinterpret_cast<SClassMenu *>(&g_screenMgr.m_s0F98))     // 0x55A328
#define g_fe_55a330     FieldAt<int>(&g_screenMgr.m_s0F98, 8)                      // 0x55A330 selects the step

// Restarts the full-screen fader (g_widgetMgr.m_w0000) in `style` on its two heap layers: the block every
// movie/notice screen opens with (see screens C_vt_003AC06C.cpp). The original's helper held a 16-byte
// object the optimiser deleted, so its callers realign `and esp,-16`; it calls nothing (core/conv.h).
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    int layer = g_widgetMgr.m_w0000.m_layer;
    int l1 = g_widgetMgr.m_w0000.m_layer + 1;
    int l2 = g_widgetMgr.m_w0000.m_layer + 2;
    w->m_64 = g_feFade.m_19fd;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[l2].mode = 16;
    g_feFade.m_texDict.m_layers[l1].mode = 8;
    return layer;
}

static inline void MovieScreenClearF()
{
    FieldAt<char>(MOVIESCREEN, 0xF) = 0;
}

// One step screen (inlined five times, tag 0x1B..0x1F, caption string 0xCA5..0xCA9): makes the movie
// screen current, stops the loader's movie, sets up the front-end widgets and the caption.
static __forceinline void StartStep(SFlowState11C *s, int tag, int caption)
{
    SetCurrentScreen(MOVIESCREEN);
    MovieScreenClearF();
    if (g_fe_4D4244 != 0x18 && g_fe_4D4244 != 1) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
    }
    FieldAt<float>(MOVIESCREEN, 8) = krIntroMovieSeconds;
    CB3BackgroundComponent *w = &g_widgetMgr.m_w0000;
    FeFaderBegin(w, 4);
    w->Start(0);
    w->Update();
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

// FUNCTION: 0x00067eb0 ?OnMessage@C_vt_003AC11C@@
// (the `and esp,-16` frame comes from FeFaderBegin's deleted 16-byte object, inlined in each StartStep)
// msg 3 (enter) clears the step and opens the class menu; msg 5 with result 0/2 starts the next step
// screen (g_fe_55a330: 0..4 the five caption screens, 5..7 play movie 0/1/2), result 3 goes on to the
// next state. A result that arrives while a step is running reopens the menu.
void C_vt_003AC11C::OnMessage(int msg, int a, int b, int c)
{
    SFlowState11C *s = static_cast<SFlowState11C *>(static_cast<CState *>(this));
    CMovieScreen *movie = reinterpret_cast<CMovieScreen *>(MOVIESCREEN);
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
                movie->Play(2, 8, true);
                s->m_done = 1;
                break;
            case 5:
                movie->Play(0, 8, true);
                s->m_done = 1;
                break;
            case 6:
                movie->Play(1, 8, true);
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
