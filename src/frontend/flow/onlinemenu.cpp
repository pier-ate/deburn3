// Menu-flow state of the online main menu and what is opened from it (CB3OnlineMenuState, g_menuFlow+0x5B0): the list of lobbies,
// the list of players, a report and a player's statistics.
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

// A result of the statistics. The same body as OnlineMenuReportResult: the linker folds the two into one at
// 0x6EBA0. Keep the two bodies identical.
void __stdcall OnlineMenuStatisticsResult(int result, CB3OnlineMenuState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineMenuState::MODE_PLAYERS;
        OnlinePlayersActivate(&g_screenMgr.m_onlinePlayersMenu);
        break;
    }
}

static inline CB3OnlinePlayersMenuPage *PlayersScreen()
{
    return reinterpret_cast<CB3OnlinePlayersMenuPage *>(&g_screenMgr.m_onlinePlayersMenu);
}
void __stdcall OnlineMenuLobbiesResult(int result, CB3OnlineMenuState *state);
void __stdcall OnlineMenuReportResult(int result, CB3OnlineMenuState *state);
void OnlineMenuPlayersResult(int result, CB3OnlineMenuState *state);
void OnlineMenuResult(int result, CB3OnlineMenuState *state);

// FUNCTION: 0x0006e730 ?OnMessage@CB3OnlineMenuState@@
// Entering from the friends list (kMenuStateOnlineBuddies) reopens the screen it was left in; entering from the lobby
// (kMenuStateOnlineOpenLobby) opens the list of lobbies and tells the friends that the player is online; otherwise the menu
// opens. Results go to the handler of the shown screen.
void CB3OnlineMenuState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        m_mode = MODE_MENU;
        return;
    case FLOW_MSG_ENTER: {
        CgsID from = reinterpret_cast<CState *>(b)->m_id;
        if (from == kMenuStateOnlineBuddies) {
            switch (m_mode) {
            case MODE_LOBBIES:
                OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, -1, 0);
                return;
            case MODE_PLAYERS:
                OnlinePlayersActivate(&g_screenMgr.m_onlinePlayersMenu);
                return;
            case MODE_REPORT:
                reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback)
                    ->Activate(reinterpret_cast<const unsigned short *>(PlayersScreen()->m_name), CB3OnlineFeedbackPage::MODE_PLAYER);
                return;
            case MODE_STATISTICS:
                OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, PlayersScreen()->m_name);
                return;
            }
        } else if (from == kMenuStateOnlineOpenLobby) {
            // The lobby was left: tell the friends that the player is only online.
            m_mode = MODE_LOBBIES;
            OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, -1, 0);
            char sameGame[104];
            char otherGame[104];
            UnicodeToUtf8(g_textBank->strings[TEXT_ONLINE], sameGame, 100);
            UnicodeToUtf8(g_textBank->strings[TEXT_PLAYING_BURNOUT_3], otherGame, 100);
            g_buddyClient.SetStatusTexts(sameGame, otherGame, g_onlineLocales[g_language]);
            FeBuddySendPresence(&g_buddyClient);
            return;
        } else {
            m_mode = MODE_MENU;
        }
        reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
        return;
    }
    case FLOW_MSG_RESULT:
        switch (m_mode) {
        case MODE_LOBBIES:
            OnlineMenuLobbiesResult(b, this);
            return;
        case MODE_PLAYERS:
            OnlineMenuPlayersResult(b, this);
            return;
        case MODE_REPORT:
            OnlineMenuReportResult(b, this);
            return;
        case MODE_STATISTICS:
            OnlineMenuStatisticsResult(b, this);
            return;
        default:
            OnlineMenuResult(b, this);
            return;
        }
    }
}

// FUNCTION: 0x0006e950
// A result of the menu (g_screenMgr+0x4BC0): accept opens what the highlighted entry stands for.
void OnlineMenuResult(int result, CB3OnlineMenuState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 0);
        break;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case CFrontEndShared::RESULT_DONE:
        switch (reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->m_list.pos) {
        case CB3OnlineMenuState::ENTRY_QUICK_MATCH:
            g_menuFlow.SetState(kMenuStateOnlineOptimatch, 1);
            break;
        case CB3OnlineMenuState::ENTRY_OPTIMATCH:
            g_menuFlow.SetState(kMenuStateOnlineOptimatch, 0);
            break;
        case CB3OnlineMenuState::ENTRY_LOBBIES:
            state->m_mode = CB3OnlineMenuState::MODE_LOBBIES;
            OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, -1, 0);
            break;
        case CB3OnlineMenuState::ENTRY_NEWS:
            g_menuFlow.SetState(kMenuStateOnlineNews, 0);
            break;
        case CB3OnlineMenuState::ENTRY_RANKINGS:
            g_menuFlow.SetState(kMenuStateOnlineRankings, 0);
            break;
        case CB3OnlineMenuState::ENTRY_PLAYERS:
            state->m_mode = CB3OnlineMenuState::MODE_PLAYERS;
            OnlinePlayersActivate(&g_screenMgr.m_onlinePlayersMenu);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006ea50
// A result of the list of lobbies: accept goes into the chosen one.
void __stdcall OnlineMenuLobbiesResult(int result, CB3OnlineMenuState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineMenuState::MODE_MENU;
        reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
        break;
    case CFrontEndShared::RESULT_DONE:
    {
        // The chosen lobby (CB3OnlineLobbySelectPage::m_roomId) is remembered in the flow and also passed on to the next state.
        int lobbyId = *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_screenMgr.m_onlineLobbySelect) + 4);
        g_menuFlow.m_onlineLoginToLobby.m_lobbyId = lobbyId;
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, lobbyId);
        break;
    }
    }
}

// FUNCTION: 0x0006eac0
// A result of the list of players: a report on the chosen one, their statistics, or the keyboard that types a mail to them.
// The last case must stay, with `return`.
void OnlineMenuPlayersResult(int result, CB3OnlineMenuState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineMenuState::MODE_MENU;
        reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
        break;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case CFrontEndShared::RESULT_REPORT_PLAYER:
        state->m_mode = CB3OnlineMenuState::MODE_REPORT;
        reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback)
            ->Activate(reinterpret_cast<const unsigned short *>(PlayersScreen()->m_name), CB3OnlineFeedbackPage::MODE_PLAYER);
        break;
    case CFrontEndShared::RESULT_PLAYER_STATS:
        state->m_mode = CB3OnlineMenuState::MODE_STATISTICS;
        OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, PlayersScreen()->m_name);
        break;
    case CFrontEndShared::RESULT_KEYBOARD_DONE:
        PlayersScreen()->OnKeyboardDone();
        break;
    case CFrontEndShared::RESULT_KEYBOARD_LEFT:
        PlayersScreen()->OnKeyboardCancel();
        break;
    case CFrontEndShared::RESULT_OPEN_KEYBOARD:
        return;
    }
}

// FUNCTION: 0x0006eba0
// A result of the report screen: back to the list of players.
void __stdcall OnlineMenuReportResult(int result, CB3OnlineMenuState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        break;
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineMenuState::MODE_PLAYERS;
        OnlinePlayersActivate(&g_screenMgr.m_onlinePlayersMenu);
        break;
    }
}
