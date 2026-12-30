// Places an engine sound in the world (0x159060, called from the engine-sound update 0x149730): position and speed of the car,
// volumes and balance. Nothing to do with cameras.
#ifndef AUDIO_ENGINEEMITTER_H
#define AUDIO_ENGINEEMITTER_H

#include "core/vec4.h"
#include "audio/soundparams.h"

struct CPlayerChannel;                  // cg1/audioengine.h
struct CEngineEmitterPlayer;

// The first outputs of a layer's curves: the volume, the frequency in Hz, and how loud the recording's left and right channel are.
struct SEngineVoiceLevels
{
    float volume, frequency, left, right;

    // 0x159060: this=ESI, player=EDI, channel and two floats on the stack (ret 0xC). Must keep the
    // player behind the channel, for 0x149730.
    void PlaceEmitter(CPlayerChannel *channel, const CEngineEmitterPlayer *player, float volumeScale, float frequencyScale) const;
};

// The player's car, as far as this needs it.
struct CEngineEmitterPlayer
{
    char  pad00[0x40];
    float m_pos[3];             // +0x40
    char  pad4C[0x19BC - 0x4C];
    char  m_slot;               // +0x19BC index into g_playerSlots (stride 0x30)
};

// 0x001CA9A0 (channel and params on the stack, ret 8): gives a playing channel new parameters.
extern void __stdcall PlaceVoice(CPlayerChannel *channel, const CSoundParams *params);

#endif
