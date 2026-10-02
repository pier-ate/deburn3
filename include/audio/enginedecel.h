// Engine deceleration sound of a player car (placeholder names): a one-shot started when the
// engine speed falls quickly (off throttle), faded in with the engine speed. Object at
// CVehicleAudio+0x14C, its configuration at CVehicleAudio+0x70 (vehicleaudio.cpp loads it).
// Code: audio_003.cpp (0x13E640-0x13E980).
#ifndef AUDIO_ENGINEDECEL_H
#define AUDIO_ENGINEDECEL_H

#include "audio/soundparams.h"
#include "game/racers.h"
#include "vehicle/carentity.h"

struct CEngineDecelCfg
{
    int   m_offsetRange;                // +0x00 samples: the start offset grows as the level falls
    float m_minRise;                    // +0x04 limits on the per-frame engine-speed change (rising)
    float m_maxRise;                    // +0x08
    float m_trigger;                    // +0x0C a fall below this (negative) starts the sound
    float m_maxFall;                    // +0x10 (negative) also the full-level fall
    float m_fadeStart;                  // +0x14 rpm where the level starts to rise from 0
    float m_fadeEnd;                    // +0x18 rpm of full level
    float m_volMin;                     // +0x1C volume at level 0
    float m_volMax;                     // +0x20 volume at level 1
};

// The racer's sound position (+0x40; also read by 0x159330).
// TODO(merge): a CVec3f field of game/racers.h's CRacer.
struct CRacerSoundPos
{
    char  pad[0x40];
    float x, y, z;                      // +0x40
};

struct CEngineDecel
{
    void   *m_bank;                     // +0x00 the bank the sound came from (0x13E5B0)
    CSound *m_sound;                    // +0x04
    float   m_rpm;                      // +0x08 smoothed engine speed (rpm)
    float   m_level;                    // +0x0C 0..1 from m_rpm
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
