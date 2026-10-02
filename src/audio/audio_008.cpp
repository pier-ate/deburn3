// Sound cues (provisional; config/tu_split.csv tu 402, 0x141F90-0x142020, .CRT$XCU segment 383;
// header blocks H1 H2 H3 H4).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "audio/sfxplayer.h"

// FUNCTION: 0x00141f90
void CSfxPlayer::Func_141F90(float volume, float pitch)
{
    if (m_cooldown == 0) {
        if (pitch < 2.0f)
            Play(m_channelA, 0xB9A33E7654300000ui64, volume, pitch, true, 0.15f);
        else
            Play(m_channelA, 0xB9A33E7654300000ui64, volume, pitch, true, 0.0f);
        m_cooldown = 5;
    }
}

// FUNCTION: 0x00141ff0
void CSfxPlayer::Func_141FF0()
{
    if (!m_busy) {
        Play(0, 0x5B5CED8476000000ui64, 0.6f, 1.0f, true, 0.0f);
        m_busy = 2;
    }
}
