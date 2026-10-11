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
// 0x001595A0 (cur=ECX, prev=EDX, limits=EAX): cur = prev + clamp(cur - prev, min, max).
void LimitParamChange(const CEngineAudioParams *prev, CEngineAudioParams *cur,
                      const CParamRange *limits);

#endif
