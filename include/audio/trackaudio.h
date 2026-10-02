// Track (world) audio: the object at 0x0040F270, owner of the ambience loops, car alarms, crash
// streams and per-track sound banks (audio_015.cpp, audio_016.cpp, audio_018.cpp; placeholder
// names, partial layout).
#ifndef AUDIO_TRACKAUDIO_H
#define AUDIO_TRACKAUDIO_H

#include "audio/layeredloop.h"
#include "vehicle/carentity.h"

enum { kMaxCarAlarms = 4 };

struct CTrackAudio
{
    char          pad000[0x10];
    CLayeredLoop  m_loops[6];               // +0x010 (updated by 0x14C930)
    char          pad190[0x520 - 0x190];
    int           m_randA;                  // +0x520 alarm sound picker (additive generator)
    int           m_randB;                  // +0x524
    char          pad528[0x84C - 0x528];
    CSound       *m_alarmSoundB;            // +0x84C the second car alarm
    char          pad850[0x864 - 0x850];
    CVoice       *m_voice864;               // +0x864
    char          pad868[0x880 - 0x868];
    void         *m_bank;                   // +0x880 per-track bank
    char          pad884[0x8EC - 0x884];
    CVec3f        m_alarmPos[kMaxCarAlarms];        // +0x8EC
    CVoice       *m_alarmVoices[kMaxCarAlarms];     // +0x91C
    CCarEntity   *m_alarmCars[kMaxCarAlarms];       // +0x92C
    unsigned char m_alarmTick;              // +0x93C
    unsigned char m_numAlarms;              // +0x93D

    float Jitter(float amount);             // 0x0014A6B0 (this=EAX, amount on the stack, ret 4)
    void StopVoice864();                    // 0x00150620 (this=EDI)
    void AddCarAlarm(CCarEntity *car);      // 0x00151EC0 (this and car on the stack, ret 8)
    void UpdateCarAlarms();                 // 0x001520D0 (this=ESI)
};

extern CTrackAudio g_trackAudio;            // 0x0040F270

#endif
