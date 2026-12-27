// Menu-flow state of being in an online lobby (CB3OnlineOpenLobbyState, g_menuFlow+0x928; screen g_screenBDF4). +0x18 says which
// screen is shown: 0 the lobby, 1 a report, 2 a player's statistics.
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

struct SFlowState130 : CState
{
    int m_mode;                         // +0x18
};

// 0x6EF70: a result of the lobby screen.
void FlowState130_Mode0Result(int result, CB3OnlineOpenLobbyState *state);

// The same body as PromptResult: the linker folds the two into one at 0x6F0C0. Keep the two bodies identical.
void __stdcall FlowState130_PromptResult2(int result, CB3OnlineOpenLobbyState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case 1:
    case 3:
        static_cast<SFlowState130 *>(static_cast<CState *>(state))->m_mode = 0;
        g_screenBDF4.Open();
        break;
    }
}
void FlowState130_Mode0Result(int result, CB3OnlineOpenLobbyState *state);
void __stdcall FlowState130_PromptResult(int result, CB3OnlineOpenLobbyState *state);

// FUNCTION: 0x0006eee0
// Enter: opens the lobby screen, or goes to the awards first when an online event has just ended.
void CB3OnlineOpenLobbyState::OnMessage(int msg, int a, int b, int c)
{
    SFlowState130 *self = static_cast<SFlowState130 *>(static_cast<CState *>(this));
    switch (msg) {
    case FLOW_MSG_ENTER:
        // 0x463D4B, read at 0x6EF32
        if (g_frontEndRequest.m_onlinePending) {
            g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
            return;
        }
        self->m_mode = 0;
        g_screenBDF4.Open();
        break;

    case FLOW_MSG_RESULT:
        switch (self->m_mode) {
        case 0:
            FlowState130_Mode0Result(b, this);
            break;
        case 1:
            FlowState130_PromptResult(b, this);
            break;
        case 2:
            FlowState130_PromptResult2(b, this);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006ef70
// The lobby menu's result codes while the menu itself is up (mode 0): picks the next flow state
// or opens one of the prompts (modes 1 and 2).
void FlowState130_Mode0Result(int result, CB3OnlineOpenLobbyState *state)
{
    SFlowState130 *self = static_cast<SFlowState130 *>(static_cast<CState *>(state));
    switch (result) {
    case 1:
        switch (g_screenBDF4.m_list.pos) {
        case 1:
            g_menuFlow.SetState(kMenuStateOnlineJoinGame, 0);
            break;
        case 0:
            g_menuFlow.SetState(kMenuStateOnlineGameCreate, 0);
            break;
        }
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        break;
    case 27:
        g_screenBDF4.OnKeyboardDone();
        break;
    case 25:
        g_screenBDF4.LeaveState();
        break;
    case 26:
        g_screenBDF4.RestoreState();
        break;
    case 36:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 0);
        break;
    case 42:
        self->m_mode = 1;
        reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback)
            ->Activate(reinterpret_cast<const unsigned short *>(g_screenBDF4.m_name), 2);
        break;
    case 44:
        self->m_mode = 2;
        OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, g_screenBDF4.m_name);
        break;
    }
}

// FUNCTION: 0x0006f0c0
// A result of the report screen, and with its twin above of the statistics: back to the lobby (code 1 or 3).
void __stdcall FlowState130_PromptResult(int result, CB3OnlineOpenLobbyState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case 1:
    case 3:
        static_cast<SFlowState130 *>(static_cast<CState *>(state))->m_mode = 0;
        g_screenBDF4.Open();
        break;
    }
}
