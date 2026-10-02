// The Xbox Live server screen C_vt_003ABE44 (config/tu_split.csv tu 248, 0x95F10-0x967D0, .CRT$XCU
// segment 237: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_xblserver.h"
#include "net/netsession_min.h"
#include "net/netmsg.h"

// FUNCTION: 0x000964f0 ?Slot0@COnlineScreen3ABE44@@
void COnlineScreen3ABE44::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch (m_state) {
    case 0:
        PollAuth();
        break;
    case 1:
        PollConnected();
        break;
    }
}

// 0x00096520 PollAuth is kept out of the build (#if 0): our NONMATCHING version gives `this` in EDI
// where the game uses EBX (EBP frame, and esp,-8), which breaks Slot0 (0x964F0), which only matches
// against a callee with this in EBX (the harness driver has a stand-in). Best attempt follows.
#if 0
// 0x00096520 ?PollAuth@COnlineScreen3ABE44@@ (NONMATCHING: the game has an EBP frame with `and esp,-8` and this in EBX, a bool spilled to [esp+0xf] (EBX is this, so no byte register); ours has no frame, this in EDI and the bool in BL; tried: u/int clock, started-first order; stand-ins for 0x1B7A40/0xFC5D0/0x1B9480 guessed)
// Authentication: phase 0 waits for the Xbox Live link and starts the lobby connection, 1 starts
// the session and waits for it, 2 waits for the lobby connection.
void COnlineScreen3ABE44::PollAuth()
{
    if (m_phase == 0) {
        int clock = g_netClock;
        if ((short)clock == -1)
            clock = 0;
        NetConnIdle();
        g_fe_57BC38 = clock & 0xFFFF;
        if (g_fe_57BC3C == 1)
            return;
        if (g_fe_57BC3C == 2) {
            g_fe_5A3749 = false;
            g_netSession.m_lobby.Func_1B9480(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                             NetSessionLobbyCallbackB, &g_netSession, g_language);
            m_phase = 2;
            return;
        }
        if (g_fe_57BC3C == 3) {
            g_fe_5A3749 = false;
            g_fe_557A68 = 0x14;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
        }
    } else if (m_phase == 2) {
        if (g_netSession.Func_FC5D0(0)) {
            m_phase = 1;
            g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x68], 0, 0, 80.0f);
        }
    } else if (m_phase == 1) {
        bool started = g_netSession.Func_1B7A40(0x102B50, 0, g_timeNow, &g_xnetLink);
        int clock = g_netClock;
        if ((short)clock == -1)
            clock = 0;
        NetConnIdle();
        g_fe_57BC38 = clock & 0xFFFF;
        if (started) {
            m_phase = 3;
            g_fe_5A3749 = false;
            m_state = 1;
            StartConnect();
        }
    }
}
#endif

// FUNCTION: 0x000966f0 ?PollConnected@COnlineScreen3ABE44@@
void COnlineScreen3ABE44::PollConnected()
{
    // Called through a pointer: the game's call is virtual (g_netSession.m_lobby.f() would be direct).
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case LOBBYREQ_PENDING:
        return;
    case LOBBYREQ_FAILED:
        g_fe_557A68 = 0x15;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    case LOBBYREQ_DONE:
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    }
}
