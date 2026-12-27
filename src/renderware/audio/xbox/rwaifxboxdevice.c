/*
 * RenderWare Audio on the Xbox: the interface of the device, the general one (core/rwaifdevice.c) and what only the Xbox has.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDXboxDeviceInterface       = {0x1BF48BA5, 0xFBCF, 0x4E88, {0x96, 0xDF, 0x9F, 0x8B, 0xE5, 0x28, 0x68, 0x83}};
const RwUUID rwaUUIDXboxDeviceGetOutputLevels = {0x759A3402, 0xD24A, 0x4514, {0xBD, 0x32, 0x46, 0x2F, 0x0D, 0x31, 0x91, 0x80}};
const RwUUID rwaUUIDXboxDeviceSetEffectData   = {0x6BBE5F30, 0xF9BC, 0x4EB4, {0x96, 0x5F, 0xD4, 0xE9, 0x78, 0x49, 0x43, 0xFA}};
const RwUUID rwaUUIDXboxDeviceGetEffectData   = {0x27949C13, 0x94FC, 0x4FA6, {0xBC, 0xE4, 0x37, 0x48, 0x4E, 0x48, 0x51, 0x3E}};

// GLOBAL: 0x003C3DC8
static RwaInterfaceAttribute xboxDeviceSetTable[] = {
    RWAINTERFACEROW(rwaUUIDXboxDeviceSetEffectData, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDDeviceSetListener, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetReverb, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetSpeakers, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDDeviceSet5, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceSetSoundList, rwaUUIDTypePointer),
};

// GLOBAL: 0x003C3E58
static RwaInterfaceAttribute xboxDeviceGetTable[] = {
    RWAINTERFACEROW(rwaUUIDXboxDeviceGetOutputLevels, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDXboxDeviceGetEffectData, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceGetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDDeviceGetListener, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceGetReverb, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDDeviceGetSpeakers, rwaUUIDTypeInt32),
    RWAINTERFACEROW(rwaUUIDDeviceGetSoundList, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041CB80
static RwaInterface xboxDeviceInterface = {0};

// FUNCTION: 0x0020E450
RwaInterface *_rwaXboxDeviceInterfaceOpen(void)
{
    RWAINTERFACEOPEN(xboxDeviceInterface, rwaUUIDXboxDeviceInterface, xboxDeviceSetTable, xboxDeviceGetTable);
}

// FUNCTION: 0x0020E4A0
RwBool _rwaXboxDeviceInterfaceClose(void)
{
    return RwaInterfaceDestroy(&xboxDeviceInterface);
}
