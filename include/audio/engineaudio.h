// Engine-sound parameters gathered from a player's car (provisional; 0x1594E0, called from the
// vehicle audio update at 0x14978C and 0x14A12E with the audio object in EAX and the block in EDX).
#ifndef AUDIO_ENGINEAUDIO_H
#define AUDIO_ENGINEAUDIO_H

#include "audio/enginesoundcfg.h"

struct CEngineAudioParams               // 0x1C bytes
{
    float rpm;                          // +0x00 engine rad/s x 60/2pi, x (1 + 0.02 * player)
    float gear;                         // +0x04
    float throttle[3];                  // +0x08 (three copies)
    float speedMph;                     // +0x14
    float f18;                          // +0x18 caller-supplied
};

struct CEngineAudioSource
{
    char pad0000[0x19BC];
    char m_player;                      // +0x19BC
};

// 0x001594E0 with the game's call set-up order (match_m36): src (EAX) is set up BEFORE out (EDX), so the source
// is declared after out (a member's `this` is always set up last). this=EAX out=EDX f18 on the stack, ret 4.
void __stdcall GetEngineParamsOf(CEngineAudioParams *out, const CEngineAudioSource &src, float f18);

// Per-parameter limits on the change between two frames (component 1, the gear, isn't limited):
// CEngineSoundCfg::limits.
// A plain C clamp (not core/maths.h's asm ClampF).
static inline float ClampValue(float v, float lo, float hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

// value = prev + clamp(value - prev, range). The reads happen in this order in the game (value,
// limits, then prev); reading prev first swaps XMM1/XMM2 in every block but the first.
static inline void LimitChange(float &value, const float &prev, const CParamRange &range)
{
    float v = value;
    float lo = range.min;
    float hi = range.max;
    float p = prev;
    value = ClampValue(v - p, lo, hi) + p;
}

// 0x001595A0 (cur=ECX, prev=EDX, limits=EAX): cur = prev + clamp(cur - prev, min, max).
// A header inline that the game never expands: an out-of-line COMDAT, so its callers assume it clobbers
// EAX/ECX/EDX (CVehicleSoundSlot::Set 0x14A0D0 recomputes `lea ebx,[esp+0x1C]` after the call; a plain
// function let the final link keep cur in ECX: esc227/esc229). Out-of-line copy marked in camera/camera_011.cpp.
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
