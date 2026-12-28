// The loader of the track's fixed part ("<track>static.dat", the world that is not streamed), which also owns the track's two
// bloom settings (src/world/trackbloom.cpp).
#ifndef WORLD_TRACKBLOOM_H
#define WORLD_TRACKBLOOM_H

// One object, world+0x12ADB0 (0x7397B0). CMeshRenderer (world/staticworld.h) and CTexAnimOwner (world/texanim.h) are the same one, for
// drawing the track and for moving its textures.
struct CTrackBloom
{
    bool  m_loaded;             // +0x00 cleared on reset
    char  pad01[3];
    int   m_data;             // +0x04 cleared on reset
    int   m_state;          // +0x08 0x18 after a reset
    unsigned m_loadId;        // +0x0C pending CLoadQueue request id (0 = none)
    float m_value0;         // +0x10 registered in the value database
    float m_value1;         // +0x14 registered in the value database
};

#include "game/locks.h"

// The three locks of the static data, one per mode, are g_memoryManager.m_menuBloom (0x3FA5F4), m_crashBloom and m_raceBloom.

// 0x19B110 (bloom on the stack, ret 4): cancels the pending load, clears the record, marks the
// lighting of the local owner as changed and drops the two registered values.
void __stdcall ResetTrackBloom(CTrackBloom *bloom);

// 0x19AE10 (bloom on the stack, ret 4): the bloom's per-frame state machine.
bool __stdcall UpdateTrackBloom(CTrackBloom *bloom);

#endif
