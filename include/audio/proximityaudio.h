// Proximity "whoosh" audio for racers passing scenery (TU audio_022). The object lives inside the
// vehicle audio set-up at +0x34C0 (pushed by 0x13F0D0). Names are placeholders.
#ifndef AUDIO_PROXIMITYAUDIO_H
#define AUDIO_PROXIMITYAUDIO_H

#include "render/vec4.h"

class CProximityAudio
{
public:
    void Update();                                                  // 0x155FD0 (this on the stack, ret 4)
    void PlaySound(const CVec4 &pos, float volume, float pitch);    // 0x156300 (`this` unused, ret 8)

    float m_lastTime;                   // +0x00
    float m_nextTime;                   // +0x04
};

#endif
