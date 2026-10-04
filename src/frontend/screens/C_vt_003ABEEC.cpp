// Front-end screen C_vt_003ABEEC (config/tu_split.csv, 0x85F70-0x86F6F).
// Not yet decompiled: everything but Slot1 (0x86D80).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/racers.h"
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"

// FUNCTION: 0x00086c60
// Slot 0: once the screen is idle (phase 5) the pad's answer is dispatched on the state at +0x40;
// without a local player (-1) the back cue plays and the screen leaves (phase 4).
void C_vt_003ABEEC::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    int player;
    if (*((char *)this + 0x60)) {
        player = 0;
    } else {
        player = g_race.feLocalPlayer;
        if (player < 0) {
            g_fe_557A68 = 6;
            g_feFlag_55927F = true;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
            return;
        }
    }
    switch (*(int *)((char *)this + 0x40)) {
    case 6:
        Func_863F0(&g_onlinePlayers[(&g_onlineActivePlayer)[(char)player]], this);
        break;
    case 1:
        Func_86800(player);
        break;
    case 0:
        Func_86910(player);
        break;
    case 2:
    case 3:
        Func_86A20(player);
        break;
    case 4:
        Func_86B50(player);
        break;
    case 5:
        break;
    }
}

// FUNCTION: 0x00086d80
void C_vt_003ABEEC::Slot1()
{
    if (!m_62)
        g_feFlag_55927E = false;
}

// FUNCTION: 0x00086b50
// Result handler for the exit prompt: result 4 (accept) retires the first racer and returns to phase 3,
// result 5 (back) closes the prompt and plays the "back" cue.
void C_vt_003ABEEC::Func_86B50(int player)
{
    CONV_STACK_THIS();
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        g_raceState.racerPool[0].Retire(1);
        g_fe_557A68 = 6;
        g_feFlag_55927F = true;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x00086800
void C_vt_003ABEEC::Func_86800(int player)
{
    CONV_STACK_THIS();
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        g_fe_557A68 = 9;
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
        break;
    }
}

// FUNCTION: 0x00086910
void C_vt_003ABEEC::Func_86910(int player)
{
    CONV_STACK_THIS();
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        g_fe_557A68 = 0xb;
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
        break;
    }
}

// FUNCTION: 0x00086a20
void C_vt_003ABEEC::Func_86A20(int player)
{
    switch (g_widgetMgr.m_w0E70.Poll((char)player, true)) {
    case 5:
        *(int *)((char *)this + 0x40) = 6;
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        break;
    case 4:
        if (g_session && *(void **)((char *)g_session + 0x1BC) == (void *)&g_race.series && g_race.series.stage > 0
            && *(int *)((char *)this + 0x40) == 2)
            g_fe_557A68 = 8;
        else
            g_fe_557A68 = 7;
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
        break;
    }
}
