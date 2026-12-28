/*
 * RenderWare Audio, streams: the interface that all nodes of a stream's graph have (wave source, fan-out, stream sources).
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwaobject.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDNodeInterface = {0x9347B0DD, 0xF26E, 0x40BA, {0x87, 0x8B, 0x7E, 0xCD, 0x63, 0xA0, 0x30, 0x9D}};
const RwUUID rwaUUIDNodeSetState  = {0x529307C9, 0xFF22, 0x4BBE, {0xB0, 0x92, 0x2E, 0x8C, 0x10, 0x7A, 0x91, 0x57}};
const RwUUID rwaUUIDNodeSetOutput = {0xA35774AE, 0x4D48, 0x4594, {0xA5, 0x6D, 0xA7, 0xDE, 0xA9, 0xB7, 0xEE, 0x49}};
const RwUUID rwaUUIDNodeGetState  = {0xE7AB3C4D, 0x4F7E, 0x402C, {0xAB, 0xC4, 0x56, 0x25, 0x9B, 0x74, 0x43, 0x83}};
const RwUUID rwaUUIDNodeGetOutput = {0x8D164F4B, 0xD7C8, 0x48FB, {0x9E, 0x71, 0x80, 0xFD, 0xD8, 0xDE, 0xE9, 0x07}};
const RwUUID rwaUUIDNodeReset     = {0x75979B67, 0xBD1C, 0x4DC4, {0xBF, 0x4F, 0xBD, 0x00, 0x8A, 0xFB, 0xD1, 0xAB}};

// GLOBAL: 0x003C3450
static RwaInterfaceAttribute nodeSetTable[] = {
    RWAINTERFACEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDNodeReset, rwaUUIDTypeBool),
};

// GLOBAL: 0x003C348C
static RwaInterfaceAttribute nodeGetTable[] = {
    RWAINTERFACEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041C9E4
static RwaInterface nodeInterface = {0};

// FUNCTION: 0x002099E0
RwaInterface *_rwaNodeInterfaceOpen(void)
{
    RWAINTERFACEOPEN(nodeInterface, rwaUUIDNodeInterface, nodeSetTable, nodeGetTable);
}

// FUNCTION: 0x00209A30
RwBool _rwaNodeInterfaceClose(void)
{
    return RwaInterfaceDestroy(&nodeInterface);
}
