// Front-end screen transitions shared by many screens. See also SetCurrentScreen in frontend/screenmgr.h.
#ifndef FRONTEND_FESCREEN_H
#define FRONTEND_FESCREEN_H

#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"

const CgsID kSoundFeStart = 0xB701A7E2A9E00000ui64;

// The confirm jingle, played once (0x8D6C0, 0x72480, 0x73BA0, 0x73C60). The two calls differ
// only in `loop`.
__forceinline void PlayFeStartSound()
{
    if (!g_sfx.m_selectStarted) {
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
    }
}

// Leaves the current screen: remembers the pad that confirmed (CInput::acceptPad) and starts the
// fade-out phase (3).
__forceinline void BeginScreenExit(bool flag)
{
    g_feFade.m_result = 2;
    g_feFade.m_startFlag = flag;
    g_feFade.m_pad = g_game.input.acceptPad;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
    PlayFeStartSound();
}

// 0x83270's confirm/back sound (id 0x53706B33CF000000), once, on the configured channel.
__forceinline void PlayFeBackSound()
{
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

#endif
