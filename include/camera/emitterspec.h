// Places an engine sound in the world (0x159060, called from the engine-sound update 0x149730): position and speed of the car,
// volumes and balance. Nothing to do with cameras.
#ifndef CAMERA_EMITTERSPEC_H
#define CAMERA_EMITTERSPEC_H

#include "core/vec4.h"

// Tells the voice system how to place one emitter (0x48 bytes; built on the stack by 0x159060
// and passed to 0x1CA9A0, which reads it as a CSoundParams, audio/soundparams.h: the names in the comments are its).
struct SEmitterPlace
{
    float pos[3];           // +0x00 the car's position (player +0x40)
    float vel[3];           // +0x0C velocity of the player's car (car +0xB0)
    int   sound;           // +0x18 m_sound
    float volume;             // +0x1C m_volume
    float pitch;              // +0x20 m_pitch
    float frequency;             // +0x24 m_frequency, in Hz
    float pan;          // +0x28 m_pan
    float channelPan;          // +0x2C m_channelPan: -1 left .. 1 right, over the two channels of the recording
    float gain;         // +0x30 m_gain
    float startDelay;              // +0x34 m_startDelay
    float maxDistance;          // +0x38 m_maxDistance
    float minDistance;          // +0x3C m_minDistance
    int   startSample;           // +0x40 m_startSample
    unsigned char group, looped, b46;    // the group, m_looped, m_ignoreVolumeOption
};

// A channel of the sound player (CPlayerChannel, cg1/audioengine.h).
struct SVoice
{
    char          pad00[0x14];
    void         *m_handle;     // +0x14
    char          pad18[0x2E - 0x18];
    unsigned char m_state;       // +0x2E its state, EVoiceState
    char          pad2F[2];
    unsigned char m_flags;      // +0x31 VOICEF_*
};

struct CEngineEmitterPlayer;

// The first outputs of a layer's curves: the volume, the frequency in Hz, and how loud the recording is on
// the left (a) and on the right (b).
struct SBalance
{
    float volume, frequency, left, right;

    // 0x159060: this=ESI, player=EDI, voice and two floats on the stack (ret 0xC). Must keep the
    // player behind the voice, for 0x149730.
    void PlaceEmitter(SVoice *voice, const CEngineEmitterPlayer *player, float volumeScale, float frequencyScale) const;
};

// The player's car, as far as this needs it.
struct CEngineEmitterPlayer
{
    char  pad00[0x40];
    float m_pos[3];             // +0x40
    char  pad4C[0x19BC - 0x4C];
    char  m_slot;               // +0x19BC index into g_playerSlots (stride 0x30)
};

// 0x001CA9A0 (voice and place on the stack, ret 8).
extern void __stdcall PlaceVoice(SVoice *voice, const SEmitterPlace *place);

#endif
