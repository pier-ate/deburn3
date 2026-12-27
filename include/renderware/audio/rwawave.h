/*
 * RenderWare Audio: wave formats, waves, wave classes and wave dictionaries.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does. Members called
 * padXX are not understood yet; config/renderware_audio_fields.csv lists who touches each.
 */
#ifndef RENDERWARE_AUDIO_RWAWAVE_H
#define RENDERWARE_AUDIO_RWAWAVE_H

#include "renderware/audio/rwaobject.h"

typedef struct RwaWaveClass RwaWaveClass;
typedef struct RwaWaveDict  RwaWaveDict;

/* ---- formats (core/rwawaveformat.c) ------------------------------------------------------------------------------------------------ */

typedef struct RwaWaveFormat {
    RwUInt32      sampleRate;           /* +0x00 */
    const RwUUID *codec;                /* +0x04, PCM, Xbox ADPCM, WMA ... (0x36DBF8..0x36DC78) */
    RwUInt32      dataSize;             /* +0x08, bytes */
    RwUInt8       bitDepth;             /* +0x0C */
    RwUInt8       numChannels;          /* +0x0D */
    RwUInt8       pad0E[2];             /* +0x0E */
    void         *extra;                /* +0x10, the codec's own data; freed by RwaWaveFormatDestroy */
    RwUInt32      extraSize;            /* +0x14 */
    RwUInt8       flags;                /* +0x18, rwaWAVEFORMATFLAG* */
    RwUInt8       pad19[3];             /* +0x19 */
} RwaWaveFormat;                        /* 0x1C */

#define rwaWAVEFORMATFLAG1           1  /* must agree with the class's (RwaWaveFormatIsSame) */
#define rwaWAVEFORMATFLAGSTATICEXTRA 2  /* extra is not freed */
#define rwaWAVEFORMATFLAG4           4

/* what a wave class can play; R 1FA010, 1FA070 */
typedef struct RwaWaveFormatRange {
    const RwUUID *codec;                /* +0x00 */
    RwUInt8       bitDepth;             /* +0x04 */
    RwUInt8       numChannels;          /* +0x05 */
    RwUInt8       pad06[2];             /* +0x06 */
    RwUInt32      minSampleRate;        /* +0x08 */
    RwUInt32      maxSampleRate;        /* +0x0C */
    RwUInt32      flags;                /* +0x10, as RwaWaveFormat.flags */
} RwaWaveFormatRange;                   /* 0x14 */

/* ---- waves (core/rwawave.c) -------------------------------------------------------------------------------------------------------- */

typedef struct RwaWave {
    RwaUniqueID   id;                   /* +0x00 */
    RwaWaveClass *waveClass;            /* +0x0C */
    RwaWaveFormat format;               /* +0x10, of the data given */
    RwaWaveFormat targetFormat;         /* +0x2C, of the data the class plays; W 1FA940; R RwaSoundSetWave (sampleRate) */
    RwUInt32      pad48;                /* +0x48, W 0 RwaWaveCreate */
    void         *data;                 /* +0x4C, targetFormat.dataSize bytes; W 1FC6F0 (the null class allocates it) */
    void         *classData;            /* +0x50, RwaWaveClass.waveDataSize bytes */
    RwUInt32      flags;                /* +0x54, rwaWAVEFLAG* */
    void         *params;               /* +0x58, second parameter of RwaWaveCreate, also given to the class's create */
} RwaWave;                              /* 0x5C */

#define rwaWAVEFLAGFREELIST   0x01      /* from the free list of the class */
#define rwaWAVEFLAGPOSITIONAL 0x02      /* one channel, and the creator asked for it: the sound manager moves such sounds only */
#define rwaWAVEFLAGUSERMEMORY 0x04      /* the structure is the caller's */
#define rwaWAVEFLAGCLASSDATA  0x08
#define rwaWAVEFLAG10         0x10      /* W 1FAB90 */

