// Online screen C_vt_003ABE64 (g_screenMgr+0xBCD0; config/tu_split.csv 0xB4930-0xB4A20; the
// function really runs to 0xB4A82). Waits for a lobby request and shows its error.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"

// FUNCTION: 0x000b4930 ?Slot0@C_vt_003ABE64@@UAEXXZ (NONMATCHING block order: the original shares one error tail between case 0 and 1 and tests case 0 with a dec chain, and keeps g_sfx.m_started loaded after the g_fe_557A6C store; tried: bool done, int pending (r-2), goto advance + nested switch, early return, switch in case 0 (adds ebx zero); esc22: switches in both cases give the game's dec chains and block order but an EBX zero register, one shared failure block (goto) removes EBX but loses the game's second `State()=2; push` prefix (38 lines))
void C_vt_003ABE64::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (State()) {
    case 0: {
        int r = lobby->GetRequestStatus();
        if (r == LOBBYREQ_FAILED) {
            State() = 2;
            lobby->m_aborted = true;
            lobby->m_busy = false;
            lobby->m_failed = false;
            ShowLobbyError(lobby->m_resultCount);
        } else if (r == LOBBYREQ_DONE) {
            State() = 1;
            Func_B4B10();
        }
        return;
    }
    case 1:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_FAILED:
            State() = 2;
            lobby->m_aborted = true;
            lobby->m_busy = false;
            lobby->m_failed = false;
            ShowLobbyError(lobby->m_resultCount);
            return;
        case LOBBYREQ_DONE:
            goto advance;
        }
        return;
    case 2:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        goto advance;
    default:
        return;
    }
advance:
    {
        g_fe_557A6C = g_onlinePlayers[4].m_pad00[0];
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
    }
}
