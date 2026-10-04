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
