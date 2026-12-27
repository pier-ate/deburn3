/*
 * RenderWare Audio, core: the interface of the sound hardware's listener.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwalistener.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDPhysListenerInterface   = {0x09D1A6D5, 0x3810, 0x4D0D, {0xAC, 0xAC, 0x9B, 0x0A, 0x5A, 0x92, 0xA8, 0xA1}};
const RwUUID rwaUUIDPhysListenerSetPosition = {0x4AF771E8, 0xD1B9, 0x4E3A, {0x95, 0xFB, 0x87, 0x26, 0x6C, 0x61, 0x50, 0xCD}};
const RwUUID rwaUUIDPhysListenerGetPosition = {0xD407C0B4, 0x1784, 0x4F55, {0x8D, 0xBD, 0x71, 0xCC, 0x84, 0x2F, 0xDD, 0x53}};
const RwUUID rwaUUIDPhysListenerSetVelocity = {0x79A9835C, 0x8D5D, 0x47A3, {0x98, 0x3C, 0xEE, 0x09, 0xDA, 0x38, 0xC2, 0x75}};
const RwUUID rwaUUIDPhysListenerGetVelocity = {0xC60F2888, 0x94B8, 0x43EC, {0xAD, 0x99, 0x46, 0x22, 0x49, 0x58, 0xA1, 0xB6}};
const RwUUID rwaUUIDPhysListenerSetMatrix   = {0xDD5CF3F9, 0x9DD5, 0x48E9, {0x88, 0x0D, 0x07, 0xB2, 0xC9, 0xC5, 0xD0, 0x57}};
const RwUUID rwaUUIDPhysListenerGetMatrix   = {0x5B2E5671, 0x1DA3, 0x4E66, {0xA1, 0xF5, 0x36, 0xD9, 0x30, 0x1E, 0x60, 0x61}};
const RwUUID rwaUUIDPhysListenerSetUp       = {0xD5F11407, 0x4E7E, 0x4322, {0xBB, 0x17, 0x40, 0x37, 0xFB, 0xC1, 0x74, 0x3B}};
const RwUUID rwaUUIDPhysListenerGetUp       = {0x023AF853, 0xC395, 0x45B6, {0xB3, 0x6A, 0xC9, 0xF7, 0xBE, 0xFA, 0xAF, 0x77}};
const RwUUID rwaUUIDPhysListenerSetAt       = {0x01F7B058, 0x04A0, 0x4201, {0x9A, 0xB5, 0x1E, 0xED, 0x6D, 0x48, 0x3E, 0x3E}};
const RwUUID rwaUUIDPhysListenerGetAt       = {0x8076E921, 0x8060, 0x45BC, {0x8D, 0xE6, 0x45, 0x48, 0xFF, 0xFB, 0x39, 0x2B}};
const RwUUID rwaUUIDPhysListenerGetRight    = {0x531112B2, 0x5F0A, 0x4D0B, {0xB6, 0xC5, 0x61, 0x12, 0xFA, 0x26, 0xAC, 0x00}};
const RwUUID rwaUUIDPhysListenerSetDopplerFactor = {0x4EDAB42F, 0xCCF5, 0x4539, {0x95, 0xCD, 0x54, 0x7E, 0x13, 0x24, 0x12, 0xBE}};
const RwUUID rwaUUIDPhysListenerGetDopplerFactor = {0xAC3ACD41, 0xDD01, 0x4F82, {0xA9, 0xEF, 0x10, 0xA8, 0xE2, 0x32, 0x99, 0x5D}};
const RwUUID rwaUUIDPhysListenerSetDistanceFactor = {0xFE2F807F, 0x3DAF, 0x4A90, {0x85, 0xA3, 0x36, 0x4D, 0x7D, 0x00, 0xDC, 0x4C}};
const RwUUID rwaUUIDPhysListenerGetDistanceFactor = {0xA2CF6B85, 0xF92C, 0x4180, {0x88, 0x64, 0xBB, 0x4B, 0x23, 0xC5, 0x0F, 0x65}};
const RwUUID rwaUUIDPhysListenerSetRolloffFactor = {0x57674FA8, 0x6D69, 0x4333, {0xBA, 0x2B, 0xF5, 0xCF, 0x9E, 0x5E, 0x54, 0x8F}};
const RwUUID rwaUUIDPhysListenerGetRolloffFactor = {0xFA669EFC, 0xEFD0, 0x459F, {0x86, 0x6B, 0xEF, 0x8C, 0xAA, 0xCA, 0xD6, 0xD3}};

// GLOBAL: 0x003C2720
static RwaInterfaceAttribute physListenerSetTable[] = {
    RWAINTERFACEROW(rwaUUIDPhysListenerSetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetMatrix, rwaUUIDTypeMatrix),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetUp, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetAt, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetDopplerFactor, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetDistanceFactor, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDPhysListenerSetRolloffFactor, rwaUUIDTypeReal),
};

// GLOBAL: 0x003C27C0
static RwaInterfaceAttribute physListenerGetTable[] = {
    RWAINTERFACEROW(rwaUUIDPhysListenerGetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetMatrix, rwaUUIDTypeMatrix),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetUp, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetAt, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetRight, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetDopplerFactor, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetDistanceFactor, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDPhysListenerGetRolloffFactor, rwaUUIDTypeReal),
};

// GLOBAL: 0x0041C5F8
static RwaInterface physListenerInterface = {0};

// FUNCTION: 0x001FFF80
RwaInterface *_rwaPhysListenerInterfaceOpen(void)
{
    RWAINTERFACEOPEN(physListenerInterface, rwaUUIDPhysListenerInterface, physListenerSetTable, physListenerGetTable);
}

// FUNCTION: 0x001FFFD0
RwBool _rwaPhysListenerInterfaceClose(void)
{
    return RwaInterfaceDestroy(&physListenerInterface);
}
