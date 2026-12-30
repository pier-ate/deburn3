// The vehicle sound-set pool inside g_vehicleAudioMgr (manager+0xC68 = 0x40ED88): the wave-dictionary
// bank and the five sound slots, as a struct of their own. The search for a free slot (0x1357E0 / 0x135F40) must go through
// it: the game computes the slots from the pool's address, not from the array's (0x40EE58). It is only a view;
// CVehicleAudioMgr has the same m_bank / m_slots as members.
#ifndef AUDIO_VEHICLESOUNDPOOL_H
#define AUDIO_VEHICLESOUNDPOOL_H

#include "audio/vehicleaudiomgr.h"

// The bank and the slots.
struct CVehicleSoundPool
{
    char              m_pad0[8];                // manager+0xC68 (unknown; the tail of CVehicleAudioSet's pad)
    CVehicleSoundBank m_bank;                   // +0x08 = manager+0xC70
    CVehicleSoundSlot m_slots[5];               // +0xD0 = manager+0xD38, stride 0xD0
};

static __forceinline CVehicleSoundPool *VehicleSoundPool()
{
    return &IN_OBJECT(g_vehicleAudioMgr, 0xC68, CVehicleSoundPool *);
}

#endif
