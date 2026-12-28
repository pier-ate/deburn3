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
    int   flags;                        // +0x18
    float volume;                       // +0x1C -1 = unchanged
    float pitch;                        // +0x20
    float range;                        // +0x24
    float f28;                          // +0x28 FLT_MIN = unset
    float f2C;
    float f30;
    float f34;                          // +0x34
    float maxDistance;                  // +0x38
    float minDistance;                  // +0x3C
    int   priority;                     // +0x40 -1 = default
    bool  b44, b45, ignoreVolumeOption;                // +0x44

    // Same block and constructor as CSoundParams (audio/soundparams.h); the statement order is the
    // game's store order (0x159060, 0x159330).
    CSound3DParams()
    {
        pos.z = pos.y = pos.x = FLT_MIN;
        vel.x = 0.0f;
        vel.y = 0.0f;
        vel.z = 0.0f;
        flags = 0;
        volume = -1.0f;
        pitch = -1.0f;
        range = -1.0f;
        f28 = FLT_MIN;
        f34 = 0.0f;
        maxDistance = 50.0f;
        minDistance = 15.0f;
        priority = -1;
        b44 = false;
        b45 = false;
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

// The vehicle-audio owner of a racer's engine voices (0x149730/0x14A0D0 call it per voice).
struct CEngineVoice
{
    // 0x00159330 (gain=EAX, voice=EBX, this=ESI = the racer; scale on the stack; ret 4)
    void Update3D(const float *gain, CSound3D *voice, float scale);
};

#endif
