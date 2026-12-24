// Front-end speaker test (provisional; config/tu_split.csv tu 400, 0x141B00-0x141D20, .CRT$XCU
// segment 381; header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "audio/sfxplayer.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"

static const CgsID kSfxTestL = 0xB7326F5B16F58000ui64;     // "SFXTESTL" (0x0039C320)
static const CgsID kSfxTestR = 0xB7326F5B17DFE000ui64;     // "SFXTESTR" (0x0039C328)

// FUNCTION: 0x00141b00
// Starts the left and right test tones (panned hard left and right) for the sound options.
void CSfxPlayer::StartSpeakerTest()
{
    m_testLevel = 1.0f;
    if (!m_testVoiceA) {
        CSoundParams params;
        params.m_sound = FindBankSound((void *)m_channelB, &kSfxTestL, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            params.m_pan = -1.0f;
            m_testVoiceA = g_soundMgr.m_player.Play(&params);
        }
    }
    if (!m_testVoiceB) {
        CSoundParams params;
        params.m_sound = FindBankSound((void *)m_channelB, &kSfxTestR, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            params.m_pan = 1.0f;
            m_testVoiceB = g_soundMgr.m_player.Play(&params);
        }
    }
    m_testTimer = 3600;
}
