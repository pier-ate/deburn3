// Front-end screen transitions shared by many screens (inlined everywhere; names are
// placeholders). See also SetCurrentScreen in frontend/screenmgr.h.
#ifndef FRONTEND_FESCREEN_H
#define FRONTEND_FESCREEN_H

#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"

const CgsID kSoundFeStart = 0xB701A7E2A9E00000ui64;

// The confirm jingle, played once (0x8D6C0, 0x72480, 0x73BA0, 0x73C60). The two calls differ
// only in `loop`; the compiler merges them into one call with a branch around the push.
__forceinline void PlayFeStartSound()
{
    if (!g_fe411560.m_started) {
        g_fe411560.m_started = true;
        if (g_fe411560.m_enabled)
            g_fe411560.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0);
        else
            g_fe411560.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0);
    }
}

// Leaves the current screen: remembers the pad that confirmed (CInput::m_b38) and starts the
// fade-out phase (3).
__forceinline void BeginScreenExit(bool flag)
{
    g_fe_557A68 = 2;
    g_feFlag_55927F = flag;
    g_fe_557A6C = g_race.input.m_b38;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 3;
    PlayFeStartSound();
}

// 0x83270's confirm/back sound (id 0x53706B33CF000000), once, on the configured channel.
__forceinline void PlayFeBackSound()
{
    if (!g_fe411560.m_backStarted) {
        g_fe411560.m_backStarted = true;
        if (g_fe411560.m_enabled)
            g_fe411560.Play(g_fe411560.m_channelOn, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0);
        else
            g_fe411560.Play(g_fe411560.m_channelOff, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0);
    }
}

#endif
