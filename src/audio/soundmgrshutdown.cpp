// The sound manager's shutdown. (0x1354E0 is five bytes of padding, not a function.)
#include "audio/soundmgr.h"
#include "gamemodes/memorymanagerxbox.h"

// FUNCTION: 0x00135500
// Sets the volume of the effects and engines to 0 at once and runs the sound engine 30 times with it, stops everything, unloads the
// generic bank and runs the engine 30 times more. ReleaseSlots does not ask: it frees the engine's banks and voices, and always says true.
bool CSoundMgr::Shutdown()
{
    g_sfxVolumeScale = 0.0f;
    float gain = m_sfxVolume * (1.0f / 255.0f);
    g_engineVolumeScale = 0.0f;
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
    if (!ReleaseSlots())
        return false;
    g_memoryManager.m_soundBanks.busy = 2;
    m_bankMemory = 0;
    m_openState = 0x18;
    return true;
}
