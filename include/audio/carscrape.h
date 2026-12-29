// The two looped scraping sounds of a car (CB3SoundScrape), the static noise and the "FLASH" sound.
#ifndef AUDIO_CARSCRAPE_H
#define AUDIO_CARSCRAPE_H

#include "core/inobject.h"
#include "core/random.h"
#include "audio/sfxplayer.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"

#define g_ambientBank IN_OBJECT(g_soundMgr, 0x47e0, void **)  // 0x0040FAF0 the bank of the scraping sounds
extern const CgsID kCarScrapeLowSound;      // 0x0039D158
extern const CgsID kCarScrapeHighSound;      // 0x0039D160

// The low (A) and the high (B) scraping sound of one car: the same object as audio/layeredloop.h's CLayeredLoop (six of them,
// CTrackAudio::m_loops), whose names are the right ones for the last three members.
struct CB3SoundScrape
{
    char       pad00[0x10];
    CSfxVoice *voiceA;                  // +0x10
    CSfxVoice *voiceB;                  // +0x14
    int        idA;                     // +0x18
    int        idB;                     // +0x1C
    CSound    *soundA;                  // +0x20
    CSound    *soundB;                  // +0x24
    float      time;                    // +0x28 not a time: how far the sounds have changed to those of a crash (m_fade)
    float      levelA;                  // +0x2C of both sounds: the speed of the car (m_value)
    float      levelB;                  // +0x30 of both sounds: the volume (m_volume)

    bool Reset();                       // 0x001521C0 (this=ESI)
};

// Random number generator for audio variation (0x0040F790); CRandom::Int is its integer step.
#define g_audioRandom IN_OBJECT(g_soundMgr, 0x4480, CRandom *)  // 0x0040F790

extern const CgsID kStaticLoopSound;         // 0x0039C330 "STATICLP"
extern const CgsID kFallbackSound;      // 0x0039C8E8 "TURBINE" (looked up in the banks when a set's sound is missing, 0x149B30)
extern const CgsID kSlamSound;         // 0x0039C360 "SLAM" (used by 0x140610)
extern const CgsID kShuntSound;          // 0x0039C358 "SHUNT" (used by 0x140480)
#define kMenuSound IN_OBJECT(g_soundMgr, 0x4e4, const CgsID *)  // 0x0040B7F4 not a sound id: the list of banks, CSoundMgr::m_banks; nothing uses this

void PlayFlash();                    // 0x001419F0

#endif
