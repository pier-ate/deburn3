/*
 * RenderWare Audio, core: the interface of devices.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDDeviceInterface        = {0x03C7994D, 0xF302, 0x414F, {0xB3, 0x6A, 0x74, 0xE3, 0x51, 0x43, 0x01, 0xEB}};
const RwUUID rwaUUIDDeviceSetVolume        = {0xD54AC4A0, 0x5D8F, 0x4D3B, {0x90, 0x1E, 0x02, 0x1E, 0x8F, 0x5D, 0x05, 0x76}};
const RwUUID rwaUUIDDeviceGetVolume        = {0x0DA9CCD8, 0xB5A3, 0x4323, {0x91, 0x7E, 0x27, 0xA0, 0x2C, 0xD4, 0x2D, 0x07}};
const RwUUID rwaUUIDDeviceSetListener      = {0xE26C926F, 0x7D39, 0x4A83, {0x83, 0x0B, 0x74, 0x57, 0xF3, 0x11, 0x3D, 0x8B}};
const RwUUID rwaUUIDDeviceGetListener      = {0x84448C49, 0x55E3, 0x44D5, {0x8C, 0xE8, 0x66, 0xFE, 0xFE, 0x43, 0x29, 0xBC}};
const RwUUID rwaUUIDDeviceSetReverb = {0x955A46C4, 0x6D1C, 0x436D, {0xAE, 0x39, 0x24, 0xD5, 0xE3, 0x97, 0xF3, 0xD9}};
const RwUUID rwaUUIDDeviceGetReverb = {0x64D0BEC0, 0x622C, 0x4FCA, {0x98, 0x62, 0x68, 0x2C, 0x9E, 0x38, 0x9D, 0x55}};
const RwUUID rwaUUIDDeviceSetSpeakers      = {0x1E0342F6, 0x6F95, 0x438D, {0x8F, 0xCF, 0x1A, 0x80, 0xAD, 0x59, 0x56, 0xC8}};
const RwUUID rwaUUIDDeviceGetSpeakers      = {0x99983CAB, 0x6F41, 0x475F, {0xAD, 0x4F, 0x82, 0xF5, 0x2C, 0xD1, 0x1A, 0xF1}};
const RwUUID rwaUUIDDeviceSet4             = {0xEC1C3CF8, 0x7410, 0x4865, {0x8E, 0x3A, 0xC6, 0x1B, 0xC3, 0xB9, 0xE8, 0xA4}};
const RwUUID rwaUUIDDeviceSetVoices        = {0xFC94F894, 0x672F, 0x4DB2, {0xA4, 0xB2, 0xBA, 0x8B, 0xE9, 0x5C, 0xAB, 0x59}};
const RwUUID rwaUUIDDeviceGetFreeVoice     = {0x81F44747, 0xB3F3, 0x438F, {0x94, 0xE4, 0x7B, 0x90, 0x20, 0x23, 0x94, 0xD4}};

/* The rows are in the order of RwaDeviceSetSlot and RwaDeviceGetSlot (rwasound.h). What Set4 is for is not known. */
// GLOBAL: 0x003C1CF0
static RwaInterfaceAttribute deviceSetTable[] = {
    RWAINTERFACEROW(rwaUUIDDeviceSetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDDeviceSetListener, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetReverb, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetSpeakers, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDDeviceSet4, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetVoices, rwaUUIDTypePointer),
};

// GLOBAL: 0x003C1D68
static RwaInterfaceAttribute deviceGetTable[] = {
    RWAINTERFACEROW(rwaUUIDDeviceGetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDDeviceGetListener, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceGetReverb, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceGetSpeakers, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDDeviceGetFreeVoice, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041B934
static RwaInterface deviceInterface = {0};

// FUNCTION: 0x001FC8D0
RwaInterface *_rwaDeviceInterfaceOpen(void)
{
    RWAINTERFACEOPEN(deviceInterface, rwaUUIDDeviceInterface, deviceSetTable, deviceGetTable);
}

// FUNCTION: 0x001FC920
RwBool _rwaDeviceInterfaceClose(void)
{
    return RwaInterfaceDestroy(&deviceInterface);
}
