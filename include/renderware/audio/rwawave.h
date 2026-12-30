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

/* The codecs. The names come from the sizes and rates of their blocks (RwaWaveFormatGetBlockSize, RwaWaveFormatGetSamplesPerBlock):
   16 bytes with 28 samples, 8 with 14, 36 with 64, 1,152 samples of MPEG audio, 1,536 of AC-3. */
// GLOBAL: 0x0036DBD8
extern const RwUUID rwaUUIDCodecVAG;
// GLOBAL: 0x0036DBE8
extern const RwUUID rwaUUIDCodecPCM;
// GLOBAL: 0x0036DBF8
extern const RwUUID rwaUUIDCodecFloat;          /* 4 bytes for one sample, so a guess */
// GLOBAL: 0x0036DC08
extern const RwUUID rwaUUIDCodecGameCubeADPCM;
// GLOBAL: 0x0036DC18
extern const RwUUID rwaUUIDCodecXboxADPCM;
// GLOBAL: 0x0036DC28
extern const RwUUID rwaUUIDCodecWMA;            /* no block size, no samples: a guess */
// GLOBAL: 0x0036DC38
extern const RwUUID rwaUUIDCodecMP3;
// GLOBAL: 0x0036DC48
extern const RwUUID rwaUUIDCodecMPEG2;          /* 1,152 samples like the one before, in no table */
// GLOBAL: 0x0036DC58
extern const RwUUID rwaUUIDCodec36DC58;         /* in no table; 0 samples where every unknown codec has 384 */
// GLOBAL: 0x0036DC68
extern const RwUUID rwaUUIDCodecAC3;
// GLOBAL: 0x0036DC78
extern const RwUUID rwaUUIDCodecIMAADPCM;       /* blocks as Xbox ADPCM */

typedef struct RwaWaveFormat {
    RwUInt32      sampleRate;           /* +0x00 */
    const RwUUID *codec;                /* +0x04, rwaUUIDCodec*; in a file the number of the codec (_rwaWaveCodecGet) */
    RwUInt32      dataSize;             /* +0x08, bytes */
    RwUInt8       bitDepth;             /* +0x0C */
    RwUInt8       numChannels;          /* +0x0D */
    RwUInt8       pad0E[2];             /* +0x0E */
    void         *extra;                /* +0x10, the codec's own data; freed by RwaWaveFormatDestroy. MP3: its first word is the bit rate */
    RwUInt32      extraSize;            /* +0x14 */
    RwUInt8       flags;                /* +0x18, rwaWAVEFORMATFLAG* */
    RwUInt8       pad19[3];             /* +0x19, the first is 1 for the voices of a stream (0x1FF840), 0 after every other initialisation, and
                                           also in files; nobody looks at it */
} RwaWaveFormat;                        /* 0x1C */

#define rwaWAVEFORMATFLAGUNSIGNED    1  /* samples without a sign; must agree with the class's (RwaWaveFormatIsInRange) */
#define rwaWAVEFORMATFLAGSTATICEXTRA 2  /* extra is not freed */
#define rwaWAVEFORMATFLAG4           4  /* the samples of a wave are not divided by its channels (RwaWaveGetSamplesFromBytes) */

#define RwaWaveFormatInitialize(format)                                                                                  \
    ((format)->sampleRate = 0, (format)->codec = NULL, (format)->dataSize = 0, (format)->bitDepth = 0,                   \
     (format)->numChannels = 0, (format)->flags = 0, (format)->pad19[0] = 0, (format)->extra = NULL, (format)->extraSize = 0)

/* what a wave class can play; R 1FA010, 1FA070 */
typedef struct RwaWaveFormatRange {
    const RwUUID *codec;                /* +0x00 */
    RwUInt8       bitDepth;             /* +0x04 */
    RwUInt8       numChannels;          /* +0x05 */
    RwUInt8       pad06[2];             /* +0x06 */
    RwUInt32      minSampleRate;        /* +0x08 */
    RwUInt32      maxSampleRate;        /* +0x0C */
    RwUInt8       flags;                /* +0x10, as RwaWaveFormat.flags */
    RwUInt8       pad11[3];             /* +0x11 */
} RwaWaveFormatRange;                 /* 0x14 */

