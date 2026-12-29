/*
 * RenderWare Audio, streams: the wave source, the node that plays the buffers it gets.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * It has one voice for each channel (or one for all), each with a wave as long as all buffers together that plays in a circle. A buffer
 * that has been played is filled again with the next one of the node in front. The voices and buffers are the wave queue's part
 * (stream/rwawavequeue.c), the class is in stream/rwawavesource.c.
 */
#ifndef RENDERWARE_AUDIO_RWAWAVESOURCE_H
#define RENDERWARE_AUDIO_RWAWAVESOURCE_H

#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwastream.h"

typedef struct RwaWaveSourceVoice {
    RwaWave  wave;                      /* +0x000 */
    RwaVoice voice;                     /* +0x05C */
} RwaWaveSourceVoice;                   /* 0x218 */

typedef struct RwaWaveSourceBuffer {
    RwaBufferPosition position;         /* +0x00, of what it holds */
    RwUInt32          pad10;            /* +0x10, W 0 */
    RwBool            filled;           /* +0x14, not played yet */
} RwaWaveSourceBuffer;                  /* 0x18 */

typedef struct RwaWaveSource {
    RwaNodeData          node;          /* +0x00 */
    RwaImplementation   *implementation;/* +0x30, of the wave source interface */
    RwUInt32             bufferSize;    /* +0x34, bytes of all channels */
    RwaBufferDesc       *input;         /* +0x38, the buffer that is being copied */
    RwUInt32             numBuffers;    /* +0x3C */
    RwaWaveSourceBuffer *buffers;       /* +0x40 */
    RwUInt32             numCopied;     /* +0x44, voices that have their part of input */
    RwUInt32             numChannels;   /* +0x48 */
    RwUInt32             bufferSamples; /* +0x4C, of one buffer, the voices added up */
    RwUInt32             ringSamples;   /* +0x50, of all buffers, in one voice */
    RwUInt32             playPosition;  /* +0x54, while the voices do not play */
    RwUInt32             nextBuffer;    /* +0x58, the next one to fill */
    RwUInt32             inputBuffer;   /* +0x5C, the one that input goes to */
    RwUInt32             samplesFilled; /* +0x60, all since the start; only asked whether it is 0 */
    RwaBufferPosition    position;      /* +0x64, the last answer to "get position" */
    RwUInt32             numUsed;       /* +0x74, buffers taken since the start */
    RwaBufferDesc        silence;       /* +0x78, played when the node in front has nothing: 0x10000 bytes of 0 for all sources
                                           together (RwaOpen), and nobody checks that a buffer is no longer */
    RwUInt32             flags;         /* +0x8C, rwaWAVESOURCEFLAG* */
    RwUInt32             lastBuffer;    /* +0x90, valid with rwaWAVESOURCEFLAGLASTSEEN */
    RwUInt32             silentBuffer;  /* +0x94, the one before the silence */
    RwaWaveSourceVoice  *voices;        /* +0x98 */
    RwUInt32             numVoices;     /* +0x9C */
    RwUInt32             voiceBytes;    /* +0xA0, of one buffer in one voice */
    RwUInt32             voiceSamples;  /* +0xA4, the same in samples */
    RwUInt32             nextVoice;     /* +0xA8, the next that gets its part of input */
    RwReal               volume;        /* +0xAC */
    RwLinkList          *group;         /* +0xB0, the sources that start together */
    RwLLLink             link;          /* +0xB4, in group */
    RwUInt32             playFrame;     /* +0xBC, when the group was asked whether it can start */
    RwBool               canPlay;       /* +0xC0, the answer */
    RwUInt32             syncUsed;      /* +0xC4, the group's largest numUsed */
    RwUInt32             syncFrame;     /* +0xC8, when the group was asked */
    RwBool               inSync;        /* +0xCC, all had the same */
} RwaWaveSource;                        /* 0xD0 */

#define rwaWAVESOURCEFLAGLASTSEEN     0x01  /* the stream's last buffer has come: lastBuffer */
#define rwaWAVESOURCEFLAGCOPYING      0x02  /* input is still needed: a voice copies from it */
#define rwaWAVESOURCEFLAGSILENT       0x04  /* what the voices got last was silence */
#define rwaWAVESOURCEFLAGRESTART      0x08  /* it was stopped: the next "play" sets the voices to playPosition, even if one still plays */
#define rwaWAVESOURCEFLAGNOTINSYNC    0x10  /* takes nothing until the group has caught up */
#define rwaWAVESOURCEFLAGCANBESILENT  0x20  /* silence is set up; only the destructor asks for it */
#define rwaWAVESOURCEFLAGSILENCEDONE  0x40  /* the buffer behind the last one is silent */

typedef struct RwaWaveSourceParams {
    RwaNodeParams     node;             /* +0x00 */
    RwaSubstream     *substream;        /* +0x1C, what will be played */
    RwaNodeAllocator *allocator;        /* +0x20 */
    RwaNodeCallBack   voiceEnded;       /* +0x24, W the engine (0x2014A0); nothing in rwawavesource.c reads it */
    RwLinkList       *group;            /* +0x2C, must be given */
    RwBool            waveFlag40;       /* +0x30, becomes flag 0x40 of the waves, which nobody reads */
    RwBool            positional;       /* +0x34 */
} RwaWaveSourceParams;                  /* 0x38 */

