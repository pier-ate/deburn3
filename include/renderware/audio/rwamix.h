/*
 * RenderWare Audio: mix descriptions and levels.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWAMIX_H
#define RENDERWARE_AUDIO_RWAMIX_H

#include "renderware/audio/rwabase.h"

typedef struct RwaMixEntry {
    RwInt32 channel;                    /* +0x00, W RwaMixDescAddEntry */
    RwInt32 output;                     /* +0x04, W RwaMixDescAddEntry: 1 front left, 2 front right, 3 back left, 4 back right, 5 centre,
                                           6 subwoofer, 7 the I3DL2 reverb, from 8 the effect sends (0x3C3D88) */
    RwInt32 mixBinIndex;                /* +0x08, its place among the voice's DirectSound mix bins; W R VoiceEndFrame (xbox/rwavoice.c) */
} RwaMixEntry;                          /* 0x0C */

typedef struct RwaMixDesc {
    RwInt32      numChannels;           /* +0x00, W RwaMixDescInitialize (the game gives 1) */
    RwUInt32     numEntries;            /* +0x04, RW */
    RwUInt32     maxEntries;           /* +0x08, R RwaMixLevelsGetSize */
    RwaMixEntry *entries;               /* +0x0C, behind this structure */
    RwBool       hasCornerSpeakers;     /* +0x10, an entry goes to one of the four corners, outputs 1 .. 4; only set, never read */
} RwaMixDesc;                           /* 0x14 */

typedef struct RwaMixLevels {
    const RwaMixDesc *desc;             /* +0x00 */
    RwReal           *levels;           /* +0x04, one for each entry of desc; behind this structure */
} RwaMixLevels;                         /* 0x08 */

// EXTERN: 0x001F5A00
RwInt32       RwaMixLevelsGetSize(const RwaMixDesc *desc);
// EXTERN: 0x001F5A10
void          RwaMixLevelsSet(RwaMixLevels *mix, RwInt32 index, RwReal level);
/* Frees the levels and their description: mix is the address of an RwaMixLevels, and *mix is its first word, desc. The type of the parameter
   hides that. */
// EXTERN: 0x001F5A30
void          RwaMixLevelsDestroy(RwaMixLevels **mix);
/* a level of 0 for each entry that desc has now */
// EXTERN: 0x001F5A60
RwaMixLevels *RwaMixLevelsInitialize(RwaMixLevels *mix, const RwaMixDesc *desc);
// EXTERN: 0x001F5AA0
RwaMixLevels *RwaMixLevelsCreate(const RwaMixDesc *desc);

// EXTERN: 0x001F6340
RwInt32     RwaMixDescGetSize(RwInt32 maxEntries);
// EXTERN: 0x001F6350
RwaMixDesc *RwaMixDescInitialize(RwaMixDesc *desc, RwInt32 numChannels, RwInt32 maxEntries);
// EXTERN: 0x001F6370
RwaMixDesc *RwaMixDescCreate(RwInt32 numChannels, RwInt32 maxEntries);
// EXTERN: 0x001F63B0
RwInt32     RwaMixDescAddEntry(RwaMixDesc *desc, RwInt32 channel, RwInt32 output);

#endif /* RENDERWARE_AUDIO_RWAMIX_H */