/* the same but for the size, the extra data and the flag rwaWAVEFORMATFLAGSTATICEXTRA */
// EXTERN: 0x001F9D80
RwBool   RwaWaveFormatEquals(const RwaWaveFormat *a, const RwaWaveFormat *b);
/* bytes of the smallest piece of data that can be played alone, 0 = not known */
// EXTERN: 0x001F9DE0
RwUInt32 RwaWaveFormatGetBlockSize(const RwaWaveFormat *format);
// EXTERN: 0x001F9EE0
void     RwaWaveFormatDestroy(RwaWaveFormat *format);
/* codec, depth, channels and flags of a range; the rest only if initialize: zeros */
// EXTERN: 0x001FA010
void     _rwaWaveFormatFromRange(const RwaWaveFormatRange *range, RwaWaveFormat *format, RwBool initialize);
/* whether format is in the range */
// EXTERN: 0x001FA070
RwBool   RwaWaveFormatIsInRange(const RwaWaveFormatRange *range, const RwaWaveFormat *format);
/* bytes that _rwaWaveFormatStream writes */
// EXTERN: 0x001FA110
RwUInt32 _rwaWaveFormatGetStreamSize(const RwaWaveFormat *format);
/* the library's own UUID with the value of this one, NULL = unknown */
// EXTERN: 0x001FA1C0
const RwUUID *_rwaWaveCodecFind(const RwUUID *uuid);
/* the UUID of a codec by its number in files */
// EXTERN: 0x001FA200
const RwUUID *_rwaWaveCodecGet(RwUInt32 index);
// EXTERN: 0x001FA210
RwUInt32 RwaWaveFormatGetSamplesPerBlock(const RwaWaveFormat *format);
// EXTERN: 0x001FA380
void     _rwaWaveFormatSwapEndian(RwaWaveFormat *format);
/* writes the format to the buffer (write) or reads it from there; the buffer has the other byte order if swapEndian. NULL: codec unknown */
// EXTERN: 0x001FA560
RwaWaveFormat *_rwaWaveFormatStream(RwaWaveFormat *format, void *buffer, RwBool write, RwBool swapEndian);
/* samples of one channel in numBytes of data */
// EXTERN: 0x001FA7D0
RwUInt32 RwaWaveGetSamplesFromBytes(const RwaWaveFormat *format, RwUInt32 numBytes);

/* ---- waves (core/rwawave.c) -------------------------------------------------------------------------------------------------------- */

typedef struct RwaWave {
    RwaUniqueID   id;                   /* +0x00 */
    RwaWaveClass *waveClass;            /* +0x0C */
    RwaWaveFormat format;               /* +0x10, of the data given */
    RwaWaveFormat targetFormat;         /* +0x2C, of the data the class plays; W 1FA940; R RwaSoundSetWave (sampleRate) */
    RwUInt32      pcmSize;              /* +0x48, about the bytes of the data as PCM (Xbox ADPCM: dataSize * 7 / 2); W XboxWaveCreate, R nowhere seen */
    void         *data;                 /* +0x4C, targetFormat.dataSize bytes. In the null class their address (W 1FC6F0), on the Xbox a RwaSoundBlock
                                           (rwasoundheap.h); in a dictionary not yet placed the offset in its block */
    void         *classData;            /* +0x50, RwaWaveClass.waveDataSize bytes */
    RwUInt32      flags;                /* +0x54, rwaWAVEFLAG* */
    void         *params;               /* +0x58, second parameter of RwaWaveCreate, also given to the class's create; the object of
                                           RwaWaveClass.parent for a wave read from a file */
} RwaWave;                              /* 0x5C */

