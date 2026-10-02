// Menu loop sound (provisional; config/tu_split.csv tu 399, 0x1419F0-0x141B00, .CRT$XCU segment
// 380; header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/ambientaudio.h"

// FUNCTION: 0x001419f0  (NONMATCHING: the parameter block defaults differ from CSoundParams())
void PlayMenuLoop()
{
    CSoundParams params;
    params.m_x = params.m_y = params.m_z = 1.175494351e-38f;
    params.m_maxDistance = 50.0f;
    params.m_volume = -1.0f;
    params.m_priority = 0;
    CgsID id = 0x6C51001C37800000ui64;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = 1.0f;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_34 = 0.0f;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
        if (voice)
            voice->flags31 |= 0x10;
    }
}
