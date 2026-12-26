// Menu-flow state C_vt_003AC1B0 (g_menuFlow+0x948) (config/tu_split.csv tu 280, 0xB50C0-0xB52A0,
// .CRT$XCU segment 265: headers H1 H2 H3 H5 H4 H6). Only OnMessage is decompiled so far. The state
// reacts to the lobby failing: it picks a flow state or an error prompt from the lobby's result
// code, or hands over to the dashboard.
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
#include "net/netsession_min.h"
#include "core/conv.h"
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// Clears the lobby's request flags (as the failure paths do) and tests its result code. The game
// repeats the flag stores in front of every test.
static __forceinline bool LobbyResultIs(int code, int expected)
{
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    return code == expected;
}

// FUNCTION: 0x000b50c0
void C_vt_003AC1B0::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            g_netSession.Func_FC9F0();
            g_menuFlow.SetState(kState_260, 0);
            break;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            if (LobbyResultIs(code, -0x38)) {
                g_netSession.Func_FC9F0();
                g_menuFlow.SetState(kState_630, 0);
            } else if (LobbyResultIs(code, -0x35) || LobbyResultIs(code, -2) || LobbyResultIs(code, -0xC)) {
                g_netSession.Func_FC9F0();
                g_menuFlow.SetState(kState_260, 0);
            } else {
                LAUNCH_DATA data;
                memset(&data, 0, sizeof(data));
                *(DWORD *)&data = 6;
                XLaunchNewImageA(NULL, &data);
            }
            break;
        }
        }
        break;

    case FLOW_MSG_ENTER: {
        *((bool *)this + 0x18) = false;
        bool hasCode = reinterpret_cast<char *>(&g_netSession)[0x984B] != 0;
        g_menuFlow.m_state630.m_80 = false;
        g_menuFlow.m_state630.m_82 = false;
        int prompt, text;
        if (hasCode) {
            int code = g_netSession.m_lobby.m_resultCount;
            if (LobbyResultIs(code, -2)) {
                prompt = 2;
                text = 0x10;
            } else if (LobbyResultIs(code, -0x35)) {
                prompt = 2;
                text = 0xA;
            } else if (LobbyResultIs(code, -0x38)) {
                prompt = 7;
                text = 0xB7;
            } else if (LobbyResultIs(code, -0xC)) {
                prompt = 2;
                text = 0x10;
            } else {
                text = 0x8A;
                prompt = 9;
            }
        } else {
            text = 0x8A;
            prompt = 9;
        }
        g_screenMgr.m_s0F0C.Show(0xB20, text, prompt);
        break;
    }
    }
}
