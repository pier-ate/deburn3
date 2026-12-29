// The two looped scraping sounds of a car (CB3SoundScrape), the static noise and the "FLASH" sound.
#ifndef AUDIO_AMBIENTAUDIO_H
#define AUDIO_AMBIENTAUDIO_H

#include "core/inobject.h"
#include "core/random.h"
#include "audio/sfxplayer.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"

#define g_ambientBank IN_OBJECT(g_soundMgr, 0x47e0, void **)  // 0x0040FAF0 the bank of the scraping sounds
extern const CgsID kCarScrapeLowSound;      // 0x0039D158
extern const CgsID kCarScrapeHighSound;      // 0x0039D160

// The low (A) and the high (B) scraping sound of one car, with their levels.
struct CB3SoundScrape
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

// Random number generator for audio variation (0x0040F790); CRandom::Int is its integer step.
#define g_audioRandom IN_OBJECT(g_soundMgr, 0x4480, CRandom *)  // 0x0040F790

extern const CgsID kStaticLoopSound;         // 0x0039C330
extern const CgsID kFallbackSound;      // 0x0039C8E8 (looked up in the banks when a set's sound is missing, 0x149B30)
extern const CgsID kSlamSound;         // 0x0039C360 (used by 0x140610)
extern const CgsID kShuntSound;          // 0x0039C358 (kStaticLoopSound+0x28; used by 0x140480)
#define kMenuSound IN_OBJECT(g_soundMgr, 0x4e4, const CgsID *)  // 0x0040B7F4-relative local id 0x6C51001C37800000

// A second view of CSfxPlayer (g_sfx is the only one that PlayStart gets): `voice` is its m_voice, `bank` its m_frontEndBank.
struct CSfxVoiceOwner
{
    char    pad00[4];
    CVoice *voice;                      // +0x04
    char    pad08[0x7C - 0x08];
    void   *bank;                       // +0x7C

    void PlayStart();                   // 0x00142020 (this on the stack, ret 4)
};

void PlayFlash();                    // 0x001419F0

#endif
