/*
 * RenderWare Audio, streams: the interface of sounds: the 3D voice's attributes and the two that the sound manager sorts by.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwauuid.h"

/* two more types of core/rwatype.c: reals with limits, 0 .. 1 (0x3C1DE4) and -1 .. 1 (0x3C1DE0) */
// GLOBAL: 0x0036DFA0
extern const RwUUID rwaUUIDTypeUnitReal;
// GLOBAL: 0x0036DFB0
extern const RwUUID rwaUUIDTypeSignedUnitReal;

const RwUUID rwaUUIDSoundInterface         = {0xFEA8D181, 0x313E, 0x49EC, {0xB0, 0x8A, 0x21, 0x1F, 0x39, 0x76, 0x57, 0x66}};
const RwUUID rwaUUIDSoundSetPriority       = {0xE0F2299D, 0x47B3, 0x4280, {0xB3, 0xCF, 0xB5, 0xEA, 0xB5, 0x04, 0x42, 0xE4}};
const RwUUID rwaUUIDSoundGetPriority       = {0x642C23D3, 0xC419, 0x4C51, {0x91, 0x57, 0x97, 0xBB, 0x31, 0x09, 0x99, 0x28}};
const RwUUID rwaUUIDSoundSetPriorityWeight = {0x7EE1AE7F, 0x04D7, 0x4034, {0x83, 0xD4, 0x0B, 0x58, 0xA2, 0x09, 0x69, 0x39}};
const RwUUID rwaUUIDSoundGetPriorityWeight = {0x29FBA217, 0x7B15, 0x49FE, {0x90, 0x5D, 0x9F, 0x09, 0x7C, 0x9B, 0x2D, 0x6A}};

// GLOBAL: 0x003C2CC8
static RwaInterfaceAttribute soundSetTable[] = {
    RWAINTERFACEROW(rwaUUIDSoundSetPriority, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDSoundSetPriorityWeight, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetUp, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetAt, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetMinDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetMaxDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetFrequency, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetVolume, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetPlaying, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceSetPlayPosition, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDVoiceSetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceSetWave, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDVoiceSetPan, rwaUUIDTypeSignedUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetSendLevel, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetOutput, rwaUUIDTypePointer),
};

// GLOBAL: 0x003C2E20
static RwaInterfaceAttribute soundGetTable[] = {
    RWAINTERFACEROW(rwaUUIDSoundGetPriority, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDSoundGetPriorityWeight, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetUp, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetAt, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetMinDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetMaxDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetFrequency, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetVolume, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetPlaying, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetPlayPosition, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDVoiceGetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetWave, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDVoiceGetPan, rwaUUIDTypeSignedUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetState, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetSendLevel, rwaUUIDTypeUnitReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetOutput, rwaUUIDTypePointer),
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
