// The scraping of a player's car along a wall, another car or a loose object, a looped sound in two layers. There are six, one for
// each racer's slot, stride 0x40, at +0x10 of audio/trackaudio.h's CTrackAudio (updated from 0x14C930), but only the cars of the
// players on this console set theirs off (PlayWorldContact, PlayCarHit in trackaudio.cpp). Each layer gets louder and higher over
// its own ranges of m_value; both play at the same time. Code: layeredloop.cpp.
#ifndef AUDIO_LAYEREDLOOP_H
#define AUDIO_LAYEREDLOOP_H

#include "audio/soundparams.h"

// One such loop. During an event nobody stops it: it dies away within m_life frames when its owner no longer sets m_trigger, and
// fades out sooner when the car gets too slow.
struct CLayeredLoop                     // 0x40 bytes
{
    CVec3f  m_pos;                      // +0x00
    char    pad0C[4];
    CVoice *m_voices[2];                // +0x10
    int     m_voiceIds[2];              // +0x18
    CSound *m_sounds[2];                // +0x20
    float   m_fade;                     // +0x28 0 = the layers' normal gains, 1 = those of a crash (steps of 0.1)
    float   m_value;                    // +0x2C drives both layers: the speed of the car
    float   m_volume;                   // +0x30
    char    pad34[4];
    int     m_life;                     // +0x38 frames left; the volume is this x 0.04. Each contact adds 2, up to 25 or 26
    bool    m_trigger;                  // +0x3C set by the owner, consumed by Update
    char    pad3D[3];

    void Update(bool crashing);                 // 0x00152290 (this=ECX, crashing=AL)
    void Start(int layer, CSound *sound);       // 0x00152330 (this=EBX, sound=EDX, layer on the stack, ret 4)
    void UpdateLayer(int layer);                // 0x00152400 (this=ESI, layer=EDX)

    float LifeScale() const { return (float)m_life * 0.04f; }
};

#endif
