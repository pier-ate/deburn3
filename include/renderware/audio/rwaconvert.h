/*
 * RenderWare Audio: conversion of sample data between wave formats.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWACONVERT_H
#define RENDERWARE_AUDIO_RWACONVERT_H

#include "renderware/audio/rwawave.h"

/* ---- the formats that converters and wave classes name (convert/rwaconvert.c) ------------------------------------------------------ */

// GLOBAL: 0x0036E3AC
extern const RwaWaveFormatRange rwaFormatsUInt8Mono;
// GLOBAL: 0x0036E3C0
extern const RwaWaveFormatRange rwaFormatsInt8Mono;
// GLOBAL: 0x0036E3D4
extern const RwaWaveFormatRange rwaFormatsUInt8Stereo;
// GLOBAL: 0x0036E3E8
extern const RwaWaveFormatRange rwaFormatsInt8Stereo;
// GLOBAL: 0x0036E3FC
extern const RwaWaveFormatRange rwaFormatsUInt16Mono;
// GLOBAL: 0x0036E410
extern const RwaWaveFormatRange rwaFormatsInt16Mono;
// GLOBAL: 0x0036E424
extern const RwaWaveFormatRange rwaFormatsUInt16Stereo;
// GLOBAL: 0x0036E438
extern const RwaWaveFormatRange rwaFormatsInt16Stereo;
// GLOBAL: 0x0036E44C
extern const RwaWaveFormatRange rwaFormatsInt16Quad;
// GLOBAL: 0x0036E460
extern const RwaWaveFormatRange rwaFormatsInt16Six;
// GLOBAL: 0x0036E474
extern const RwaWaveFormatRange rwaFormatsFloatMono;
// GLOBAL: 0x0036E488
extern const RwaWaveFormatRange rwaFormatsVAGMono;
// GLOBAL: 0x0036E49C
extern const RwaWaveFormatRange rwaFormatsVAGStereo;
// GLOBAL: 0x0036E4B0
extern const RwaWaveFormatRange rwaFormatsXboxADPCMMono;
// GLOBAL: 0x0036E4C4
extern const RwaWaveFormatRange rwaFormatsXboxADPCMStereo;
// GLOBAL: 0x0036E4D8
extern const RwaWaveFormatRange rwaFormatsXboxADPCMQuad;
// GLOBAL: 0x0036E4EC
extern const RwaWaveFormatRange rwaFormatsXboxADPCMSix;
// GLOBAL: 0x0036E500
extern const RwaWaveFormatRange rwaFormatsAC3;
// GLOBAL: 0x0036E514
extern const RwaWaveFormatRange rwaFormatsGameCubeADPCMMono;
// GLOBAL: 0x0036E528
extern const RwaWaveFormatRange rwaFormatsGameCubeADPCMStereo;
// GLOBAL: 0x0036E53C
extern const RwaWaveFormatRange rwaFormatsMP3Mono;
// GLOBAL: 0x0036E550
extern const RwaWaveFormatRange rwaFormatsMP3Stereo;
// GLOBAL: 0x0036E564
extern const RwaWaveFormatRange rwaFormatsAC3Six;
// GLOBAL: 0x0036E578
extern const RwaWaveFormatRange rwaFormatsWMAMono;
// GLOBAL: 0x0036E58C
extern const RwaWaveFormatRange rwaFormatsWMAStereo;
// GLOBAL: 0x0036E5A0
extern const RwaWaveFormatRange rwaFormatsIMAADPCMMono;
// GLOBAL: 0x0036E5B4
extern const RwaWaveFormatRange rwaFormatsIMAADPCMStereo;

/* ---- converters -------------------------------------------------------------------------------------------------------------------- */

/* Converts data (format->dataSize bytes in all) from position to its end into target. Returns the bytes of the whole result; ConvertIMA, and
   ConvertSampleRate when it does not change the rate or has no targetData, leave out those in front of position. The game only converts from
   position 0. *targetPosition (may be NULL) gets the place of position in the result. Without targetData only the two numbers are computed. */
typedef RwUInt32 (*RwaConvertFn)(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                 RwUInt32 *targetPosition);

typedef struct RwaConverterInfo {
    const RwaWaveFormatRange *from;     /* +0x00 */
    const RwaWaveFormatRange *to;       /* +0x04 */
    RwUInt8                   flags;    /* +0x08, rwaCONVERTERFLAG* */
    RwUInt8                   pad09[3]; /* +0x09 */
} RwaConverterInfo;                     /* 0x0C */
#define rwaCONVERTERFLAGRESAMPLES 1     /* changes the sample rate too */

typedef struct RwaConverter {
    const RwaConverterInfo *info;       /* +0x00 */
    RwaConvertFn            convert;    /* +0x04 */
} RwaConverter;                         /* 0x08 */

/* the converters that lead from one format to another; the number of them, 0 = there is no way. steps and work have maxSteps entries. It
   calls itself with the way so far in work, its length, and the shortest length found (-1 = none). These inner calls count one step less than
   the way has: they return the index of its last step. */
// EXTERN: 0x00204720
RwUInt32 _rwaConvertFindSteps(const RwaWaveFormatRange *from, RwUInt32 fromRate, const RwaWaveFormatRange *to, RwUInt32 toRate,
                              const RwaConverter **steps, const RwaConverter **work, RwUInt32 maxSteps, RwUInt32 numSteps, RwUInt32 best);
/* bytes that the data of format will have in target; the place of position there */
// EXTERN: 0x002049D0
RwUInt32 _rwaConvertGetSizeAndOffset(RwaWaveFormat *format, void *data, RwaWaveFormat *target, RwUInt32 position,
                                     RwUInt32 *targetPosition);
/* where the sample at offset in data of format stands in data of target */
// EXTERN: 0x00204B60
RwUInt32 _rwaConvertGetOffset(RwaWaveFormat *format, void *data, RwUInt32 offset, RwaWaveFormat *target);
/* bytes that format->dataSize bytes will have in target */
// EXTERN: 0x00204B90
RwUInt32 _rwaConvertGetSize(RwaWaveFormat *format, void *data, RwaWaveFormat *target);
/* converts; the bytes written, 0 = failed */
// EXTERN: 0x00204BB0
RwUInt32 _rwaConvert(RwaWaveFormat *format, void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData);

#endif /* RENDERWARE_AUDIO_RWACONVERT_H */
