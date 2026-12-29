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
#include "game/b3game.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/feheap.h"
#include "frontend/carpictures.h"
#include "frontend/widgetmgr.h"
#include "frontend/flowscreens.h"

struct SFilmMenu;                       // filmmenu.cpp's own description of the page CB3MyBurnoutExtrasPage
bool PrepareVideosPage(SFilmMenu *screen);            // 0x7B970 (filmmenu.cpp)
extern const float krIntroMovieSeconds;                 // 0x0056B0F4 (510 frames; screens/mainmenuupdate.cpp)

#define MOVIESCREEN     (&g_screenMgr.m_movie)
#define FILMMENU       (reinterpret_cast<SFilmMenu *>(&g_screenMgr.m_myBurnoutExtras))     // 0x55A328

// Restarts the full-screen fader (g_widgetMgr.m_background) in `style` on its two layers: the block every
// movie/notice screen opens with (see screens playvideo.cpp).
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    w->m_loadingShown = g_frontEndShared.m_loading;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    return layer;
}

static inline void MovieScreenClearF()
{
    MOVIESCREEN->m_keepMusic = false;
}

// Starts one of the five films with a title (`film`: an EFeMovie): makes the movie screen current, stops the loader's movie,
// sets up the front-end widgets and the title.
static __forceinline void StartStep(CB3MyBurnoutExtrasState *s, int film, int caption)
{
    SetCurrentScreen(MOVIESCREEN);
    MovieScreenClearF();
    if (g_movieState != MOVIESTATE_CLOSED && g_movieState != MOVIESTATE_OPENING) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
    }
    MOVIESCREEN->m_fadeTime = krIntroMovieSeconds;
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    FeFaderBegin(w, 4);
    w->Start(0);
    w->LayPattern();
    g_frontEnd.m_movieNumber = film;
    g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    MOVIESCREEN->m_skippable = true;
    if (MOVIESCREEN->m_keepMusic)
        g_widgetMgr.m_credits.Prepare(true);
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[caption]);
    g_widgetMgr.m_promptBar.Refresh();
    MOVIESCREEN->m_phase = 0;
    MOVIESCREEN->m_streamReady = false;
    MOVIESCREEN->m_movieReady = false;
    s->m_filmRunning = 1;
}

// FUNCTION: 0x00067eb0 ?OnMessage@CB3MyBurnoutExtrasState@@
// Entering opens the menu on its first entry. Accept starts the chosen film, back leads to the driver details. A result that
// arrives while a film is running reopens the menu. m_filmRunning means that a film is running, not that it is over.
void CB3MyBurnoutExtrasState::OnMessage(int msg, int a, int b, int c)
{
    CB3MyBurnoutExtrasState *s = this;
    CB3MoviePage *movie = MOVIESCREEN;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            if (s->m_filmRunning != 0)
                goto Menu;
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE_2:
            if (s->m_filmRunning != 0)
                goto Menu;
            switch (g_screenMgr.m_myBurnoutExtras.m_result) {
            case CB3MyBurnoutExtrasPage::ENTRY_COMPACT:
                StartStep(s, FEMOVIE_COMPACT_UNLOCKED, TEXT_COMPACT_UNLOCKED);
                break;
            case CB3MyBurnoutExtrasPage::ENTRY_MUSCLE:
                StartStep(s, FEMOVIE_MUSCLE_UNLOCKED, TEXT_MUSCLE_UNLOCKED);
                break;
            case CB3MyBurnoutExtrasPage::ENTRY_COUPE:
                StartStep(s, FEMOVIE_COUPE_UNLOCKED, TEXT_COUPE_UNLOCKED);
                break;
            case CB3MyBurnoutExtrasPage::ENTRY_SPORTS:
                StartStep(s, FEMOVIE_SPORTS_UNLOCKED, TEXT_SPORTS_UNLOCKED);
                break;
            case CB3MyBurnoutExtrasPage::ENTRY_SUPER:
                StartStep(s, FEMOVIE_SUPER_UNLOCKED, TEXT_SUPER_UNLOCKED);
                break;
            // The number for Play is the film's place in kUnlockedFilms: all race events, all crash events, the credits.
            case CB3MyBurnoutExtrasPage::ENTRY_CREDITS:
                movie->Play(2, CB3MoviePage::KIND_UNLOCKED_FILM, true);
                s->m_filmRunning = 1;
                break;
            case CB3MyBurnoutExtrasPage::ENTRY_RACE_EVENTS:
                movie->Play(0, CB3MoviePage::KIND_UNLOCKED_FILM, true);
                s->m_filmRunning = 1;
                break;
            case CB3MyBurnoutExtrasPage::ENTRY_CRASH_EVENTS:
                movie->Play(1, CB3MoviePage::KIND_UNLOCKED_FILM, true);
                s->m_filmRunning = 1;
                break;
            default:
                g_menuFlow.SetState(kMenuStateMyBurnout, 0);
                break;
            }
            break;
        }
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutExtras.m_result = CB3MyBurnoutExtrasPage::ENTRY_COMPACT;
Menu:
        PrepareVideosPage(FILMMENU);
        s->m_filmRunning = 0;
        break;
    }
}
