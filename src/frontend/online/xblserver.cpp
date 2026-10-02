// The Xbox Live server screen C_vt_003ABE44 (config/tu_split.csv tu 248, 0x95F10-0x967D0, .CRT$XCU
// segment 237: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_xblserver.h"
#include "net/netsession_min.h"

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