/* a kind of memory waves live in: null device, Xbox sound memory. RwaWaveClassCreate (1FA470) makes it. */
struct RwaWaveClass {
    RwaUniqueID          id;            /* +0x00 */
    RwaWave *(*create)(RwaWave *wave, void *params);                /* +0x0C, NULL = no memory; R RwaWaveCreate */
    void     (*destroy)(RwaWave *wave);                             /* +0x10, R RwaWaveDestroy */
    void                *pad14[2];      /* +0x14, functions */
    void    *(*getData)(RwaWave *wave);                             /* +0x1C, R RwaWaveGetData */
    /* one block for all waves of a dictionary: wave is a copy of the first with targetFormat.dataSize (and data) of the whole */
    void    *(*allocBlock)(RwaWave *wave);                          /* +0x20, R 1F6A20, with more arguments than are known here */
    void     (*freeBlock)(RwaWave *wave);                           /* +0x24, R 1F6E40 */
    void                *pad28[2];      /* +0x28 */
    RwUInt32             pad30;         /* +0x30, W 0 RwaWaveClassCreate */
    RwUInt32             numFormats;    /* +0x34, W 1FA0D0 */
    RwaWaveFormatRange **formats;       /* +0x38, W 1FA0D0; freed if flags & 1 */
    RwUInt32             defaultFormat; /* +0x3C, index in formats: what a wave becomes when nothing is asked for (1FA940) */
    void                *parent;        /* +0x40, 0x764134 if none is given; link goes into the list at its +0x20 */
    RwUInt32             waveDataSize;  /* +0x44 */
    RwUInt32             pad48;         /* +0x48, W 8 RwaWaveClassCreate */
    RwaFreeList         *waveFreeList;  /* +0x4C, made with the first wave, only if waveDataSize != 0 */
    RwLLLink             link;          /* +0x50 */
    RwUInt32             flags;         /* +0x58, 1 formats is allocated, 2 from the free list 0x41B744 */
};                                      /* 0x5C */

/* format: of the data that will be given; target: what it is to become, or NULL */
// EXTERN: 0x001FACF0
RwaWave *RwaWaveCreate(RwaWaveClass *waveClass, void *params, const RwaWaveFormat *format, RwaWaveFormat *target, RwBool positional,
                       RwaWave *inPlace);
// EXTERN: 0x001FAB00
void     RwaWaveDestroy(RwaWave *wave);
/* flag 0x10 */
// EXTERN: 0x001FAB90
void     _rwaWaveIsReferenced(RwaWave *wave, RwBool referenced);
// EXTERN: 0x001FABB0
void    *RwaWaveGetData(RwaWave *wave);

/* ---- wave dictionaries (core/rwawavedict.c) ------------------------------------------------------------------------------------------ */

struct RwaWaveDict {
    RwaUniqueID   id;                   /* +0x00 */
    RwaListNode   waves;                /* +0x0C, the terminator is a whole node with data = NULL (1F63F0, 1F6B20) */
    RwUInt8       pad18[2];             /* +0x18 */
    RwUInt8       readFlags;            /* +0x1A, 1: the waves' data is freed one by one, not as a block (1F6E40) */
    RwUInt8       flags;                /* +0x1B, rwaWAVEDICTFLAG* */
    RwLLLink      link;                 /* +0x1C, in the list of all dictionaries (0x764168) */
    void         *memory;               /* +0x24, the block of all structures of a dictionary read from a file; RwaFreeAligned (flag 0x10) */
    void         *waveBlock;            /* +0x28, the waves' data as one block, from RwaWaveClass.allocBlock; W 1F6A20, 1F6E40 */
    RwUInt32      waveBlockSize;        /* +0x2C, rounded up to 2,048 */
};                                      /* 0x30 */

#define rwaWAVEDICTFLAGFREELIST   0x01
#define rwaWAVEDICTFLAGUSERMEMORY 0x04
#define rwaWAVEDICTFLAGONEBLOCK   0x10
#define rwaWAVEDICTFLAG20         0x20
#define rwaWAVEDICTFLAGREADING    0x40

#endif /* RENDERWARE_AUDIO_RWAWAVE_H */
