// Menu-flow state of being in an online lobby (CB3OnlineOpenLobbyState, g_menuFlow+0x928; screen g_lobbyRoomScreen). m_mode says
// which screen is shown: the lobby, the report about a player or a player's statistics.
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
#include "frontend/frontendrequest.h"
#include "frontend/online/lobbyroom.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/reportplayer.h"
#include "frontend/onlineflowscreens.h"

// 0x6EF70: a result of the lobby screen.
void OpenLobbyResult(int result, CB3OnlineOpenLobbyState *state);

// The same body as OpenLobbyReportResult: the linker folds the two into one at 0x6F0C0. Keep the two bodies identical.
void __stdcall OpenLobbyStatisticsResult(int result, CB3OnlineOpenLobbyState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineOpenLobbyState::MODE_LOBBY;
        g_lobbyRoomScreen.Open();
        break;
    }
}
void OpenLobbyResult(int result, CB3OnlineOpenLobbyState *state);
void __stdcall OpenLobbyReportResult(int result, CB3OnlineOpenLobbyState *state);

// FUNCTION: 0x0006eee0
// Enter: opens the lobby screen, or goes to the awards first when an online event has just ended.
void CB3OnlineOpenLobbyState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        // Set when an online event ends (raceresults.cpp), cleared when the awards have been shown (awards.cpp).
        if (g_frontEndRequest.m_onlinePending) {
            g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
            return;
        }
        m_mode = MODE_LOBBY;
        g_lobbyRoomScreen.Open();
        break;

    case FLOW_MSG_RESULT:
        switch (m_mode) {
        case MODE_LOBBY:
            OpenLobbyResult(b, this);
            break;
        case MODE_REPORT:
            OpenLobbyReportResult(b, this);
            break;
        case MODE_STATISTICS:
            OpenLobbyStatisticsResult(b, this);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006ef70
// A result of the lobby menu itself: picks the next flow state, or opens the report or the statistics of a player.
void OpenLobbyResult(int result, CB3OnlineOpenLobbyState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        switch (g_lobbyRoomScreen.m_list.pos) {
        case CB3OnlineOpenLobbyPage::ENTRY_JOIN_GAME:
            g_menuFlow.SetState(kMenuStateOnlineJoinGame, 0);
            break;
        case CB3OnlineOpenLobbyPage::ENTRY_CREATE_GAME:
            g_menuFlow.SetState(kMenuStateOnlineGameCreate, 0);
            break;
        }
        break;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        break;
    case CFrontEndShared::RESULT_KEYBOARD_DONE:
        g_lobbyRoomScreen.OnKeyboardDone();
        break;
    case CFrontEndShared::RESULT_OPEN_KEYBOARD:
        g_lobbyRoomScreen.StartChat();
        break;
    case CFrontEndShared::RESULT_KEYBOARD_LEFT:
        g_lobbyRoomScreen.LeaveKeyboard();
        break;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 0);
        break;
    case CFrontEndShared::RESULT_REPORT_PLAYER:
        state->m_mode = CB3OnlineOpenLobbyState::MODE_REPORT;
        reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback)
            ->Activate(reinterpret_cast<const unsigned short *>(g_lobbyRoomScreen.m_name), CB3OnlineFeedbackPage::MODE_LOBBY_PLAYER);
        break;
    case CFrontEndShared::RESULT_PLAYER_STATS:
        state->m_mode = CB3OnlineOpenLobbyState::MODE_STATISTICS;
        OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, g_lobbyRoomScreen.m_name);
        break;
    }
}

// FUNCTION: 0x0006f0c0
// A result of the report screen, and with its twin above of the statistics: back to the lobby (code 1 or 3).
void __stdcall OpenLobbyReportResult(int result, CB3OnlineOpenLobbyState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineOpenLobbyState::MODE_LOBBY;
        g_lobbyRoomScreen.Open();
        break;
    }
}
