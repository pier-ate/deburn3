// Sounds with a place in the world: a second view of audio/soundparams.h's CVoice and CSoundParams, with the cars they
// follow.
#ifndef AUDIO_SOUND3D_H
#define AUDIO_SOUND3D_H

#include "core/inobject.h"
#include <float.h>

#include "core/vec4.h"
#include "core/matrix.h"
#include "game/racers.h"

#include "audio/soundparams.h"         // CVec3f
#include "vehicle/carentity.h"         // CRacerSlotRec

// Parameters handed to CSound3D::SetParams (0x48 bytes, built on the stack).
struct CSound3DParams
{
    CVec3f pos;                         // +0x00 FLT_MIN = unset
    CVec3f vel;                         // +0x0C
    int   sound;                        // +0x18 CSoundParams::m_sound (0 = none)
    float volume;                       // +0x1C -1 = unchanged
    float pitch;                        // +0x20 not read by CVoice::SetParams
    float frequency;                    // +0x24 in Hz, CSoundParams::m_frequency (-1 = unchanged)
    float pan;                          // +0x28 m_pan, FLT_MIN = unset
    float channelPan;                   // +0x2C m_channelPan
    float gain;                         // +0x30 m_gain
    float startDelay;                   // +0x34 m_startDelay
    float maxDistance;                  // +0x38
    float minDistance;                  // +0x3C
    int   startSample;                  // +0x40 the sample to go on from, m_startSample (-1 = none)
    bool  group, looped, ignoreVolumeOption; // +0x44 m_group (a number there, only 0 here), +0x45 m_looped, +0x46

    // Same block and constructor as CSoundParams (audio/soundparams.h); the statement order is the
    // game's store order (0x159060, 0x159330).
    CSound3DParams()
    {
        pos.z = pos.y = pos.x = FLT_MIN;
        vel.x = 0.0f;
        vel.y = 0.0f;
        vel.z = 0.0f;
        sound = 0;
        volume = -1.0f;
        pitch = -1.0f;
        frequency = -1.0f;
        pan = FLT_MIN;
        startDelay = 0.0f;
        maxDistance = 50.0f;
        minDistance = 15.0f;
        startSample = -1;
        group = false;
        looped = false;
        ignoreVolumeOption = false;
    }
};

// A view of the playing voice: CVoice (audio/soundparams.h, src/cg1/audio/audioengine.cpp) is the
// same object, and these forward to its methods.
struct CSound3D
{
    bool IsPlaying() { return ((CVoice *)this)->IsPlaying(); }     // 0x001CCDD0 (this=EAX)
    // 0x001CC3E0 (this=EAX, params=EDI): CVoice::SetParams, whose CSoundParams is this record.
    void SetParams(const CSound3DParams *params) { ((CVoice *)this)->SetParams((const CSoundParams *)params); }
};

// The racers' cars (CRacerSlotRec is in vehicle/carentity.h).
#ifndef OWN_g_slotCars
#define g_slotCars IN_OBJECT(g_world, 0x3c980, CRacerSlotRec (*)[])  // 0x0064B380 (= gamemode.h's g_racerSlots)
#else
extern CRacerSlotRec g_slotCars[];  // 0x0064B380
#endif

// A view of a racer for one function, which moves a voice of its engine to the place of its car (0x149730 and 0x14A0D0 call it
// for each voice). Not a voice, in spite of the name.
struct CEngineVoice
{
    // 0x00159330 (gain=EAX, voice=EBX, this=ESI = the racer; scale on the stack; ret 4)
    void Update3D(const float *gain, CSound3D *voice, float scale);
};

#endif
