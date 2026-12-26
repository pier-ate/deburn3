// Sound manager shutdown (provisional; config/tu_split.csv tu 392, 0x1354E0-0x1356A0, .CRT$XCU
// segment 373; header blocks H1 H2 H3 H4 H5). The module starts with the out-of-line
// CSoundMgr::Service (0x1354A0, audio_001.cpp); 0x1354E0 itself is five bytes of padding, not a
// function.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/soundmgr.h"
#include "gamemodes/statustable_aae48.h"

// FUNCTION: 0x00135500
// Fades the effects out over 30 frames, stops everything, unloads the generic bank and flushes
// for another 30 frames. True once the engine reports idle.
bool CSoundMgr::Shutdown()
{
    g_sfxVolumeScale = 0.0f;
    float gain = m_sfxVolume * (1.0f / 255.0f);
    g_audio4A1EF0 = 0.0f;
    gain *= g_sfxVolumeScale;
    SetSfxGains(gain);
    int i;
    for (i = 30; i != 0; i--)
        Service();
    StopAll();
    if (m_bank) {
        m_banks.Unload(m_bank);
        m_bank = 0;
    }
    for (i = 30; i != 0; i--)
        Service();
    if (!IsIdle())
        return false;
    g_statusTable.m_rec044.busy = 2;
    m_6b54 = 0;
    m_2e00 = 0x18;
    return true;
}
