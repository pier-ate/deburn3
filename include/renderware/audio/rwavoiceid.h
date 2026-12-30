/*
 * RenderWare Audio: the names of a voice's attributes, for the sound (which passes them on) and the platform's voice (which has them).
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWAVOICEID_H
#define RENDERWARE_AUDIO_RWAVOICEID_H

#include "renderware/audio/rwabase.h"

/* the 3D voice interface (core/rwaif3dvoice.c) */
// GLOBAL: 0x0036DCAC
extern const RwUUID rwaUUID3DVoiceInterface;
// GLOBAL: 0x0036DCBC
extern const RwUUID rwaUUIDVoiceSetPosition;
// GLOBAL: 0x0036DCCC
extern const RwUUID rwaUUIDVoiceGetPosition;
// GLOBAL: 0x0036DCDC
extern const RwUUID rwaUUIDVoiceSetVelocity;
// GLOBAL: 0x0036DCEC
extern const RwUUID rwaUUIDVoiceGetVelocity;
// GLOBAL: 0x0036DCFC
extern const RwUUID rwaUUIDVoiceSetListenerRelativePos;
// GLOBAL: 0x0036DD0C
extern const RwUUID rwaUUIDVoiceGetListenerRelativePos;
// GLOBAL: 0x0036DD1C
extern const RwUUID rwaUUIDVoiceSetListenerRelativeVel;
// GLOBAL: 0x0036DD2C
extern const RwUUID rwaUUIDVoiceGetListenerRelativeVel;
// GLOBAL: 0x0036DD3C
extern const RwUUID rwaUUIDVoiceSetMinDistance;
// GLOBAL: 0x0036DD4C
extern const RwUUID rwaUUIDVoiceGetMinDistance;
// GLOBAL: 0x0036DD5C
extern const RwUUID rwaUUIDVoiceSetMaxDistance;
// GLOBAL: 0x0036DD6C
extern const RwUUID rwaUUIDVoiceGetMaxDistance;

/* the plain voice interface (core/rwaifvoice.c); the 3D interface has all of these too */
// GLOBAL: 0x0036DD7C
extern const RwUUID rwaUUIDVoiceInterface;
// GLOBAL: 0x0036DD8C
extern const RwUUID rwaUUIDVoiceSetFrequency;
// GLOBAL: 0x0036DD9C
extern const RwUUID rwaUUIDVoiceGetFrequency;
// GLOBAL: 0x0036DDAC
extern const RwUUID rwaUUIDVoiceSetVolume;
// GLOBAL: 0x0036DDBC
extern const RwUUID rwaUUIDVoiceGetVolume;
// GLOBAL: 0x0036DDCC
extern const RwUUID rwaUUIDVoiceSetPlaying;
// GLOBAL: 0x0036DDDC
extern const RwUUID rwaUUIDVoiceGetPlaying;
// GLOBAL: 0x0036DDEC
extern const RwUUID rwaUUIDVoiceSetPlayPosition;
// GLOBAL: 0x0036DDFC
extern const RwUUID rwaUUIDVoiceGetPlayPosition;
// GLOBAL: 0x0036DE0C
extern const RwUUID rwaUUIDVoiceSetLooped;
// GLOBAL: 0x0036DE1C
extern const RwUUID rwaUUIDVoiceGetLooped;
// GLOBAL: 0x0036DE2C
extern const RwUUID rwaUUIDVoiceSetWave;
// GLOBAL: 0x0036DE3C
extern const RwUUID rwaUUIDVoiceGetWave;
// GLOBAL: 0x0036DE4C
extern const RwUUID rwaUUIDVoiceSetPan;
// GLOBAL: 0x0036DE5C
extern const RwUUID rwaUUIDVoiceGetPan;
// GLOBAL: 0x0036DE6C
extern const RwUUID rwaUUIDVoiceGet2D;
// GLOBAL: 0x0036DE7C
extern const RwUUID rwaUUIDVoiceSetSendLevel;
// GLOBAL: 0x0036DE8C
extern const RwUUID rwaUUIDVoiceGetSendLevel;
// GLOBAL: 0x0036DE9C
extern const RwUUID rwaUUIDVoiceSetMixLevels;
// GLOBAL: 0x0036DEAC
extern const RwUUID rwaUUIDVoiceGetMixLevels;

#endif
