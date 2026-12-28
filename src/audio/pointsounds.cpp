// Sounds of the counting and the total of the points (CSfxPlayer; sound names "COUNT" and "P_TOTAL").
#include "audio/sfxplayer.h"

// FUNCTION: 0x00142160
void CSfxPlayer::StopVoice()
{
    CSfxVoice *voice = m_voice;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_voice = 0;
    }
}

// FUNCTION: 0x001421a0
void CSfxPlayer::PlayPointsCount()
{
    if (!m_busy) {
        Play(0, SOUND_COUNT, 0.33f, 1.0f, true, 0.0f);
        m_busy = 2;
    }
}

// FUNCTION: 0x001421d0
void CSfxPlayer::PlayPointsTotal()
{
    Play(m_frontEndBank, SOUND_P_TOTAL, 0.6f, 1.0f, true, 0.0f);
}
