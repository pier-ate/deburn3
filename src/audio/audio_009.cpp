// Random start sound (provisional; config/tu_split.csv tu 403, 0x142020-0x142160, .CRT$XCU
// segment 384; header blocks H1 H2 H3 H4 H5).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/ambientaudio.h"

// FUNCTION: 0x00142020  (NONMATCHING: see the notes; the parameter block defaults differ from CSoundParams())
// Starts the sound at a random offset into its first 80000 samples.
void CSfxVoiceOwner::PlayStart()
{
    if (voice)
        return;
    CSoundParams params;
    params.m_x = params.m_y = params.m_z = 1.175494351e-38f;
    params.m_maxDistance = 50.0f;
    params.m_volume = -1.0f;
    params.m_priority = 0;
    params.m_sound = FindBankSound(&kStartSound, bank, 0);
    if (params.m_sound) {
        params.m_volume = 0.5f;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_voice = RandomInt(g_audioRandom) % 80000;
        params.m_priority = 1;
        voice = g_soundMgr.m_player.Play(&params);
        if (voice)
            voice->flags37 |= 0x10;
    }
}
