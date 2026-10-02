// Small audio owners (placeholder names): an ambience object reset by 0x1521C0, and the random
// one-shot played by 0x142020.
#ifndef AUDIO_AMBIENTAUDIO_H
#define AUDIO_AMBIENTAUDIO_H

#include "core/random.h"
#include "audio/sfxplayer.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"

extern void *g_ambientBank;             // 0x0040FAF0 sound bank of the ambience sounds
extern const CgsID kAmbientSoundA;      // 0x0039D158
extern const CgsID kAmbientSoundB;      // 0x0039D160

struct CAmbientAudio
{
    char       pad00[0x10];
    CSfxVoice *voiceA;                  // +0x10
    CSfxVoice *voiceB;                  // +0x14
    int        idA;                     // +0x18
    int        idB;                     // +0x1C
    CSound    *soundA;                  // +0x20
    CSound    *soundB;                  // +0x24
    float      time;                    // +0x28
    float      levelA;                  // +0x2C
    float      levelB;                  // +0x30

    bool Reset();                       // 0x001521C0 (this=ESI)
};

// Random number generator for audio variation (0x0040F790): the integer step of CRandom.
// MERGE ITEM (include/core/random.h): belongs there as CRandom::Int().
extern CRandom g_audioRandom;           // 0x0040F790
inline unsigned RandomInt(CRandom &r)
{
    int v = (r.a << 16) + (short)((unsigned)r.a >> 16) + r.b;
    r.b += v;
    r.a = v;
    return (unsigned)v;
}

extern const CgsID kStartSound;         // 0x0039C330
extern const CgsID kMenuSound;          // 0x0040B7F4-relative local id 0x6C51001C37800000

struct CSfxVoiceOwner
{
    char    pad00[4];
    CVoice *voice;                      // +0x04
    char    pad08[0x7C - 0x08];
    void   *bank;                       // +0x7C

    void PlayStart();                   // 0x00142020 (this on the stack, ret 4)
};

void PlayMenuLoop();                    // 0x001419F0

#endif
