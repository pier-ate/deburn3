/*
 * RenderWare Audio, streams: the interface of streams.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDStreamInterface         = {0x8C852CAD, 0x64A1, 0x479A, {0xB4, 0x45, 0x5E, 0xBB, 0x6D, 0x57, 0xCB, 0x27}};
const RwUUID rwaUUIDStreamSetPosition       = {0xD977492F, 0x88AC, 0x4433, {0xB8, 0x74, 0xBC, 0x76, 0xD6, 0x1E, 0x67, 0x21}};
const RwUUID rwaUUIDStreamGetPosition       = {0x48745DC3, 0x084D, 0x4D52, {0xA2, 0xB8, 0xAE, 0xA5, 0xEF, 0x2E, 0xDB, 0x3A}};
const RwUUID rwaUUIDStreamSetLooped         = {0x862C4BC4, 0x14B7, 0x406A, {0xA2, 0x18, 0xDC, 0x97, 0xF6, 0x12, 0x27, 0x98}};
const RwUUID rwaUUIDStreamOpen              = {0xF28A8B56, 0x8737, 0x4E25, {0x84, 0xDF, 0xCA, 0x3E, 0x5D, 0x93, 0x62, 0x7B}};
const RwUUID rwaUUIDStreamSetPlayState      = {0x761C441C, 0x1D76, 0x4AC7, {0xBB, 0x69, 0xE1, 0x9A, 0x24, 0x8A, 0xE7, 0x5D}};
const RwUUID rwaUUIDStreamGetState          = {0x59B3E5B6, 0xD217, 0x47FA, {0x89, 0xCD, 0x9A, 0xEE, 0xAF, 0x21, 0xB9, 0xCE}};
const RwUUID rwaUUIDStreamGetSourceState    = {0x3EAA3E29, 0x043D, 0x4DA5, {0xAE, 0xD8, 0xEE, 0xB4, 0xE2, 0xE2, 0x2C, 0x4B}};
const RwUUID rwaUUIDStreamGetVoiceState     = {0x37BADCD3, 0x686E, 0x4F95, {0xB4, 0xF9, 0x7D, 0x91, 0xCC, 0x00, 0xBD, 0x80}};
const RwUUID rwaUUIDStreamSetSubstreamVolume = {0x7B342036, 0x070E, 0x4FA5, {0x98, 0xB5, 0xC5, 0xD4, 0x0D, 0x65, 0xC3, 0xC1}};
const RwUUID rwaUUIDStreamGetSubstreamVolume = {0xA36818E9, 0xC1E1, 0x4C12, {0xB5, 0x91, 0xB6, 0x3B, 0x24, 0xBA, 0xCA, 0x0F}};
const RwUUID rwaUUIDStreamSetVolume         = {0x4F03DA53, 0x7F08, 0x4644, {0x84,0xE5, 0x44, 0x23, 0xDA, 0xCE, 0x2D, 0x1B}};
const RwUUID rwaUUIDStreamGetVolume         = {0x205A79BC, 0x1BEA, 0x4573, {0xA8, 0xA3, 0x68, 0x8D, 0xF7, 0x33, 0x45, 0x03}};
const RwUUID rwaUUIDStreamGetNumSegments    ={0xD6C75799, 0x880A, 0x4D14, {0xB5, 0x5A, 0xDB, 0xE5, 0x26, 0x8B, 0xAC, 0x8F}};
const RwUUID rwaUUIDStreamGetSegmentInfo    = {0x31BEED52, 0xBE26, 0x44ED, {0x83, 0x71, 0x62, 0x01, 0xE7, 0x02, 0xA6, 0x6E}};
const RwUUID rwaUUIDStreamGetSubstreamInfo  = {0xF578249D, 0xD7C8, 0x488C, {0x8A, 0xB7, 0xBC, 0x51, 0xAC, 0x40, 0x0E, 0xD3}};
const RwUUID rwaUUIDStreamGetVoice          = {0xCB679B43, 0x1487, 0x458D, {0x8D, 0x13, 0x29, 0xDE, 0x4D, 0x15, 0xCF, 0x34}};

// GLOBAL: 0x003C2878
static RwaInterfaceAttribute streamSetTable[] = {
    RWAINTERFACEROW(rwaUUIDStreamSetPosition, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamSetLooped, rwaUUIDTypeBool),
    RWAINTERFACEROW(rwaUUIDStreamOpen, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamSetPlayState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDStreamSetSubstreamVolume, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamSetVolume, rwaUUIDTypeReal),
};

// GLOBAL: 0x003C28F0
static RwaInterfaceAttribute streamGetTable[] = {
    RWAINTERFACEROW(rwaUUIDStreamGetPosition, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamGetState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDStreamGetSourceState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDStreamGetVoiceState, rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDStreamGetSubstreamVolume, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamGetVolume, rwaUUIDTypeReal),
    RWAINTERFACEROW(rwaUUIDStreamGetNumSegments,rwaUUIDTypeUInt32),
    RWAINTERFACEROW(rwaUUIDStreamGetSegmentInfo, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamGetSubstreamInfo, rwaUUIDTypePointer),
    RWAINTERFACEROW(rwaUUIDStreamGetVoice, rwaUUIDTypePointer),
};

// GLOBAL: 0x0041C620
static RwaInterface streamInterface = {0};

// FUNCTION: 0x00200170
RwaInterface *_rwaStreamInterfaceOpen(void)
{
    RWAINTERFACEOPEN(streamInterface, rwaUUIDStreamInterface, streamSetTable, streamGetTable);
}

// FUNCTION: 0x002001C0
RwBool _rwaStreamInterfaceClose(void)
{
    return RwaInterfaceDestroy(&streamInterface);
}
