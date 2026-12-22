// Positional-sound emitter set-up used by the engine-sound update (0x159060, called from 0x149730).
// Provisional names: the "camera" TU range 0x159060-0x159240 is audio code (wave1-avc).
#ifndef CAMERA_EMITTERSPEC_H
#define CAMERA_EMITTERSPEC_H

#include "core/vec4.h"

// Tells the voice system how to place one emitter (0x48 bytes; built on the stack by 0x159060
// and passed to 0x1CA9A0).
struct SEmitterPlace
{
    float pos[3];           // +0x00 listener position (player +0x40)
    float vel[3];           // +0x0C velocity of the player's car (car +0xB0)
    int   zero18;           // +0x18
    float volL;             // +0x1C
    float f20;              // +0x20
    float volR;             // +0x24
    float minDist;          // +0x28
    float balance;          // +0x2C
    float volScale;         // +0x30
    float f34;              // +0x34
    float refDist;          // +0x38
    float maxDist;          // +0x3C
    int   handle;           // +0x40
    unsigned char b44, b45, b46;
};

// A voice (sound-system object): +0x14 handle, +0x2E source type, +0x31 flags.
struct SVoice
{
    char          pad00[0x14];
    void         *m_handle;     // +0x14
    char          pad18[0x2E - 0x18];
    unsigned char m_type;       // +0x2E 0, 1, 3 = streamed; 2 = flag-driven
    char          pad2F[2];
    unsigned char m_flags;      // +0x31 (bit 3 = active)
};

struct CEngineEmitterPlayer;

struct SBalance                 // the four floats read through ESI
{
    float scaleL, scaleR, a, b;

    // 0x159060: this=ESI, player=EDI, voice and two floats on the stack (ret 0xC). The balance is `this` or the first
    // argument, the player right of the voice: the caller's order (h4h: 0x149730).
    void PlaceEmitter(SVoice *voice, const CEngineEmitterPlayer *player, float gainL, float gainR) const;
};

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
