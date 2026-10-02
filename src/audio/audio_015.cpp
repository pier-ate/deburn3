// Track (world) audio: crash and ambience sounds (provisional; config/tu_split.csv tu 410,
// 0x14A6A0-0x151EC0, .CRT$XCU segment 391; header blocks H1 H2 H3 H5 H4). The object is
// g_trackAudio (0x0040F270, audio/trackaudio.h).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include "audio/sfxplayer.h"

// FUNCTION: 0x0014a6a0
// Virtual slot 4 of the sound manager (vtable 0x3AD174).
void CSoundMgr::DisableEffects()
{
    m_effectsOn = false;
}

// FUNCTION: 0x0014a6b0
// A random factor around 1: 1 +- amount (this=EAX; the generator is the alarm picker's).
float CTrackAudio::Jitter(float amount)
{
    m_randA = (m_randA << 16) + (m_randA >> 16) + m_randB;
    m_randB += m_randA;
    return (float)(unsigned)m_randA * kRandScale * amount * 2.0f + 1.0f - amount;
}

// FUNCTION: 0x00150620
// Stops the voice at +0x864 (this=EDI) and forgets it.
void CTrackAudio::StopVoice864()
{
    CSfxVoice *voice = (CSfxVoice *)m_voice864;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_voice864 = 0;
    }
}
