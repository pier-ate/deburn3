// Sound cues (provisional; config/tu_split.csv tu 404, 0x142160-0x142200, .CRT$XCU segment 385;
// header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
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
void CSfxPlayer::Func_1421A0()
{
    if (!m_busy) {
        Play(0, 0x5B5CED8476000000ui64, 0.33f, 1.0f, true, 0.0f);
        m_busy = 2;
    }
}

// FUNCTION: 0x001421d0
void CSfxPlayer::Func_1421D0()
{
    Play(m_channelB, 0xA8C6907927500000ui64, 0.6f, 1.0f, true, 0.0f);
}
