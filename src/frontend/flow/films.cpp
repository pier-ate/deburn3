// Menu-flow state of the menu of films (CB3MyBurnoutExtrasState): the menu CB3MyBurnoutExtrasPage and the film chosen in it.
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

struct SClassMenu;
bool PrepareVideosPage(SClassMenu *screen);            // 0x7B970 (filmmenu.cpp)
extern const float krIntroMovieSeconds;                 // 0x0056B0F4 (510 frames; screens/moviescreen.cpp)

#define MOVIESCREEN     (&g_screenMgr.m_movie)
#define CLASSMENU       (reinterpret_cast<SClassMenu *>(&g_screenMgr.m_myBurnoutExtras))     // 0x55A328

// Restarts the full-screen fader (g_widgetMgr.m_background) in `style` on its two heap layers: the block every
// movie/notice screen opens with (see screens notice.cpp).
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int l1 = g_widgetMgr.m_background.m_layer + 1;
    int l2 = g_widgetMgr.m_background.m_layer + 2;
    w->m_loadingShown = g_feFade.m_loading;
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
    MOVIESCREEN->m_keepMusic = false;
}

// Starts one of the five films with a title (film 0x1B..0x1F, title text 0xCA5..0xCA9): makes the movie screen
// current, stops the loader's movie, sets up the front-end widgets and the title.
static __forceinline void StartStep(CB3MyBurnoutExtrasState *s, int tag, int caption)
{
    SetCurrentScreen(MOVIESCREEN);
    MovieScreenClearF();
    if (g_movieState != 0x18 && g_movieState != 1) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
    }
    MOVIESCREEN->m_fadeTime = krIntroMovieSeconds;
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    FeFaderBegin(w, 4);
    w->Start(0);
    w->Update();
    *(int *)((char *)&g_game + 0x2D0A8) = tag;                                      // 0x4D4248
    g_widgetMgr.m_prompts.Prepare(0x10, 3);
    MOVIESCREEN->m_skippable = true;
    if (MOVIESCREEN->m_keepMusic)
        g_widgetMgr.m_credits.Prepare(true);
    g_widgetMgr.m_heading.SetText(5, g_textBank->strings[caption]);
    g_widgetMgr.m_promptBar.Refresh();
    MOVIESCREEN->m_phase = 0;
    MOVIESCREEN->m_streamReady = false;
    MOVIESCREEN->m_movieReady = false;
    s->m_done = 1;
}

// FUNCTION: 0x00067eb0 ?OnMessage@CB3MyBurnoutExtrasState@@
// msg 3 (enter) opens the menu on its first entry; msg 5 with result 0/2 starts the chosen film (the menu's m_result: 0..4
// the five with a title, 5..7 movie 0/1/2), result 3 goes back to the driver details. A result that arrives while
// a film is running reopens the menu.
void CB3MyBurnoutExtrasState::OnMessage(int msg, int a, int b, int c)
{
    CB3MyBurnoutExtrasState *s = this;
    CMovieScreen *movie = reinterpret_cast<CMovieScreen *>(MOVIESCREEN);
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (s->m_done != 0)
                goto Menu;
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        case 0:
        case 2:
            if (s->m_done != 0)
                goto Menu;
            switch (g_screenMgr.m_myBurnoutExtras.m_result) {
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
                g_menuFlow.SetState(kMenuStateMyBurnout, 0);
                break;
            }
            break;
        }
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutExtras.m_result = 0;
Menu:
        PrepareVideosPage(CLASSMENU);
        s->m_done = 0;
        break;
    }
}