#define rwaWAVEFLAGFREELIST   0x01      /* from the free list of the class */
#define rwaWAVEFLAGPOSITIONAL 0x02      /* one channel, and the creator asked for it: the sound manager moves such sounds only */
#define rwaWAVEFLAGUSERMEMORY 0x04      /* the structure is the caller's */
#define rwaWAVEFLAGCLASSDATA  0x08      /* classData was allocated and must be freed */
#define rwaWAVEFLAGHASDATA    0x10      /* W RwaWaveConvert, _rwaWaveSetHasData */
/* 0x20 and 0x40 are set for the waves of a stream (0x1FF840); nobody reads them */
#define rwaWAVEFLAG80         0x80      /* W CVoice::SetMixLevels by 0x1FACB0; R VoiceEncodeLevels (0x20B610): the levels of the mix
                                           replace those that the sound's place gave, else they scale them. Only for Dolby Surround with
                                           encodedPan (rwavoice.h) */

/* a kind of memory waves live in: null device, Xbox sound memory. RwaWaveClassCreate (1FA470) makes it. */
struct RwaWaveClass {
    RwaUniqueID          id;            /* +0x00 */
    RwaWave *(*create)(RwaWave *wave, void *params);                /* +0x0C, NULL = no memory; R RwaWaveCreate */
    void     (*destroy)(RwaWave *wave);                             /* +0x10, R RwaWaveDestroy */
    /* puts data into the wave's memory; offset in bytes of targetFormat */
    RwaWave *(*write)(RwaWave *wave, RwUInt32 offset, const void *data, RwUInt32 size);     /* +0x14, R RwaWaveConvert */
    /* copies data out from there: format->dataSize bytes in the null class (0x1FC790), the wave's targetFormat.dataSize on the Xbox (0x20E170) */
    RwaWave *(*read)(RwaWave *wave, const RwaWaveFormat *format, RwUInt32 offset, void *data);  /* +0x18 */
    RwBool   (*isBusy)(void);                                       /* +0x1C, a write is not finished; R _rwaWaveIsBusy, RwaWaveConvert:
                                                                       neither gives the wave */
    /* one block for all waves of a dictionary: wave is a copy of the first with targetFormat.dataSize (and data) of the whole */
    void    *(*allocBlock)(RwaWave *wave);                          /* +0x20, R WaveDictAllocBlock */
    void     (*freeBlock)(RwaWave *wave);                           /* +0x24, R _rwaWaveDictFreeData */
    /* reads size bytes of the file to offset in the block; the bytes read. On the Xbox that is always size, even if the read failed */
    RwUInt32 (*readBlock)(void *file, void *block, RwUInt32 offset, RwUInt32 size);     /* +0x28, R WaveDictReadData */
    void     (*setBlock)(RwaWave *wave, void *block, RwBool set);   /* +0x2C, FALSE takes the wave out again */
    void     (*destroyClass)(RwaWaveClass *waveClass);              /* +0x30, W 0 RwaWaveClassCreate */
    RwUInt32             numFormats;    /* +0x34, W RwaWaveClassSetFormats */
    const RwaWaveFormatRange **formats; /* +0x38, W RwaWaveClassSetFormats; freed if flags & 1 */
    RwUInt32             defaultFormat; /* +0x3C, index in formats: what a wave becomes when nothing is asked for (1FA940) */
    RwaClass            *parent;        /* +0x40, the root class if none is given; link goes into its list */
    RwUInt32             waveDataSize;  /* +0x44 */
    RwUInt32             pad48;         /* +0x48, W 8 RwaWaveClassCreate; the same number is written out where the free list is made */
    RwaFreeList         *waveFreeList;  /* +0x4C, made with the first wave, only if waveDataSize != 0 */
    RwLLLink             link;          /* +0x50 */
    RwUInt32             flags;         /* +0x58, rwaWAVECLASSFLAG* */
};                                      /* 0x5C */

