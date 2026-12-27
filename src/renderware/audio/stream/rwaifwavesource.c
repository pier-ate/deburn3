/*
 * RenderWare Audio, streams: the interface of the nodes that play what they get.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwanode.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDWaveSourceInterface    = {0xC268C695, 0x7304, 0x4A27, {0xAA, 0xCB, 0xE9, 0xE5, 0x65, 0xDB, 0xF7, 0x18}};
const RwUUID rwaUUIDWaveSourceSetFrequency = {0xDA682182, 0x2FD2, 0x4790, {0xAA, 0xDB, 0xFE, 0x44, 0x7D, 0x63, 0x0B, 0xFD}};
const RwUUID rwaUUIDWaveSourceGetFrequency = {0x244944CE, 0x349B, 0x459B, {0xB6, 0xFB, 0xB4, 0xAD, 0x54, 0x3B, 0x7C, 0x16}};
const RwUUID rwaUUIDWaveSourceSetVolume    = {0x31B2E576, 0xCB7E, 0x4CF8, {0x82, 0x79, 0x83, 0x40, 0x9D, 0x09, 0x8E, 0x1E}};
const RwUUID rwaUUIDWaveSourceGetVolume    = {0xA18EB332, 0x0E78, 0x4933, {0x89, 0x35, 0x0C, 0x42, 0x7E, 0xF5, 0x12, 0xAC}};
const RwUUID rwaUUIDWaveSourceGetVoice     = {0x4AC6841F, 0x50A2, 0x461E, {0x82, 0xB7, 0xBF, 0xCC, 0x3F, 0x8B, 0xC8, 0xC9}};
const RwUUID rwaUUIDWaveSourceGetPosition  = {0x39644D20, 0x96DC, 0x4A73, {0xB2, 0x78, 0xC4, 0x46, 0xED, 0x5A, 0x07, 0xDC}};

// GLOBAL: 0x003C3370
static RwaInterfaceAttribute waveSourceSetTable[] = {
    RWAINTERFACEROW(rwaUUIDWaveSourceSetFrequency, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDWaveSourceSetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDNodeReset, rwaUUIDTypeBool),
};

// GLOBAL: 0x003C33D8
static RwaInterfaceAttribute waveSourceGetTable[] = {
    RWAINTERFACEROW(rwaUUIDWaveSourceGetFrequency, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDWaveSourceGetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDWaveSourceGetVoice, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDWaveSourceGetPosition, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041C9BC
static RwaInterface waveSourceInterface = {0};

// FUNCTION: 0x00209980
RwaInterface *_rwaWaveSourceInterfaceOpen(void)
{
    RWAINTERFACEOPEN(waveSourceInterface, rwaUUIDWaveSourceInterface, waveSourceSetTable, waveSourceGetTable);
}

// FUNCTION: 0x002099D0
RwBool _rwaWaveSourceInterfaceClose(void)
{
    return RwaInterfaceDestroy(&waveSourceInterface);
}
