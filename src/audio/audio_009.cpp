// Random start sound (provisional; config/tu_split.csv tu 403, 0x142020-0x142160, .CRT$XCU
// segment 384; header blocks H1 H2 H3 H4 H5).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/ambientaudio.h"

// FUNCTION: 0x00142020
// Starts the sound at a random offset into its first 80000 samples.
void CSfxVoiceOwner::PlayStart()
{
    if (voice)
        return;
    CSoundParams params;
    params.m_sound = FindBankSound(bank, &kStartSound, 0);
    if (params.m_sound) {
        params.m_volume = 0.25f;        // esc62: the game reads 0.25 (0x3B1730); 0.5f matched the masking harness
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_voice = g_audioRandom.Int() % 80000;
        params.m_priority = 1;
        voice = g_soundMgr.m_player.Play(&params);
        if (voice)
            voice->flags37 |= 0x10;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CgsID kStartSound = 0xB9268EAB22FDC000ui64; // 0x0039C330
// ==== end of data ====
