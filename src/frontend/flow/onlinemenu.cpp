// Menu-flow state of the online main menu and what is opened from it (CB3OnlineMenuState, g_menuFlow+0x5B0). +0x18 says which
// screen is shown: 0 the menu, 1 the lobbies, 2 the list of players, 3 a report, 4 a player's statistics.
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
#include "frontend/onlineflowscreens.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/reportplayer.h"
#include "frontend/online/playerlist.h"
#include "frontend/online/lobbylist.h"
#include "frontend/online/onlinefe.h"
#include "cg1/unicode.h"
#include "core/textbank.h"

// Opens the list of lobbies (0xA4900).
#include "frontend/online/lobbylist.h"
#define OnlineListOpen(s, a, b) ((CB3OnlineLobbySelectPage *)(void *)(s))->Activate((a), (b) != 0)

struct SFlowState164 : CState
{
    int m_mode;                         // +0x18
};

static inline SFlowState164 *View(CB3OnlineMenuState *s)
{
    return static_cast<SFlowState164 *>(static_cast<CState *>(s));
}

// A result of the statistics (sub-state 4). The same body as OnlineMenuReportResult: the linker folds the two into one at
// 0x6EBA0. Keep the two bodies identical.
void __stdcall FlowState164_Mode4(int result, CB3OnlineMenuState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case 1:
    case 3:
        View(state)->m_mode = 2;
        OnlineFriendsActivate(&g_screenMgr.m_onlinePlayersMenu);
        break;
    }
}

static inline CB3OnlinePlayersMenuPage *FriendsScreen()
{
    return reinterpret_cast<CB3OnlinePlayersMenuPage *>(&g_screenMgr.m_onlinePlayersMenu);
}
void __stdcall OnlineMenuLobbiesResult(int result, CB3OnlineMenuState *state);
void __stdcall OnlineMenuReportResult(int result, CB3OnlineMenuState *state);
void OnlineMenuPlayersResult(int result, CB3OnlineMenuState *state);
void OnlineMenuResult(int result, CB3OnlineMenuState *state);

// FUNCTION: 0x0006e730 ?OnMessage@CB3OnlineMenuState@@
// Entering from the friends list (kMenuStateOnlineBuddies) reopens the screen it was left in; entering from the lobby
// (kMenuStateOnlineOpenLobby) logs the friends' client in and opens the list of lobbies; otherwise the menu opens. Results go to
// the handler of the shown screen.
void CB3OnlineMenuState::OnMessage(int msg, int a, int b, int c)
{
    SFlowState164 *self = View(this);
    switch (msg) {
    case FLOW_MSG_INIT:
        self->m_mode = 0;
        return;
    case FLOW_MSG_ENTER: {
        CgsID from = reinterpret_cast<CState *>(b)->m_id;
        if (from == kMenuStateOnlineBuddies) {
            switch (self->m_mode) {
            case 1:
                OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, -1, 0);
                return;
            case 2:
                OnlineFriendsActivate(&g_screenMgr.m_onlinePlayersMenu);
                return;
            case 3:
                reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback)
                    ->Activate(reinterpret_cast<const unsigned short *>(FriendsScreen()->m_name), 0);
                return;
            case 4:
                OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, FriendsScreen()->m_name);
                return;
            }
        } else if (from == kMenuStateOnlineOpenLobby) {
            self->m_mode = 1;
            OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, -1, 0);
            char user[104];
            char password[104];
            UnicodeToUtf8(g_textBank->strings[0x16], user, 100);
            UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
            g_buddyClient.SetLogin(user, password, g_onlineLocales[g_language]);
            FeBuddyLogin(&g_buddyClient);
            return;
        } else {
            self->m_mode = 0;
        }
        reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
        return;
    }
    case FLOW_MSG_RESULT:
        switch (self->m_mode) {
        case 1:
            OnlineMenuLobbiesResult(b, this);
            return;
        case 2:
            OnlineMenuPlayersResult(b, this);
            return;
        case 3:
            OnlineMenuReportResult(b, this);
            return;
        case 4:
            FlowState164_Mode4(b, this);
            return;
        default:
            OnlineMenuResult(b, this);
            return;
        }
    }
}

// FUNCTION: 0x0006e950
// A result of the menu (g_screenMgr+0x4BC0): 1 opens what the highlighted entry stands for.
void OnlineMenuResult(int result, CB3OnlineMenuState *state)
{
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 0);
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case 1:
        switch (reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->m_list.pos) {
        case 0:
            g_menuFlow.SetState(kMenuStateOnlineOptimatch, 1);
            break;
        case 1:
            g_menuFlow.SetState(kMenuStateOnlineOptimatch, 0);
            break;
        case 2:
            View(state)->m_mode = 1;
            OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, -1, 0);
            break;
        case 4:
            g_menuFlow.SetState(kMenuStateOnlineNews, 0);
            break;
        case 3:
            g_menuFlow.SetState(kMenuStateOnlineRankings, 0);
            break;
        case 5:
            View(state)->m_mode = 2;
            OnlineFriendsActivate(&g_screenMgr.m_onlinePlayersMenu);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006ea50
// A result of the list of lobbies: 1 goes into the chosen one.
void __stdcall OnlineMenuLobbiesResult(int result, CB3OnlineMenuState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
        break;
    case 1:
    {
        // The chosen lobby is remembered in the flow and also passed on to the next state.
        int value = *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_screenMgr.m_onlineLobbySelect) + 4);
        *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_menuFlow) + 0x6AC) = value;
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, value);
        break;
    }
    }
}

// FUNCTION: 0x0006eac0
// A result of the list of players: 0x2A reports the chosen one, 0x2C shows their statistics, 0x1B and 0x1A are the
// keyboard's (typed, left). Case 0x19 must stay, with `return`.
void OnlineMenuPlayersResult(int result, CB3OnlineMenuState *state)
{
    switch (result) {
    case 1:
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
        break;
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case 0x2a:
        View(state)->m_mode = 3;
        reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback)
            ->Activate(reinterpret_cast<const unsigned short *>(FriendsScreen()->m_name), 0);
        break;
    case 0x2c:
        View(state)->m_mode = 4;
        OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, FriendsScreen()->m_name);
        break;
    case 0x1b:
        FriendsScreen()->OnKeyboardDone();
        break;
    case 0x1a:
        FriendsScreen()->ResumeFromState3();
        break;
    case 0x19:
        return;
    }
}

// FUNCTION: 0x0006eba0
// A result of the report screen (sub-state 3): back to the list of players.
void __stdcall OnlineMenuReportResult(int result, CB3OnlineMenuState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case 1:
    case 3:
        View(state)->m_mode = 2;
        OnlineFriendsActivate(&g_screenMgr.m_onlinePlayersMenu);
        break;
    }
}