#define rwaWAVECLASSFLAGOWNSFORMATS 1   /* formats is freed with the class */
#define rwaWAVECLASSFLAGFREELIST    2   /* from the module's free list */

// EXTERN: 0x001F9CC0
RwBool        _rwaWaveClassOpen(void);
// EXTERN: 0x001FA870
void          _rwaWaveClassClose(void);
/* calls back for the waves of a class in all dictionaries; NULL ends the current dictionary only. Returns uuid. */
typedef RwaWave *(*RwaWaveCallBack)(RwaWave *wave, void *data);
// EXTERN: 0x001F9D00
const RwUUID *_rwaWaveClassForAllWaves(const RwUUID *uuid, RwaWaveCallBack callBack, void *data);
// EXTERN: 0x001F9F10
RwaWaveClass *RwaWaveClassSetID(RwaWaveClass *waveClass, const RwUUID *uuid, RwChar *name);
/* FALSE if a dictionary has a wave of the class */
// EXTERN: 0x001F9F40
RwBool        RwaWaveClassDestroy(RwaWaveClass *waveClass);
// EXTERN: 0x001FA0D0
void          RwaWaveClassSetFormats(RwaWaveClass *waveClass, const RwaWaveFormatRange **formats, RwUInt32 numFormats);
/* a class without formats plays everything */
// EXTERN: 0x001FA130
RwBool        RwaWaveClassSupportsFormat(const RwaWaveClass *waveClass, const RwaWaveFormat *format);
// EXTERN: 0x001FA470
RwaWaveClass *RwaWaveClassCreate(RwaClass *parent, RwaWaveClass *inPlace);
// EXTERN: 0x001FA530
RwaWaveClass *RwaWaveClassFind(const RwUUID *uuid);

// EXTERN: 0x001FA8A0
RwBool   _rwaWaveOpen(void);
// EXTERN: 0x001FA8D0
void     _rwaWaveClose(void);
/* completes a wave that comes from a file. waveClass NULL: Xbox memory; params NULL: the first object of the class's parent. The third and
   fourth parameter are not used. */
// EXTERN: 0x001FAA50
RwaWave *_rwaWaveInstance(RwaWaveClass *waveClass, void *params, void *unused3, void *unused4, RwBool positional, RwaWave *wave);
/* format: of the data that will be given; target: what it is to become, or NULL */
// EXTERN: 0x001FACF0
RwaWave *RwaWaveCreate(RwaWaveClass *waveClass, void *params, const RwaWaveFormat *format, RwaWaveFormat *target, RwBool positional,
                       RwaWave *inPlace);
// EXTERN: 0x001FAB00
void     RwaWaveDestroy(RwaWave *wave);
/* flag 0x10 */
// EXTERN: 0x001FAB90
void     _rwaWaveSetHasData(RwaWave *wave, RwBool hasData);
// EXTERN: 0x001FABB0
RwBool   _rwaWaveIsBusy(RwaWave *wave);
/* every number of a wave in a file */
// EXTERN: 0x001FABD0
void     _rwaWaveSwapEndian(RwaWave *wave);
// EXTERN: 0x001FACB0
void     RwaWaveSetFlag80(RwaWave *wave, RwBool set);
// EXTERN: 0x001FACE0
RwBool   RwaWaveGetFlag80(const RwaWave *wave);
/* data has wave->format, offset too; they are converted if the class plays another. NULL: not possible */
// EXTERN: 0x001FAE90
RwaWave *RwaWaveConvert(RwaWave *wave, RwUInt32 position, void *data, RwUInt32 size);

// EXTERN: 0x001FC7C0
RwaWaveClass *_rwaNullWaveClassOpen(void);
// EXTERN: 0x001FC6D0
RwBool        _rwaNullWaveClassClose(void);

/* ---- wave dictionaries (core/rwawavedict.c) ------------------------------------------------------------------------------------------ */

