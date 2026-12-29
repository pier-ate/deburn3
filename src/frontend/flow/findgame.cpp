// Menu-flow state of looking for an online game (CB3OnlineOptimatchState, g_menuFlow+0x808): the screen with the wishes for the
// game (g_screenMgr.m_onlineOptimatchOptions), then the list of games found (g_screenMgr.m_onlineOptimatchMenu). In mode 1 the wishes are skipped.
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
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/screenviews.h"
#include "frontend/gamebrowserview.h"
#include "frontend/online/onlinefe.h"
#include "cg1/statemachine.h"
#include "core/conv.h"

static inline CLobbyScreenView &Lobby() { return *(CLobbyScreenView *)&g_screenMgr.m_onlineOptimatchMenu; }

// The state's data. The filter screen edits the filter record.
struct SFlowState180 : CState
{
    enum { SCREEN_GAMES, SCREEN_FILTER };
    enum { SEARCH_QUICK_MATCH = 1 };        // any game at once, without the filter

    int          m_screen;                  // +0x18 the screen that is up
    int          m_searchMode;              // +0x1C SetState's argument
    SLobbyFilter m_filter;                  // +0x20
};

// FUNCTION: 0x0006f0e0 ?OnMessage@CB3OnlineOptimatchState@@UAEXHHHH@Z
// Entering opens the filter screen, or for a quick match the list of games at once; coming back from the friends list (its id
// is tested as two halves) opens again what was up. A result of the screen (a) joins the chosen game or goes on or back.
void CB3OnlineOptimatchState::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    SFlowState180 *self = static_cast<SFlowState180 *>(static_cast<CState *>(this));
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (a) {
        case CFrontEndShared::RESULT_DONE:
            switch (self->m_screen) {
            case SFlowState180::SCREEN_FILTER:
                self->m_screen = SFlowState180::SCREEN_GAMES;
                Lobby().Activate(self->m_searchMode, &self->m_filter);
                return;
            case SFlowState180::SCREEN_GAMES:
                g_tourTrack = *(CgsID *)&Lobby().m_trackLo;
                g_onlineRaceType = Lobby().m_gameMode;
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
                return;
            }
            return;
        case CFrontEndShared::RESULT_BACK:
            switch (self->m_screen) {
            case SFlowState180::SCREEN_FILTER:
                g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
                return;
            case SFlowState180::SCREEN_GAMES:
                if (self->m_searchMode == SFlowState180::SEARCH_QUICK_MATCH) {
                    g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
                    return;
                }
                g_screenMgr.m_onlineOptimatchOptions.Prepare(&self->m_filter);
                self->m_screen = SFlowState180::SCREEN_FILTER;
                return;
            }
            return;
        case CFrontEndShared::RESULT_LEAVE_LIST:
            if (self->m_searchMode == SFlowState180::SEARCH_QUICK_MATCH) {
                g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
                return;
            }
            g_screenMgr.m_onlineOptimatchOptions.Prepare(&self->m_filter);
            self->m_screen = SFlowState180::SCREEN_FILTER;
            return;
        case CFrontEndShared::RESULT_CREATE_GAME:
            g_menuFlow.SetState(kMenuStateOnlineGameCreate, 0);
            return;
        case CFrontEndShared::RESULT_FRIENDS_LIST:
            g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
            return;
        }
        return;
    case STATEMSG_ENTER:
        if (((int *)a)[2] == (int)0x8A91F137 && ((int *)a)[3] == 0x94413E2F) {
            if (self->m_screen != SFlowState180::SCREEN_GAMES) {
                g_screenMgr.m_onlineOptimatchOptions.Prepare(&self->m_filter);
                return;
            }
            Lobby().Activate(self->m_searchMode, &self->m_filter);
            return;
        }
        self->m_searchMode = b;
        g_onlineCarId = 0;
        g_onlineCarIdHi = 0;
        if (self->m_searchMode == SFlowState180::SEARCH_QUICK_MATCH) {
            Lobby().Activate(SFlowState180::SEARCH_QUICK_MATCH, &self->m_filter);
            self->m_screen = SFlowState180::SCREEN_GAMES;
            return;
        }
        self->m_filter.rankLimit = 0;
        self->m_filter.language = 0;
        self->m_filter.gameMode = 5;        // any
        g_screenMgr.m_onlineOptimatchOptions.Prepare(&self->m_filter);
        self->m_screen = SFlowState180::SCREEN_FILTER;
        return;
    case STATEMSG_INIT:
        self->m_screen = SFlowState180::SCREEN_FILTER;
        return;
    }
}
