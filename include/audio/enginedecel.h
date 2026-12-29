// The dump valve of the turbo of a player's car ("Dump Valve .." of VehicleAudio/Turbo): a one-shot started when the driver lets go
// of the accelerator or changes gear, the louder the more the turbo was up. Object at CVehicleAudio+0x14C. Its configuration is the
// first part of the block that CVehicleAudio+0x70 points to: FindConfig (vehicleaudio.cpp) sets start values, with volumes of 0,
// and Load (playerengine.cpp) puts in what Data/vdb.xml has for the car model.
// Code: enginedecel.cpp.
#ifndef AUDIO_ENGINEDECEL_H
#define AUDIO_ENGINEDECEL_H

#include "audio/soundparams.h"
#include "game/racers.h"
#include "vehicle/carentity.h"

// The numbers a car model gives for it.
struct CEngineDecelCfg
{
    int   m_offsetRange;                // +0x00 samples: the start offset grows as the level falls
    float m_maxFallStep;                    // +0x04 rpm a frame: how fast m_rpm may fall (negative: "Falloff Lag", -100)
    float m_maxRise;                    // +0x08 and rise ("Rising Lag", 100)
    float m_trigger;                    // +0x0C a fall below this (negative) starts the sound
    float m_maxFall;                    // +0x10 (negative) also the full-level fall
    float m_fadeStart;                  // +0x14 rpm where the level starts to rise from 0
    float m_fadeEnd;                    // +0x18 rpm of full level
    float m_volMin;                     // +0x1C volume at level 0
    float m_volMax;                     // +0x20 volume at level 1
};

// The sound of one car.
struct CEngineDecel
{
    void   *m_bank;                     // +0x00 the bank the sound came from (0x13E5B0)
    CSound *m_sound;                    // +0x04
    float   m_rpm;                      // +0x08 smoothed engine speed (rpm)
    float   m_level;                    // +0x0C 0..1 from m_rpm: how far the turbo is up; also an input of the engine's curves
    int     m_voiceId;                  // +0x10 id of m_voice when it was started
    CVoice *m_voice;                    // +0x14

    // 0x0013E640 (this=EAX, racer=EBX, cfg=EDI)
    void Update(CRacer *racer, const CEngineDecelCfg *cfg);
    // 0x0013E7B0 (racer=ECX, cfg=EAX, this and level on the stack, ret 8)
    void Start(CRacer *racer, const CEngineDecelCfg *cfg, float level);
    // 0x0013E5B0 (name=EAX, this=EDI; returns false if the bank failed to load)
    bool Init(const char *name);
    // 0x0013E910 (this=ESI, racer=EAX)
    void UpdateVoice(CRacer *racer);
};

#endif
