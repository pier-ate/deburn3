// The loader of the track's fixed part ("<track>static.dat", the world that is not streamed), which also owns the track's two
// bloom settings (src/world/statictrack.cpp).
#ifndef WORLD_STATICTRACK_H
#define WORLD_STATICTRACK_H

#include "core/loadsteps.h"

// CB3StaticTrack::m_state, the steps of PrepareStaticTrack between LOADSTEP_BEGIN and LOADSTEP_READY.
enum EStaticTrackStep
{
    STATICSTEP_QUEUE    = 2,            // get the memory and ask the load queue for the file
    STATICSTEP_WAIT     = 3,            // until the file is in
    STATICSTEP_RELOCATE = 0x16          // turn the file's offsets into pointers
};

// One object, world+0x12ADB0 (0x7397B0). CMeshRenderer (world/staticworld.h) and CTexAnimOwner (world/texanim.h) are the same one, for
// drawing the track and for moving its textures.
struct CB3StaticTrack
{
    bool  m_loaded;             // +0x00 the load queue sets it when the file is in
    bool  m_relocated;          // +0x01 the offsets in m_data are pointers now
    char  pad02[2];
    int   m_data;               // +0x04 the memory with the file in it (a CStaticWorld *), 0 = none
    int   m_state;          // +0x08 ELoadStep, EStaticTrackStep
    unsigned m_loadId;        // +0x0C pending CLoadQueue request id (0 = none)
    float m_bloomThreshold;         // +0x10 registered in the value database
    float m_bloomIntensity;         // +0x14 registered in the value database
};

#include "game/memoryblock.h"

// The three locks of the static data, one per mode, are g_memoryManager.m_menuStaticTrack (0x3FA5F4), m_splitStaticTrack and
// m_raceStaticTrack.

// 0x19B110 (staticTrack on the stack, ret 4): cancels the pending load, clears the record, gives back the memory
// of the mode's static data and drops the two registered values.
void __stdcall ReleaseStaticTrack(CB3StaticTrack *staticTrack);

// 0x19AE10 (staticTrack on the stack, ret 4): loads the fixed part, one step a frame; true when it is settled.
bool __stdcall PrepareStaticTrack(CB3StaticTrack *staticTrack);

#endif
