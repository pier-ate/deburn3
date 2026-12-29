// Sounds of the counting and the total of the points (CSfxPlayer; sound names "COUNT" and "P_TOTAL").
#include "audio/sfxplayer.h"

// FUNCTION: 0x00142160
// Not about points: stops m_noiseVoice, the static noise that 0x142020 (sfxplayer.cpp) starts when the car selection changes the
// car. The car selection calls this when its picture of noise is gone (frontend/widgets/carstats.cpp).
void CSfxPlayer::StopStaticNoise()
{
    CSfxVoice *voice = m_noiseVoice;
    if (voice) {
        RwSoundPlay(voice->sound, 0);
        RwSoundSetWave(voice->sound, 0);
        voice->active = false;
        voice->startDelay = 0.0f;
        voice->flags &= 1;
        m_noiseVoice = 0;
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
