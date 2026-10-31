// Positional (3D) sound voices and their parameter block (placeholder names).
#ifndef AUDIO_SOUND3D_H
#define AUDIO_SOUND3D_H

#include <float.h>

#include "core/vec4.h"
#include "game/racers.h"

#include "audio/soundparams.h"         // CVec3f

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
    bool  b44, b45, b46;                // +0x44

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
        b46 = false;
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

// Transitional: 1 while harness/b3_vehicle_crashprops.drv.cpp's stand-in for 0x10DD20 is linked instead of
// src/vehicle/crashprops.cpp's body.
#define CRASHPROPS_10DD20_STANDIN 1

// The car object of a racer slot (g_racerSlots, 0x64B380): only its velocity is read here.
struct CSlotCar
{
    char  pad00[0xB0];
    CVec4 velocity;                     // +0xB0
    // Transitional draft of 0x10DD20's body (crashprops.cpp), judged under its own name while the harness
    // stand-in serves Func_10DCA0; renamed to Func_10DD20 once it matches.
    void func_0010DD20(int zeroA, int slot, void *table, int zeroB);
    void Func_10DD20(int zeroA, int slot, void *table, int zeroB);  // 0x0010DD20 (this=EBX, zeroA=EAX, slot=ECX, table and zeroB on the stack, ret 8; not decompiled)
    void Func_125100(int a, float b, void *c);  // 0x00125100 (this=ESI, three stack arguments, ret 0xC; src/traffic/C_vt_003B1188.cpp)
};

struct CRacerSlotRec                    // 0x30 bytes (0x0064B380)
{
    char      pad00[0x0C];
    CSlotCar *car;                      // +0x0C
    char      pad10[0x30 - 0x10];
};
extern CRacerSlotRec g_slotCars[];      // 0x0064B380 (= gamemode.h's g_racerSlots)

// The vehicle-audio owner of a racer's engine voices (0x149730/0x14A0D0 call it per voice).
struct CEngineVoice
{
    // 0x00159330 (gain=EAX, voice=EBX, this=ESI = the racer; scale on the stack; ret 4)
    void Update3D(const float *gain, CSound3D *voice, float scale);
};

#endif
