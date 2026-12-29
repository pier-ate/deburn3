// Leaving a screen, as inline functions that some screens share; the others have the same lines written out or call
// FeStartScreenForward and FeStartScreenBack (frontend/fefade.cpp). Opening one: SetCurrentScreen in frontend/screenmgr.h.
#ifndef FRONTEND_FESCREEN_H
#define FRONTEND_FESCREEN_H

#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "audio/soundids.h"             // SOUND_SELECT

// The sound of accepting, at most once a frame (CSfxPlayer::Update clears m_selectStarted). During an event it plays on a free
// voice instead of one of the sound player's 16 channels (the fifth argument of Play).
__forceinline void PlayFeStartSound()
{
    if (!g_sfx.m_selectStarted) {
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
    }
}

// Leaves the current screen forwards: remembers the pad that confirmed (CInput::acceptPad) and starts the fade-out, after
// which the menu flow gets the result. `flag`: the bars at the top and bottom slide out afterwards (CFrontEndShared::PHASE_END).
__forceinline void BeginScreenExit(bool flag)
{
    g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
    g_frontEndShared.m_startFlag = flag;
    g_frontEndShared.m_pad = g_game.input.acceptPad;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    PlayFeStartSound();
}

// The sound of going back, at most once a frame. It lies in another bank during an event than in the menus.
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
