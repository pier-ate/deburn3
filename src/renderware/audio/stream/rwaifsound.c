/*
 * RenderWare Audio, streams: the interface of sounds: the 3D voice's attributes and the two that the sound manager sorts by.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwauuid.h"

/* Volume, pan, send level and the priorities have 8-bit types here (rwatype.c registers them with one byte, 0..255 and -128..127), but the
   sound's own tables say real, and its functions take a real of 0..1 or -1..1. */

const RwUUID rwaUUIDSoundInterface         = {0xFEA8D181, 0x313E, 0x49EC, {0xB0, 0x8A, 0x21, 0x1F, 0x39, 0x76, 0x57, 0x66}};
const RwUUID rwaUUIDSoundSetPriority       = {0xE0F2299D, 0x47B3, 0x4280, {0xB3, 0xCF, 0xB5, 0xEA, 0xB5, 0x04, 0x42, 0xE4}};
const RwUUID rwaUUIDSoundGetPriority       = {0x642C23D3, 0xC419, 0x4C51, {0x91, 0x57, 0x97, 0xBB, 0x31, 0x09, 0x99, 0x28}};
const RwUUID rwaUUIDSoundSetPriorityWeight = {0x7EE1AE7F, 0x04D7, 0x4034, {0x83, 0xD4, 0x0B, 0x58, 0xA2, 0x09, 0x69, 0x39}};
const RwUUID rwaUUIDSoundGetPriorityWeight = {0x29FBA217, 0x7B15, 0x49FE, {0x90, 0x5D, 0x9F, 0x09, 0x7C, 0x9B, 0x2D, 0x6A}};

// GLOBAL: 0x003C2CC8
static RwaInterfaceAttribute soundSetTable[] = {
    RWAINTERFACEROW(rwaUUIDSoundSetPriority, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDSoundSetPriorityWeight, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDVoiceSetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetListenerRelativePos, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetListenerRelativeVel, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetMinDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetMaxDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetFrequency, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetVolume, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDVoiceSetPlaying, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceSetPlayPosition, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDVoiceSetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceSetWave, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDVoiceSetPan, rwaUUIDTypeInt8),
    RWAINTERFACEROW(rwaUUIDVoiceSetSendLevel, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDVoiceSetMixLevels, rwaUUIDTypePointer),
};

// GLOBAL: 0x003C2E20
static RwaInterfaceAttribute soundGetTable[] = {
    RWAINTERFACEROW(rwaUUIDSoundGetPriority, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDSoundGetPriorityWeight, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDVoiceGetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetListenerRelativePos, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetListenerRelativeVel, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetMinDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetMaxDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetFrequency, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetVolume, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDVoiceGetPlaying, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetPlayPosition, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDVoiceGetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetWave, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDVoiceGetPan, rwaUUIDTypeInt8),
    RWAINTERFACEROW(rwaUUIDVoiceGet2D, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetSendLevel, rwaUUIDTypeUInt8),
    RWAINTERFACEROW(rwaUUIDVoiceGetMixLevels, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041C7C8
static RwaInterface soundInterface = {0};

// FUNCTION: 0x00207DF0
RwaInterface *_rwaSoundInterfaceOpen(void)
{
    RWAINTERFACEOPEN(soundInterface, rwaUUIDSoundInterface, soundSetTable, soundGetTable);
}

// FUNCTION: 0x00207E40
RwBool _rwaSoundInterfaceClose(void)
{
    return RwaInterfaceDestroy(&soundInterface);
}