struct RwaWaveDict {
    RwaUniqueID   id;                   /* +0x00 */
    RwaListNode   waves;                /* +0x0C, the terminator is a whole node with data = NULL (1F63F0, 1F6B20) */
    RwUInt8       pad18[2];             /* +0x18 */
    RwUInt8       readFlags;            /* +0x1A, 1: the waves' data is freed one by one, not as a block (1F6E40); the library itself only
                                           writes 0 */
    RwUInt8       flags;                /* +0x1B, rwaWAVEDICTFLAG* */
    RwLLLink      link;                 /* +0x1C, in the list of all dictionaries (0x764168) */
    void         *memory;               /* +0x24, the block of all structures of a dictionary read from a file; RwaFreeAligned (flag 0x10) */
    void         *waveBlock;            /* +0x28, the waves' data as one block, from RwaWaveClass.allocBlock; W 1F6A20, 1F6E40 */
    RwUInt32      waveBlockSize;        /* +0x2C, rounded up to 2,048 */
};                                      /* 0x30 */

#define rwaWAVEDICTFLAGFREELIST   0x01
#define rwaWAVEDICTFLAGUSERMEMORY 0x04
#define rwaWAVEDICTFLAGONEBLOCK   0x10  /* read from a file: everything stands in memory, which is freed */
#define rwaWAVEDICTFLAGUSERBLOCK  0x20  /* the same, but memory is the caller's */
#define rwaWAVEDICTFLAGREADING    0x40

#define RwaWaveDictGetWaveList(dict) ((RwaList *)&(dict)->waves)

/* one reading of a dictionary from a file, in steps (RwaWaveDictReadPoll) */
typedef struct RwaWaveDictRead {
    RwaWaveDict *dict;                  /* +0x00 */
    void        *file;                  /* +0x04 */
    RwUInt32     dictSize;              /* +0x08, bytes read so far when the dictionary was complete */
    RwUInt32     dataSize;              /* +0x0C, of the waves */
    void        *buffer;                /* +0x10, header and dictionary: becomes RwaWaveDict.memory */
    RwUInt32     bufferSize;            /* +0x14 */
    RwUInt32     dictFlags;             /* +0x18, rwaWAVEDICTFLAGONEBLOCK or USERBLOCK */
    void        *waveBlock;             /* +0x1C */
    RwUInt32     waveBlockSize;         /* +0x20 */
    RwUInt32     bytesRead;             /* +0x24 */
    RwUInt32     bytesLeft;             /* +0x28 */
    RwUInt32     state;                 /* +0x2C, rwaWAVEDICTREAD* */
    RwUInt32     flags;                 /* +0x30, rwaWAVEDICTREADFLAG* */
    RwUInt32     chunkSize;             /* +0x34, bytes of the waves' data in one step */
    RwUInt32     pad38[2];              /* +0x38, W 0 */
    RwUInt32     blockOffset;           /* +0x40 */
    RwUInt32     mode;                  /* +0x44, rwaWAVEDICTREADMODE*: how the waves' data is read */
} RwaWaveDictRead;                      /* 0x48 */

#define rwaWAVEDICTREADMODEFILE  1      /* with RenderWare's rwfread; no code here sets it */
#define rwaWAVEDICTREADMODEBLOCK 3      /* with RwaWaveClass.readBlock; W RwaWaveDictReadBegin */

#define rwaWAVEDICTREADIDLE     0x0001
#define rwaWAVEDICTREADWAITFILE 0x0002
#define rwaWAVEDICTREADHEADER   0x0030
#define rwaWAVEDICTREADDICT     0x0050
#define rwaWAVEDICTREADDATA     0x0070
#define rwaWAVEDICTREADDONE     0x0100
#define rwaWAVEDICTREADSTOPPED  0x0300  /* flag 4: the dictionary is there, its data is not read */
#define rwaWAVEDICTREADDATADONE 0x0500  /* flag 4: the data is there, the waves do not have it yet */
#define rwaWAVEDICTREADTOOSMALL 0x2000  /* the caller's buffer */

