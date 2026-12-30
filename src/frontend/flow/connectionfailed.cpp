// A state of the menus (g_menuFlow+0x948), not a widget: the online connection has failed. It shows a message that depends on
// the error code; the answer leads back into the online menus or to the dashboard of the Xbox.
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
#include "frontend/online/onlinefe.h"
#include "net/netsession.h"
#include "core/conv.h"
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// Clears the flags of the lobby's request and compares its error code. The game sets the flags anew before each test.
static __forceinline bool LobbyResultIs(int code, int expected)
{
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_requestDone = true;
    return code == expected;
}

// FUNCTION: 0x000b50c0
// On entry shows the message for the error code; on the answer goes to the next state or starts the dashboard.
void CB3ServerDisconnectState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            g_netSession.Release();
            g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
            break;
        case CFrontEndShared::RESULT_DONE: {
            int code = g_netSession.m_lobby.m_lastError;
            if (LobbyResultIs(code, -0x38)) {           // signed out for doing nothing, and wants to sign in again
                g_netSession.Release();
                g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
            } else if (LobbyResultIs(code, -0x35) || LobbyResultIs(code, -2) || LobbyResultIs(code, -0xC)) {
                g_netSession.Release();
                g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
            } else {
                LAUNCH_DATA data;
                memset(&data, 0, sizeof(data));
                *(DWORD *)&data = XLD_LAUNCH_DASHBOARD_NETWORK_CONFIGURATION;
                XLaunchNewImageA(NULL, &data);
            }
            break;
        }
        }
        break;

    case FLOW_MSG_ENTER: {
        *((bool *)this + 0x18) = false;     // the state's only byte of its own; nothing reads it
        // With the cable out the lobby's error code says nothing: the message for "no connection".
        bool cablePlugged = g_netSession.m_lobby.m_cablePlugged;
        g_menuFlow.m_onlineLoginToLobby.m_gamertagCopied = false;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        int prompt, text;
        if (cablePlugged) {
            int code = g_netSession.m_lobby.m_lastError;
            if (LobbyResultIs(code, -2)) {
                prompt = MSGBOX_OK;
                text = TEXT_CANNOT_PLAY_ONLINE_NOW;
            } else if (LobbyResultIs(code, -0x35)) {
                prompt = MSGBOX_OK;
                text = TEXT_ACCOUNT_USED_ELSEWHERE;
            } else if (LobbyResultIs(code, -0x38)) {
                prompt = MSGBOX_YES_NO;
                text = TEXT_SIGNED_OUT_NO_INPUT;
            } else if (LobbyResultIs(code, -0xC)) {
                prompt = MSGBOX_OK;
                text = TEXT_CANNOT_PLAY_ONLINE_NOW;
            } else {
                text = TEXT_CANNOT_CONNECT_TO_LIVE;
                prompt = MSGBOX_CUSTOM;
            }
        } else {
            text = TEXT_CANNOT_CONNECT_TO_LIVE;
            prompt = MSGBOX_CUSTOM;
        }
        g_screenMgr.m_error.Show(TEXT_DISCONNECTED, text, prompt);
        break;
    }
    }
}
