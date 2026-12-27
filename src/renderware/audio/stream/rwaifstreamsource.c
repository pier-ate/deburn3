/*
 * RenderWare Audio, streams: the interface of the nodes that read a stream file.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwanode.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDStreamSourceInterface   = {0x2D2C990F, 0x083A, 0x4F3B, {0xA2, 0xE8, 0x05, 0xD3, 0xF3, 0x00, 0x82, 0x06}};
const RwUUID rwaUUIDStreamSourceSetPosition = {0x3D23255E, 0x2D66, 0x441F, {0xBC, 0x4C, 0x54, 0x16, 0x85, 0x49, 0x9A, 0x58}};
const RwUUID rwaUUIDStreamSourceGetPosition = {0x441D82F5, 0x86CA, 0x485D, {0x84, 0xA6, 0xEB, 0x57, 0xCA, 0xD6, 0x4B, 0x9B}};
const RwUUID rwaUUIDStreamSourceSetLooped   = {0x7C839741, 0x3391, 0x41CE, {0xAB, 0x84, 0x02, 0x7D, 0xC9, 0x6D, 0x52, 0xD0}};
const RwUUID rwaUUIDStreamSourceGetLooped   = {0x822E06F1, 0xE5B2, 0x4C3E, {0xAD, 0x4C, 0x9C, 0x79, 0xA6, 0xC6, 0x93, 0x9F}};
const RwUUID rwaUUIDStreamSourceGetHeader   = {0x4312D242, 0x793A, 0x4B79, {0x98, 0xCE, 0xD0, 0xA8, 0x1D, 0x64, 0x40, 0x29}};

// GLOBAL: 0x003C3108
static RwaInterfaceAttribute streamSourceSetTable[] = {
    RWAINTERFACEROW(rwaUUIDStreamSourceSetPosition, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamSourceSetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDNodeReset, rwaUUIDTypeBool),
};

// GLOBAL: 0x003C3170
static RwaInterfaceAttribute streamSourceGetTable[] = {
    RWAINTERFACEROW(rwaUUIDStreamSourceGetPosition, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamSourceGetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDStreamSourceGetHeader, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041C8EC
static RwaInterface streamSourceInterface = {0};

// FUNCTION: 0x00208EA0
RwaInterface *_rwaStreamSourceInterfaceOpen(void)
{
    RWAINTERFACEOPEN(streamSourceInterface, rwaUUIDStreamSourceInterface, streamSourceSetTable, streamSourceGetTable);
}

// FUNCTION: 0x00208EF0
RwBool _rwaStreamSourceInterfaceClose(void)
{
    return RwaInterfaceDestroy(&streamSourceInterface);
}