#define rwaWAVEDICTREADFLAGUSERMEMORY 1
#define rwaWAVEDICTREADFLAGALLOCATED  2
#define rwaWAVEDICTREADFLAGSTEPS      4

/* the list of all dictionaries */
// GLOBAL: 0x00764168
extern RwLinkList _rwaWaveDictList;

// EXTERN: 0x001F63F0
RwaWaveDict     *RwaWaveDictCreate(RwaWaveDict *inPlace);
// EXTERN: 0x001F6470
RwaWaveDict     *_rwaWaveDictGetByIndex(RwUInt32 index);
// EXTERN: 0x001F64A0
RwUInt32         _rwaWaveDictGetCount(void);
// EXTERN: 0x001F64C0
RwaWaveDict     *RwaWaveDictSetID(RwaWaveDict *dict, const RwUUID *uuid, RwChar *name);
// EXTERN: 0x001F64F0
void             RwaWaveDictForAllWaves(RwaWaveDict *dict, RwaWaveCallBack callBack, void *data);
/* dict if it has the wave, else NULL */
// EXTERN: 0x001F6530
RwaWaveDict     *RwaWaveDictFindWave(RwaWaveDict *dict, const RwaWave *wave);
/* the class if a dictionary has a wave of it, else NULL */
// EXTERN: 0x001F6550
RwaWaveClass    *_rwaWaveClassIsUsed(RwaWaveClass *waveClass, RwBool unused);
// EXTERN: 0x001F6590
RwaWave         *RwaWaveDictGetWave(RwaWaveDict *dict, RwInt32 index);
// EXTERN: 0x001F65A0
RwInt32          RwaWaveDictGetNumWaves(const RwaWaveDict *dict);
// EXTERN: 0x001F65B0
RwaWaveDict     *RwaWaveDictAddWave(RwaWaveDict *dict, RwaWave *wave);
/* where new waves go */
// EXTERN: 0x001F65F0
RwaWaveDict     *_rwaWaveDictGetCurrent(void);
/* takes the wave out of every dictionary */
// EXTERN: 0x001F6600
void             _rwaWaveDictRemoveWave(RwaWave *wave);
// EXTERN: 0x001F6680
RwBool           _rwaWaveDictOpen(void);
/* with all its waves that no other dictionary has */
// EXTERN: 0x001F6720
void             RwaWaveDictDestroy(RwaWaveDict *dict);
// EXTERN: 0x001F6800
void             _rwaWaveDictClose(void);
// EXTERN: 0x001F6890
void             RwaWaveDictReadInitialize(RwaWaveDictRead *read);
// EXTERN: 0x001F68D0
void             RwaWaveDictReadDestroy(RwaWaveDictRead *read);
/* the most of the waves' data that is read in one step */
// EXTERN: 0x003C114C
extern RwUInt32  _rwaWaveDictMaxChunkSize;
/* gives the waves their places in the block */
// EXTERN: 0x001F6AD0
void             _rwaWaveDictSetBlock(RwaWaveDict *dict);
// EXTERN: 0x001F6C40
RwaWaveDictRead *RwaWaveDictReadCreate(RwaWaveDictRead *inPlace);
/* buffer (at least 2,048 bytes) and block may be NULL; read too, but then nobody but the result knows it */
// EXTERN: 0x001F6D40
RwaWaveDictRead *RwaWaveDictReadBegin(const RwChar *name, void *buffer, RwUInt32 bufferSize, void *waveBlock, RwUInt32 waveBlockSize,
                                      RwUInt32 unused, RwUInt32 chunkSize, RwaWaveDictRead *read);
// EXTERN: 0x001F6E40
void             _rwaWaveDictFreeData(RwaWaveDict *dict);
/* the next step; returns the state */
// EXTERN: 0x001F70C0
RwUInt32         RwaWaveDictReadPoll(RwaWaveDictRead *read);

#endif /* RENDERWARE_AUDIO_RWAWAVE_H */
