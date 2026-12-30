// Menu-flow state of the connection to Xbox Live and the lobby (CB3OnlineOpenConnectionState, g_menuFlow+0x610), the first step
// from the main menu into an online game. On the Xbox it is only a door: entering goes straight on to the sign-in, whose screens
// (signin.cpp) make the connection. No screen is opened here, so no result comes back and none of the handlers below runs.
// Nor does anything set CXNetLink::m_errorKind, the number of the error they show, to anything but 0.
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
#include "frontend/online/connecting.h"
#include "cg1/xnetlink.h"
#include "net/netsession.h"
#include "game/b3game.h"
#include "core/conv.h"

// 0xFE760: the text id for an event of the lobby link.
int LobbyLoginErrorTextId(int kind);
void ShowConnectLinkError(CB3OnlineOpenConnectionState *state);

// FUNCTION: 0x0006ec60
// Result handler of sub-state 0.
void __stdcall ConnectFirstResult(int result, CB3OnlineOpenConnectionState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case CFrontEndShared::RESULT_LINK_FAILED:
        ShowConnectLinkError(state);
        break;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case CFrontEndShared::RESULT_DONE:
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
        break;
    }
}
void ShowConnectLinkError(CB3OnlineOpenConnectionState *state);

// FUNCTION: 0x0006ecc0
// Result handler of sub-state 1.
void ConnectSecondResult(int result, CB3OnlineOpenConnectionState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
        break;
    case CFrontEndShared::RESULT_BACK:
        g_xnetLink.CXNetLink::Release();     // must be qualified, here and below: a direct call, not one through the vtable
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case CFrontEndShared::RESULT_LINK_FAILED:
        ShowConnectLinkError(state);
        break;
    // No code gives the next two results: the first would end the program, the second close the link and go back to screen 0.
    case 0x1C:
        g_game.quit = true;
        g_netSession.m_quitting = true;
        break;
    case 0x29:
        g_xnetLink.CXNetLink::Release();
        state->m_mode = 0;
        break;
    }
}

// FUNCTION: 0x0006ed80
// Result handler of sub-state 2, the event prompt.
void ConnectLinkErrorResult(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        g_xnetLink.CXNetLink::Release();
        break;
    case CFrontEndShared::RESULT_DONE:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        MATCH_VOLATILE int *kind = &g_xnetLink.m_errorKind;   // ONLY-MATCHING: volatile
        if (*kind == 4 || *kind == 3 || *kind == 5) {
            g_game.quit = true;
            g_netSession.m_quitting = true;
        }
        g_xnetLink.CXNetLink::Release();
        break;
    }
}

// FUNCTION: 0x0006ee00 ?OnMessage@CB3OnlineOpenConnectionState@@
// Entering goes straight on to the sign-in (g_menuFlow+0x630). A screen's result (in `a`) would go to the handler of m_mode.
void CB3OnlineOpenConnectionState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (m_mode) {               // no code sets 1 and 3
        case 0:
            ConnectFirstResult(a, this);
            break;
        case 1:
            ConnectSecondResult(a, this);
            break;
        case MODE_LINK_ERROR:
            ConnectLinkErrorResult(a);
            break;
        case 3:
            return;     // this case must stay, with `return`
        }
        break;
    case STATEMSG_ENTER:
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
        break;
    }
}

// FUNCTION: 0x0006ee90
// Shows what is wrong with the link (errors 3 to 5 as a question with YES and NO, else with OK).
void ShowConnectLinkError(CB3OnlineOpenConnectionState *state)
{
    state->m_mode = CB3OnlineOpenConnectionState::MODE_LINK_ERROR;
    int kind = g_xnetLink.m_errorKind;
    if (kind != 4 && kind != 3 && kind != 5) {
        g_screenMgr.m_error.Show(TEXT_CONNECTING_TO_EA, LobbyLoginErrorTextId(kind), MSGBOX_OK);
        return;
    }
    g_screenMgr.m_error.Show(TEXT_CONNECTING_TO_EA, LobbyLoginErrorTextId(kind), MSGBOX_YES_NO);
}
