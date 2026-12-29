// What a car's engine sound depends on (engine speed, gear, throttle, speed), gathered from the racer by 0x1594E0 for the
// vehicle audio update (0x14978C, 0x14A12E).
#ifndef AUDIO_ENGINEAUDIO_H
#define AUDIO_ENGINEAUDIO_H

#include "audio/enginesoundcfg.h"

// The state of one engine in one frame. Read as an array of seven floats: CSoundCurve::input is the number of the one that a
// curve follows. The engine of each next racer, rivals too, is made to turn 2% faster, probably so that equal cars do not sound as one.
struct CEngineAudioParams               // 0x1C bytes
{
    float rpm;                          // +0x00 engine rad/s x 60/2pi, x (1 + 0.02 * slot)
    float gear;                         // +0x04
    float throttle[3];                  // +0x08 (three copies)
    float speedMph;                     // +0x14
    float turboLevel;                          // +0x18 how far the turbo is up (CEngineDecel::m_level; 0 for other cars)
};

// The racer (CRacer) whose engine is heard; a racer who does not take part has no engine sound.
struct CEngineAudioSource
{
    char pad0000[0x19A8];
    char m_active;                      // +0x19A8 a bool: the racer takes part (CRaceProgress::active)
    char pad19A9[0x19BC - 0x19A9];
    char m_player;                      // +0x19BC the racer's slot (CRaceProgress::slot), 0 for the first player; rivals have one too
};

// 0x001594E0 (src=EAX, out=EDX, turboLevel on the stack, ret 4). Must have src after out and not be a member: the callers set up
// src first.
void __stdcall GetEngineParamsOf(CEngineAudioParams *out, const CEngineAudioSource &src, float turboLevel);

// Per-parameter limits on the change between two frames (the gear, component 1, and the turbo, 6, are not limited):
// CEngineSoundCfg::limits.
// Must stay a plain C clamp, not core/maths.h's ClampF in assembly.
static inline float ClampValue(float v, float lo, float hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

// value = prev + clamp(value - prev, range). Must read value, the limits and then prev.
static inline void LimitChange(float &value, const float &prev, const CParamRange &range)
{
    float v = value;
    float lo = range.min;
    float hi = range.max;
    float p = prev;
    value = ClampValue(v - p, lo, hi) + p;
}

// 0x001595A0 (cur=ECX, prev=EDX, limits=EAX): cur = prev + clamp(cur - prev, min, max).
// Must stay `inline` and never be expanded: its callers do not rely on the registers it leaves alone
// (CVehicleSoundSlot::Update 0x14A0D0).
inline __declspec(noinline) void LimitParamChange(const CEngineAudioParams *prev, CEngineAudioParams *cur,
                                                  const CParamRange *limits)
{
    LimitChange(cur->rpm, prev->rpm, limits[0]);
    // the gear (component 1) changes freely
    LimitChange(cur->throttle[0], prev->throttle[0], limits[2]);
    LimitChange(cur->throttle[1], prev->throttle[1], limits[3]);
    LimitChange(cur->throttle[2], prev->throttle[2], limits[4]);
    LimitChange(cur->speedMph, prev->speedMph, limits[5]);
}

#endif
