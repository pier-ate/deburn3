/*
 * RenderWare Audio, core: the interface of listeners.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwalistener.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDListenerInterface   = {0xEB30318B, 0x837F, 0x40C8, {0x9C, 0x7E, 0x1D, 0xC7, 0x91, 0xC9, 0xE3, 0x36}};
const RwUUID rwaUUIDListenerSetPosition = {0xDE5B180C, 0x3097, 0x4CA5, {0x9F, 0x1F, 0x6B, 0x6A, 0xC8, 0x59, 0xD4, 0xF9}};
const RwUUID rwaUUIDListenerGetPosition = {0x542243AB, 0x8EA9, 0x4B40, {0x9A, 0xC3, 0xFE, 0xAA, 0xBC, 0x7B, 0x97, 0x99}};
const RwUUID rwaUUIDListenerSetVelocity = {0x87C067D7, 0x79D3, 0x4407, {0xA6, 0xB6, 0xDC, 0x56, 0x25, 0x2A, 0xA4, 0x53}};
const RwUUID rwaUUIDListenerGetVelocity = {0x7C6ACAD6, 0x840B, 0x46DE, {0x83, 0xF9, 0xD6, 0xEE, 0xE6, 0xB6, 0x9E, 0x7D}};
const RwUUID rwaUUIDListenerSetMatrix   = {0x4B89216E, 0x7388, 0x445A, {0xA0, 0x75, 0xBE, 0x2F, 0x20, 0x7E, 0xA4, 0x3D}};
const RwUUID rwaUUIDListenerGetMatrix   = {0x4F6FC2E0, 0xB848, 0x47CE, {0x8E, 0xF6, 0x52, 0xA0, 0xC5, 0x66, 0xBB, 0x8F}};
const RwUUID rwaUUIDListenerSetUp       = {0x20DD46DB, 0xBF20, 0x4507, {0x80, 0x7E, 0x82, 0xF2, 0x45, 0x6F, 0x92, 0x9A}};
const RwUUID rwaUUIDListenerGetUp       = {0xDC05DBF3, 0x0B09, 0x4C2F, {0x8E, 0xB1, 0x8B, 0xC6, 0x28, 0x9E, 0x4E, 0x86}};
const RwUUID rwaUUIDListenerSetAt       = {0xD46052E5, 0x90D6, 0x45AA, {0x89, 0x12, 0x28, 0xFB, 0x0C, 0xC8, 0x8C, 0xFB}};
const RwUUID rwaUUIDListenerGetAt       = {0x4A3DE496, 0xC5AF, 0x4169, {0xA4, 0x71, 0x15, 0x90, 0x3D, 0x96, 0x54, 0x51}};
const RwUUID rwaUUIDListenerGetRight    = {0xF5C1F83F, 0xEF5F, 0x4B17, {0xAE, 0x41, 0x84, 0xC1, 0xC4, 0x0B, 0x3F, 0x64}};

// GLOBAL: 0x003C2640
static RwaInterfaceAttribute listenerSetTable[] = {
    RWAINTERFACEROW(rwaUUIDListenerSetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerSetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerSetMatrix, rwaUUIDTypeMatrix),
    RWAINTERFACEROW(rwaUUIDListenerSetUp, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerSetAt, rwaUUIDTypeV3d),
};

// GLOBAL: 0x003C26A8
static RwaInterfaceAttribute listenerGetTable[] = {
    RWAINTERFACEROW(rwaUUIDListenerGetPosition, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerGetVelocity, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerGetMatrix, rwaUUIDTypeMatrix),
    RWAINTERFACEROW(rwaUUIDListenerGetUp, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerGetAt, rwaUUIDTypeV3d),
    RWAINTERFACEROW(rwaUUIDListenerGetRight, rwaUUIDTypeV3d),
};

// GLOBAL: 0x0041C5D0
static RwaInterface listenerInterface = {0};

// FUNCTION: 0x001FFF20
RwaInterface *_rwaListenerInterfaceOpen(void)
{
    RWAINTERFACEOPEN(listenerInterface, rwaUUIDListenerInterface, listenerSetTable, listenerGetTable);
}

// FUNCTION: 0x001FFF70
RwBool _rwaListenerInterfaceClose(void)
{
    return RwaInterfaceDestroy(&listenerInterface);
}
