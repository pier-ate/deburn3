// Places an engine sound in the world (nothing to do with cameras): position and speed of the car, volume, frequency and balance.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <float.h>
#include "core/conv.h"
#include "camera/emitterspec.h"
#include "vehicle/carentity.h"
#include "audio/sound3d.h"              // CSlotCar
#include "audio/soundparams.h"          // EVoiceState

extern "C" int RwVoiceIsPlaying(void *handle);                       // 0x0020BD20 (cg1/audioengine.h)
// PlaceVoice 0x1CA9A0 is in camera/emitterspec.h

// FUNCTION: 0x00159060 ?PlaceEmitter@SBalance@@
// Does nothing unless the voice is playing, or paused while it played (VOICEF_HELD). The balance runs from -1 to 1 by which of the
// two sides is louder: 0 when they are equal, -1 with the left alone, 1 with the right alone. The block is described in
// camera/emitterspec.h.
// Must stay: the return inside case PAUSED, gain right after volume, and ratio set by if / else.
void SBalance::PlaceEmitter(SVoice *voice, const CEngineEmitterPlayer *player, float volumeScale, float frequencyScale) const
{
    CONV_STACK(voice);
    bool active = false;
    switch (voice->m_state) {
    case VOICESTATE_PLAYING:
    case VOICESTATE_FADE_OUT:
    case VOICESTATE_FADE_IN:
        active = RwVoiceIsPlaying(voice->m_handle) != 0;
        break;
    case VOICESTATE_PAUSED:
        if (voice->m_flags & VOICEF_HELD)
            active = true;
        else
            return;
        break;
    }
    if (active == false)
        return;

    SEmitterPlace p;
    p.pos[2] = p.pos[1] = p.pos[0] = FLT_MIN;
    p.vel[0] = 0.0f;
    p.vel[1] = 0.0f;
    p.vel[2] = 0.0f;
    p.sound = 0;
    p.volume = -1.0f;
    p.pitch = -1.0f;
    p.frequency = -1.0f;
    p.pan = FLT_MIN;
    p.startDelay = 0.0f;
    p.maxDistance = 50.0f;
    p.minDistance = 15.0f;
    p.startSample = -1;
    p.group = 0;
    p.looped = 0;
    p.b46 = 0;

    const CVec4 &carVel = g_playerSlots[player->m_slot].car->Velocity();
    CVec4 v(carVel.v);
    p.vel[0] = v.x;
    p.vel[1] = v.y;
    p.vel[2] = v.z;
    p.pos[0] = player->m_pos[0];
    p.pos[1] = player->m_pos[1];
    p.pos[2] = player->m_pos[2];

    float hi, lo;
    bool leftLouder;
    if (left > right) {
        hi = left;
        lo = right;
        leftLouder = true;
    } else {
        hi = right;
        lo = left;
        leftLouder = false;
    }
    float ratio;
    if (hi != 0.0f)
        ratio = (1.0f / hi) * lo;
    else
        ratio = 1.0f;
    if (leftLouder)
        ratio = ratio - 1.0f;
    else
        ratio = 1.0f - ratio;
    p.channelPan = ratio;
    p.volume = volume * volumeScale;
    p.gain = p.volume;
    p.frequency = frequency * frequencyScale;
    PlaceVoice(voice, &p);
}
