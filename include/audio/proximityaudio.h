// Proximity "whoosh" audio for racers passing scenery (proximityaudio.cpp). The object lives inside the
// game-side audio system at +0x34C0 (audio/audiogame.h).
#ifndef AUDIO_PROXIMITYAUDIO_H
#define AUDIO_PROXIMITYAUDIO_H

#include "core/vec4.h"

// Plays the rush of air when a fast car passes close to a wall, a bridge or a roof. One for all cars; its two times (world time)
// keep the whooshes apart.
class CProximityAudio
{
public:
    void Update();                                                  // 0x155FD0 (this on the stack, ret 4)
    void PlaySound(const CVec4 &pos, float volume, float pitch);    // 0x156300 (`this` unused, ret 8)

    float m_lastTime;                   // +0x00
    float m_nextTime;                   // +0x04
};

#endif
