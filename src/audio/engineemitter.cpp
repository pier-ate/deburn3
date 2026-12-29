// Places an engine sound in the world (nothing to do with cameras): position and speed of the car, volume, frequency and balance.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <float.h>
#include "core/conv.h"
#include "audio/engineemitter.h"
#include "vehicle/carentity.h"
#include "audio/sound3d.h"              // CSlotCar
#include "cg1/audioengine.h"            // CPlayerChannel

// FUNCTION: 0x00159060 ?PlaceEmitter@SEngineVoiceLevels@@
// Does nothing unless the channel is playing, or paused while it played (VOICEF_HELD). The balance runs from -1 to 1 by which of the
// two sides is louder: 0 when they are equal, -1 with the left alone, 1 with the right alone.
// Must stay: the return inside case PAUSED, gain right after volume, and ratio set by if / else.
void SEngineVoiceLevels::PlaceEmitter(CPlayerChannel *channel, const CEngineEmitterPlayer *player, float volumeScale, float frequencyScale) const
{
    CONV_STACK(channel);
    bool active = false;
    switch (channel->state) {
    case VOICESTATE_PLAYING:
    case VOICESTATE_FADE_OUT:
    case VOICESTATE_FADE_IN:
        active = RwVoiceIsPlaying(channel->handleA) != 0;
        break;
    case VOICESTATE_PAUSED:
        if (channel->flags & VOICEF_HELD)
            active = true;
        else
            return;
        break;
    }
    if (active == false)
        return;

    CSoundParams p;
    const CVec4 &carVel = g_playerSlots[player->m_slot].car->Velocity();
    CVec4 v(carVel.v);
    p.m_vx = v.x;
    p.m_vy = v.y;
    p.m_vz = v.z;
    p.m_x = player->m_pos[0];
    p.m_y = player->m_pos[1];
    p.m_z = player->m_pos[2];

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
    p.m_channelPan = ratio;
    p.m_volume = volume * volumeScale;
    p.m_gain = p.m_volume;
    p.m_frequency = frequency * frequencyScale;
    PlaceVoice(channel, &p);
}
