// Online screen C_vt_003ABE64 (g_screenMgr+0xBCD0; config/tu_split.csv 0xB4930-0xB4A20; the
// function really runs to 0xB4A82). Waits for a lobby request and shows its error.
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 276 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants276(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"

// a lobby request failed: show the error and wait for its box (state 2)
static __forceinline void FailLobbyRequest(int &state, CLobbyClient *lobby)
{
    state = 2;
    int code = lobby->m_resultCount;
    lobby->m_failed = false;
    lobby->m_busy = false;
    lobby->m_aborted = true;
    ShowLobbyError(code);
}

// FUNCTION: 0x000b4930 ?Slot0@C_vt_003ABE64@@UAEXXZ (j1o / k1s 42 -> MATCH: the failure block and the leaving tail written in every arm with its own return, no shared `failed` flag; VC merges the copies. Earlier notes: i4s 42 unchanged, 18 forms with two failure copies 92-103. w56c 121 -> 42: both cases are nested switches (the game's dec chains and block order) and the failure block is written ONCE after the outer switch behind a `failed` flag (no new goto): with two failure copies the 4 extra zero stores tip VC into an EBX zero register (92; dropping the m_failed store alone removes it, 39), one copy has the game's zero-register-free code. Left: the game keeps TWO heads (`State()=2; mov ecx/eax,[m_resultCount]; push`, cross-jumped into one `stores; call` tail: ShowLobbyError has one call site 0xB4A7B) which a single IR copy does not give (4 insns); the vptr load is `mov edx,[0x57BCFC]` in the game (eax here, both calls); `mov al,[g_sfx.m_started]` sits after the g_fe_557A6C store in the game (movsx into eax), before the movss here (local `first` after each of the five stores, stmtsweep of the five stores: no change). Earlier: block order: the original shares one error tail between case 0 and 1 and tests case 0 with a dec chain, and keeps g_sfx.m_started loaded after the g_fe_557A6C store; tried: bool done, int pending (r-2), goto advance + nested switch, early return, switch in case 0 (adds ebx zero); esc22: switches in both cases give the game's dec chains and block order but an EBX zero register, one shared failure block (goto) removes EBX but loses the game's second `State()=2; push` prefix (38 lines))
void C_vt_003ABE64::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    // Every arm has its own copy of its tail and its own return; VC merges the copies.
    switch (State()) {
    case 0:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_FAILED:
            FailLobbyRequest(State(), lobby);
            return;
        case LOBBYREQ_DONE:
            State() = 1;
            Func_B4B10();
            return;
        }
        return;
    case 1:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_FAILED:
            FailLobbyRequest(State(), lobby);
            return;
        case LOBBYREQ_DONE:
            goto advance;
        }
        return;
    case 2:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        // the same leaving tail as at `advance`
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    default:
        return;
    }
advance:
    {
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
    }
}