/* what the waves can be; the platform fills in the formats */
// GLOBAL: 0x003C202C
extern RwaNodePins _rwaWaveSourcePins;

/* both end the loop with NULL */
typedef void *(*RwaWaveSourceCallBack)(RwaWaveSource *source, void *data);
typedef void *(*RwaWaveSourceVoiceCallBack)(RwaWaveSourceVoice *voice, void *data);

// EXTERN: 0x001FEEB0
void _rwaWaveQueueSetSilenceSize(RwUInt32 size);
// EXTERN: 0x001FEF00
void _rwaWaveQueueForAllInGroup(RwaWaveSource *source, RwaWaveSourceCallBack callBack, void *data);
// EXTERN: 0x001FEF90
RwBool _rwaWaveQueueGroupCanPlay(RwaWaveSource *source, RwUInt32 frame);
// EXTERN: 0x001FF050
RwBool _rwaWaveQueueMayTakeInput(RwaWaveSource *source, RwUInt32 frame);
// EXTERN: 0x001FF490
RwBool _rwaWaveQueueReleaseInput(RwaWaveSource *source);
// EXTERN: 0x001FF7D0
RwaWaveFormat *_rwaWaveQueueFindFormat(const RwaWaveFormat *source, RwaWaveFormat *format);
// EXTERN: 0x001FF180
RwUInt32 _rwaWaveQueueGetPlayingBuffer(RwaWaveSource *source);
// EXTERN: 0x001FF1C0
RwUInt32 _rwaWaveQueueUpdatePlayed(RwaWaveSource *source);
// EXTERN: 0x001FF270
void _rwaWaveQueueCreate(RwaWaveSource *source);
// EXTERN: 0x001FF2A0
void _rwaWaveQueueDestroy(RwaWaveSource *source);
// EXTERN: 0x001FF2B0
void _rwaWaveQueueInitSilence(RwaWaveSource *source, RwBool unused);
// EXTERN: 0x001FF2F0
RwUInt32 _rwaWaveQueueGetNumFree(RwaWaveSource *source);
// EXTERN: 0x001FF360
RwBool _rwaWaveQueueIsCopying(RwaWaveSource *source);
// EXTERN: 0x001FF3B0
void _rwaWaveQueueForAllVoices(RwaWaveSource *source, RwaWaveSourceVoiceCallBack callBack, void *data);
// EXTERN: 0x001FF400
void *_rwaWaveQueueVoiceSetFrequency(RwaWaveSourceVoice *voice, void *data);
// EXTERN: 0x001FF420
void *_rwaWaveQueueVoiceSetVolume(RwaWaveSourceVoice *voice, void *data);
// EXTERN: 0x001FF500
void _rwaWaveQueueGetInput(RwaWaveSource *source);
// EXTERN: 0x001FF560
RwBool _rwaWaveQueueLastSeen(RwaWaveSource *source);
// EXTERN: 0x001FF570
RwBool _rwaWaveQueueLastPlayed(RwaWaveSource *source);
// EXTERN: 0x001FF5B0
RwBool _rwaWaveQueueIsStarved(RwaWaveSource *source);
// EXTERN: 0x001FF5E0
void _rwaWaveQueueReset(RwaWaveSource *source);
// EXTERN: 0x001FF6A0
void _rwaWaveQueuePlay(RwaNode *node);
// EXTERN: 0x001FF730
void _rwaWaveQueuePause(RwaNode *node);
// EXTERN: 0x001FF790
void _rwaWaveQueueStop(RwaNode *node);
/* the voices; the number of them, 0 = failed */
// EXTERN: 0x001FF840
RwUInt32 _rwaWaveQueueCreateVoices(RwaNode *node, RwaObject *parent, RwaWaveSourceParams *params, RwaObjectAllocFn alloc,
                                   void *data);
// EXTERN: 0x001FFA60
void _rwaWaveQueueDestroyVoices(RwaNode *node, RwaObjectFreeFn freeFn, void *data);
/* copies what can be copied; TRUE if a buffer has become full */
// EXTERN: 0x001FFB10
RwBool _rwaWaveQueueFill(RwaWaveSource *source);

// EXTERN: 0x00208130
RwaBufferPosition *_rwaWaveSourceGetPosition(RwaObject *object);
// EXTERN: 0x00207E50
RwBool    _rwaWaveSourceClassClose(void);
// EXTERN: 0x00208660
RwaClass *_rwaWaveSourceClassOpen(void);

/* the sample of the ring that is heard now */
#define RwaWaveSourceGetPlayPosition(source)                                                                             \
    (RwaVoiceIsPlaying(&(source)->voices->voice) ? RwaVoiceGetPlayPosition(&(source)->voices->voice) : (source)->playPosition)

/* two functions of the Xbox's wave class (xbox/rwaxboxwave.c) that rwaxboxwave.h does not declare */
// EXTERN: 0x0020DF70
RwaWave *RwaXboxWaveCreate(void *params, const RwaWaveFormat *format, RwaWaveFormat *target, RwBool positional, RwaWave *inPlace);
// EXTERN: 0x0020DFA0
void     RwaXboxWaveDestroy(RwaWave *wave);

#endif /* RENDERWARE_AUDIO_RWAWAVESOURCE_H */
