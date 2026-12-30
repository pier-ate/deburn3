/*
 * RenderWare Audio, core: the interface of voices with a place in the world.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUID3DVoiceInterface    = {0x7EEDC799, 0xA006, 0x4FD8, {0x83, 0x06, 0x8A, 0x06, 0xFE, 0xF3, 0x0D, 0xDF}};
const RwUUID rwaUUIDVoiceSetPosition    = {0xBD6A60E0, 0xD5DF, 0x487B, {0x9F, 0xB3, 0x38, 0xC2, 0x37, 0x08, 0x73, 0xAB}};
const RwUUID rwaUUIDVoiceGetPosition    = {0xE91CBD42, 0x5DA6, 0x4B4B, {0x82, 0xB4, 0xC9, 0x2A, 0xE9, 0x5D, 0x84, 0xB0}};
const RwUUID rwaUUIDVoiceSetVelocity    = {0x536D681D, 0x33EB, 0x4B5E, {0xBC, 0x70, 0xA3, 0xD0, 0x55, 0x55, 0xF8, 0xBC}};
const RwUUID rwaUUIDVoiceGetVelocity    = {0xAE425C52, 0x9391, 0x4B3A, {0x95, 0x94, 0x7A, 0x41, 0xBB, 0x0F, 0xFC, 0x53}};
const RwUUID rwaUUIDVoiceSetListenerRelativePos          = {0xFF09BF10, 0x278C, 0x4810, {0x9C, 0xB7, 0x50, 0xE0, 0x26, 0x29, 0xEE, 0x84}};
const RwUUID rwaUUIDVoiceGetListenerRelativePos          = {0x79DE9C19, 0x4879, 0x4646, {0x9B, 0x2B, 0x03, 0x9C, 0x08, 0xC3, 0x4D, 0x85}};
const RwUUID rwaUUIDVoiceSetListenerRelativeVel          = {0xEAABCEC0, 0xA3A7, 0x4F5A, {0xB2, 0xF0, 0xAA, 0xCB, 0x83, 0x87, 0xC1, 0xC7}};
const RwUUID rwaUUIDVoiceGetListenerRelativeVel          = {0xB983CF09, 0x4DAB, 0x4A90, {0x8B, 0xDF, 0xC4, 0x1D, 0x9A, 0x6A, 0xF3, 0xBF}};
const RwUUID rwaUUIDVoiceSetMinDistance = {0x5C3558E8, 0x2E92, 0x41C7, {0xB0, 0x19, 0xF7, 0xED, 0xB5, 0x7A, 0x57, 0xEE}};
const RwUUID rwaUUIDVoiceGetMinDistance = {0xC2B67B25, 0xFEED, 0x4FD5, {0xAB, 0xB1, 0xF7, 0x32, 0x0B, 0x1B, 0xF9, 0x0E}};
const RwUUID rwaUUIDVoiceSetMaxDistance = {0x2D816BB6, 0x35E1, 0x46BD, {0x9C, 0xEC, 0x24, 0xE5, 0x3C, 0x28, 0x71, 0x03}};
const RwUUID rwaUUIDVoiceGetMaxDistance = {0x85BFC120, 0x6542, 0x40F9, {0xBD, 0x0C, 0xE0, 0x23, 0x62, 0xCF, 0xFB, 0x61}};

// GLOBAL: 0x003C1900
static RwaInterfaceAttribute voice3DSetTable[] = {
    RWAINTERFACEROW(rwaUUIDVoiceSetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetListenerRelativePos, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetListenerRelativeVel, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceSetMinDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetMaxDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetFrequency, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetPlaying, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceSetPlayPosition, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDVoiceSetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceSetWave, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDVoiceSetPan, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetSendLevel, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceSetMixLevels, rwaUUIDTypePointer),
};

// GLOBAL: 0x003C1A30
static RwaInterfaceAttribute voice3DGetTable[] = {
    RWAINTERFACEROW(rwaUUIDVoiceGetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetListenerRelativePos, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetListenerRelativeVel, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDVoiceGetMinDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetMaxDistance, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetFrequency, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetPlaying, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetPlayPosition, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDVoiceGetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetWave, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDVoiceGetPan, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGet2D, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDVoiceGetSendLevel, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDVoiceGetMixLevels, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041B8E4
static RwaInterface voice3DInterface = {0};

// FUNCTION: 0x001FC810
RwaInterface *_rwa3DVoiceInterfaceOpen(void)
{
    RWAINTERFACEOPEN(voice3DInterface, rwaUUID3DVoiceInterface, voice3DSetTable, voice3DGetTable);
}

// FUNCTION: 0x001FC860
RwBool _rwa3DVoiceInterfaceClose(void)
{
    return RwaInterfaceDestroy(&voice3DInterface);
}
