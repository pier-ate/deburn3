// The Xbox Live sign-in / account screen C_vt_003ABE34 (config/tu_split.csv tu 274,
// 0xB2FA0-0xB4650 (the first 0x10 bytes are the tail of 0xB2E50), .CRT$XCU segment 259: headers
// H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "net/netsession_min.h"
#include "audio/musicplayerdata.h"
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// 0x31AAD1 (XONLINE library): shuts the online session down; 0x210CC0: the game's session helper.
extern "C" int __stdcall XOnlineFn_31AAD1(int arg);
extern void SessionHelper_210CC0(int seq, int arg);

// FUNCTION: 0x000b2fb0 ?OnlineMessageGroup@@
int OnlineMessageGroup(unsigned kind)
{
    switch (kind) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 8;
    case 8:
        return 9;
    default:
        return 2;
    }
}

// FUNCTION: 0x000b44d0 ?Func_B44D0@COnlineScreen3ABE34@@
// Starts the lobby connection once the session is up, then continues the sign-in (this ESI).
void COnlineScreen3ABE34::Func_B44D0()
{
    if (g_netSession.Func_FC5D0(1) == 1) {
        m_110 = 1;
        g_netSession.m_lobby.Func_1B9480(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                         NetSessionLobbyCallbackB, &g_netSession, g_language);
        Func_B3340();
    }
}

// FUNCTION: 0x000b4520 ?OnlineShowBackPrompt@@
void OnlineShowBackPrompt()
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(7, g_textBank->strings[0x86], 5, false);
}

// FUNCTION: 0x000b4590 ?PollExitPrompt@COnlineScreen3ABE34@@ (NONMATCHING only the 0x63B00 stand-in call set-up differs (our stand-in takes the byte flag on the stack, the game in DL); every other instruction in the harness diff matches; tried: param orders, unsigned char/bool/int flag, OnlFast sink forms, member form)
// Polls the exit prompt: confirming (4) runs the screen's exit action (reboot into the dashboard
// or log off), 5 leaves the screen with the stored result.
void COnlineScreen3ABE34::PollExitPrompt()
{
    int r = g_widgetMgr.m_w0E70.Poll(0, true);
    if (r == 4) {
        switch (m_380) {
        case 0: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = 7;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 1: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = 9;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 2:
            XOnlineFn_31AAD1(0);
            break;
        default:
            SessionHelper_210CC0(*(int *)((char *)&g_netSession + 0x9344), 0);
            break;
        }
    } else if (r == 5) {
        FeStartScreenBack(&g_feFade, m_37c, false);
    }
}
