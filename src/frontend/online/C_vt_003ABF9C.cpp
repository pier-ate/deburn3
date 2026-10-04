// An online settings screen C_vt_003ABF9C (config/tu_split.csv tu 272, 0xB0460-0xB2520, .CRT$XCU
// segment 257: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "net/netsession_min.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"

// FUNCTION: 0x000b2350 ?ShowResultPrompt@COnlineScreen3ABF9C@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF9C::ShowResultPrompt(int second)
{
    m_phase = 5;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text;
    if (second == 0)
        text = g_textBank->strings[0x4D9];
    else
        text = g_textBank->strings[0x4DA];
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x000b1080 ?Func_B1080@COnlineScreen3ABF9C@@QAEXXZ (NONMATCHING body/blocks match; the game keeps `pop esi` at every exit (one `pop esi; jmp 0xb08a0` after the accept test, `pop esi; ret` after each move, shared one after the Play call), ours hoists a single pop right after the first test, as in PollBack 0xB15A0; tried: local CInput pointer, return Func_B08A0(), inline selected/count casts, goto-free if/else)
// Phase 0: accept advances, back / the 0x10 button leaves with a sound, up/down move the selection
// (+0xF06 of the +0xF08 entries).
void COnlineScreen3ABF9C::Func_B1080()
{
    unsigned short *selected = (unsigned short *)((char *)this + 0xf06);
    unsigned short *count = (unsigned short *)((char *)this + 0xf08);
    if (g_race.input.MenuAccept(0)) {
        Func_B08A0();
        return;
    }
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
    } else {
        if (g_race.input.MenuUp(0) && *selected != 0) {
            (*selected)--;
            return;
        }
        if (g_race.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
            (*selected)++;
            return;
        }
        if (!g_race.input.MenuPressed10(0))
            return;
        g_fe_557A68 = 0x24;
    }
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 4;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x000b0a30 ?Slot0@COnlineScreen3ABF9C@@
void COnlineScreen3ABF9C::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch (m_phase) {
    case 0:
        Func_B1080();
        return;
    case 1:
        Func_B0D20();
        return;
    case 2:
        Func_B0AC0();
        return;
    case 3:
        Func_B0E50();
        return;
    case 4:
        Func_B1190();
        return;
    case 5:
        PollBack();
        return;
    }
}

// FUNCTION: 0x000b15a0 ?PollBack@COnlineScreen3ABF9C@@ (NONMATCHING the game keeps `pop edi` at every exit (no shrink-wrap hoist above the first jne); we hoist it after the Poll test; tried: early return, nested if, if/else order, local result, phase-first, ternary channel)
void COnlineScreen3ABF9C::PollBack()
{
    if (!g_widgetMgr.m_w0E70.Poll(0, true)) {
        if (m_phase == 0) {
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
        } else {
            Func_B06F0();
        }
    }
}
