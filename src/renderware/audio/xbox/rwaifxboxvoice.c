/*
 * RenderWare Audio on the Xbox: the interface of the voice, the 3D voice's (core/rwaif3dvoice.c) and what only the Xbox has.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDXboxVoiceInterface                = {0x00406623, 0x4E5A, 0x4628, {0x9D, 0xBB, 0xCB, 0x40, 0xA9, 0xF3, 0x47, 0xE6}};
const RwUUID rwaUUIDXboxVoiceSetConeOrientation       = {0x6082F0C5, 0xD164, 0x45AF, {0xBE, 0xA6, 0xD6, 0x88, 0x39, 0x19, 0xEC, 0x12}};
const RwUUID rwaUUIDXboxVoiceGetConeOrientation       = {0xE90F70E8, 0x93C0, 0x47E9, {0xAD, 0xD4, 0x91, 0x28, 0x39, 0xEA, 0x11, 0x1C}};
const RwUUID rwaUUIDXboxVoiceSetBufferConeOrientation = {0x1D01D485, 0x8255, 0x49FA, {0xB9, 0xA9, 0xD0, 0x95, 0xBB, 0x55, 0xBF, 0x9D}};
const RwUUID rwaUUIDXboxVoiceGetBufferConeOrientation = {0x6FC629A7, 0x7E94, 0x4FE3, {0xA7, 0x41, 0xC0, 0x1C, 0x54, 0xA9, 0x2C, 0x28}};
const RwUUID rwaUUIDXboxVoiceSetInsideConeAngle       = {0xA887CABB, 0x2170, 0x4E6A, {0x80, 0xF0, 0xBC, 0xEF, 0xED, 0xC4, 0x2C, 0x09}};
const RwUUID rwaUUIDXboxVoiceGetInsideConeAngle       = {0x568C391F, 0xC36A, 0x4E7A, {0xA4, 0x27, 0xE4, 0xD5, 0x9C, 0x0B, 0x11, 0x6F}};
const RwUUID rwaUUIDXboxVoiceSetOutsideConeAngle      = {0xC54F225D, 0x81F8, 0x46D1, {0xA9, 0x2C, 0xFB, 0xC4, 0x69, 0x9C, 0xF4, 0x12}};
const RwUUID rwaUUIDXboxVoiceGetOutsideConeAngle      = {0x9F2E7BF0, 0x6825, 0x4BC9, {0xA9, 0x70, 0x2D, 0xB7, 0x92, 0x56, 0x4C, 0x1F}};
const RwUUID rwaUUIDXboxVoiceSetConeOutsideVolume     = {0x7D02D683, 0xA0F0, 0x4802, {0x93, 0xB0, 0xC8, 0x2D, 0x1C, 0xEF, 0x36, 0xCF}};
const RwUUID rwaUUIDXboxVoiceGetConeOutsideVolume     = {0x3A7C6A45, 0x5F91, 0x4A4C, {0xA7, 0xC9, 0x21, 0x8B, 0x0D, 0x31, 0x16, 0xB3}};
const RwUUID rwaUUIDXboxVoiceSetDirect                = {0xDFF3A831, 0x6779, 0x446B, {0xAF, 0xC3, 0x37, 0xDE, 0x7B, 0xF2, 0x5E, 0xF1}};
const RwUUID rwaUUIDXboxVoiceGetDirect                = {0xCA9E5D01, 0x6340, 0x4AD7, {0xA7, 0xC0, 0x43, 0xF1, 0x89, 0x78, 0xDE, 0xCF}};
const RwUUID rwaUUIDXboxVoiceSetObstructionHF         = {0xD092573B, 0x37EE, 0x40C9, {0x9C, 0xE7, 0xC5, 0x78, 0x87, 0x52, 0xB1, 0xF1}};
const RwUUID rwaUUIDXboxVoiceGetObstructionHF         = {0xE3F79649, 0x158B, 0x4E48, {0xA4, 0xCF, 0xF8, 0x46, 0x1A, 0xE3, 0xC8, 0x0C}};
const RwUUID rwaUUIDXboxVoiceSetObstructionLFRatio    = {0x2CCC9D93, 0xDC1A, 0x4746, {0xB5, 0x8C, 0xEF, 0x2A, 0xE3, 0xB5, 0xE1, 0x3A}};
const RwUUID rwaUUIDXboxVoiceGetObstructionLFRatio    = {0x287A947F, 0x38A2, 0x4BC2, {0x95, 0xA0, 0x7F, 0x34, 0x93, 0x5B, 0xA0, 0x06}};
const RwUUID rwaUUIDXboxVoiceSetOcclusionHF           = {0x89EEDEC4, 0x9327, 0x4833, {0xB6, 0xE6, 0xAD, 0x75, 0x02, 0x4A, 0x81, 0x51}};
const RwUUID rwaUUIDXboxVoiceGetOcclusionHF           = {0x65DE5192, 0xBB67, 0x471A, {0xA1, 0x84, 0x85, 0x8A, 0x6B, 0xF7, 0x77, 0x73}};
const RwUUID rwaUUIDXboxVoiceSetOcclusionLFRatio      = {0x60FD3A43, 0x5108, 0x474E, {0x9D, 0xD2, 0x40, 0xF2, 0xC4, 0x7A, 0xD2, 0xA7}};
const RwUUID rwaUUIDXboxVoiceGetOcclusionLFRatio      = {0xC40C719F, 0x99CC, 0x4D6F, {0xAC, 0x7A, 0x6E, 0x4A, 0x5C, 0xB5, 0xB3, 0x82}};
const RwUUID rwaUUIDXboxVoiceSetReverb                = {0x59E65635, 0x5BD7, 0x40ED, {0x9E, 0x91, 0xC3, 0xC4, 0xAB, 0xEB, 0x51, 0xAA}};
const RwUUID rwaUUIDXboxVoiceGetReverb                = {0x3C9014FF, 0x0722, 0x4E32, {0x83, 0x69, 0x03, 0x62, 0x80, 0x4F, 0x18, 0xF4}};

// GLOBAL: 0x003C3FF8
static RwaInterfaceAttribute xboxVoiceSetTable[] = {
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetConeOrientation, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetBufferConeOrientation, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetInsideConeAngle, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetOutsideConeAngle, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetConeOutsideVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetDirect, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetObstructionHF, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetObstructionLFRatio, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetOcclusionHF, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetOcclusionLFRatio, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDXboxVoiceSetReverb, rwaUUIDTypePointer),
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

// GLOBAL: 0x003C4200
static RwaInterfaceAttribute xboxVoiceGetTable[] = {
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetConeOrientation, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetBufferConeOrientation, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetInsideConeAngle, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetOutsideConeAngle, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetConeOutsideVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetDirect, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetObstructionHF, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetObstructionLFRatio, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetOcclusionHF, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetOcclusionLFRatio, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDXboxVoiceGetReverb, rwaUUIDTypePointer),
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

// GLOBAL: 0x0041CC54
static RwaInterface xboxVoiceInterface = {0};

// FUNCTION: 0x0020F950
RwaInterface *_rwaXboxVoiceInterfaceOpen(void)
{
    RWAINTERFACEOPEN(xboxVoiceInterface, rwaUUIDXboxVoiceInterface, xboxVoiceSetTable, xboxVoiceGetTable);
}

// FUNCTION: 0x0020F9A0
RwBool _rwaXboxVoiceInterfaceClose(void)
{
    return RwaInterfaceDestroy(&xboxVoiceInterface);
}
