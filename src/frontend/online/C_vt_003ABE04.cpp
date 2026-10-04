// The "report player" screen C_vt_003ABE04 (g_screenMgr+0x6BE0) (config/tu_split.csv tu 252,
// 0x977D0-0x98050, .CRT$XCU segment 240: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "cg1/wstring.h"
#include "cg1/lobbyclient.h"
#include "net/netsession_min.h"

// FUNCTION: 0x00097af0 ?Slot0@COnlineScreen3ABE04@@ (NONMATCHING: the game builds an EBP frame (and esp,-8) and passes this to the state handlers differently (push ecx / ESI); ours tail-calls; tried: switch/if shapes)
void COnlineScreen3ABE04::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    switch (m_state) {
    case 0:
        PollList();
        break;
    case 1:
        PollPrompt();
        break;
    case 2:
        PollDone();
        break;
    }
}

// FUNCTION: 0x00097e30 ?PollDone@COnlineScreen3ABE04@@ (NONMATCHING: 9 lines, register allocation only: the game keeps this in ECX, m_mode in EDX and the constant 1 in EAX; tried: statement orders, locals for m_mode / m_started; p64: no mode local (loses the early pop esi))
void COnlineScreen3ABE04::PollDone()
{
    if (g_race.input.MenuAccept(0)) {
        int mode = m_mode;
        bool started = g_sfx.m_started;     // the game loads these two before the stores
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        if (mode == 1) {
            g_fe_557A68 = 0x25;
        } else {
            g_fe_557A6C = g_race.input.m_b38;
            g_fe_557A68 = 1;
        }
        if (!started) {                     // PlayFeStartSound with the load hoisted
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
        }
    }
}

// FUNCTION: 0x00097ee0 ?PollPrompt@COnlineScreen3ABE04@@ (NONMATCHING: the game keeps this in ESI, the text in EBX and has the alignment-padding slot (needs the aligned-callee recipe, which in this TU's case file regresses 0x97FF0 by tail-calling WStrFormat); ours puts this in EBX; tried: local references, branch orders)
// The "send report?" prompt: 4 sends the report (by hand for mode 1), 5 goes back to the list.
void COnlineScreen3ABE04::PollPrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (m_mode == 1) {
            g_lobbyRecord[0] = 0;
            TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", m_persona);
            TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", "language");
            LobbyApiSend(g_netSession.m_lobby.m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
        } else {
            g_netSession.m_lobby.ReportPlayer(m_list.pos, m_persona);
        }
        FeSetPrompt(2, g_textBank->strings[0x3B7], 0xf, false);
        m_state = 2;
    } else if (result == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 0;
    }
}

// FUNCTION: 0x00097ff0 ?OnlineFormatPair@@
void OnlineFormatPair(const unsigned short *const *a, unsigned short *dst, const unsigned short *fmt,
                      const unsigned short *const *b)
{
    COnlineTextArg argA(*a);
    COnlineTextArg argB(*b);
    WStrFormat(dst, fmt, argA.Get(), argB.Get(), 0, 0);
}
