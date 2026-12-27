/*
 * RenderWare Audio: streams.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * The object (stream/rwastream.c) only posts requests, under the semaphore 0x76411C; the engine (stream/rwastreameng.c), a member of the
 * object at 0xEC, carries them out in the stream thread, with a graph of nodes (rwanode.h): stream source -> WMA source or not -> wave
 * source -> a voice for each output channel. port/rw/audio/rwastream.cpp describes the states and the .rws file. This header is the least
 * complete: the engine's members are to be filled in by whoever takes package C.
 */
#ifndef RENDERWARE_AUDIO_RWASTREAM_H
#define RENDERWARE_AUDIO_RWASTREAM_H

#include "renderware/audio/rwanode.h"
#include "renderware/audio/rwamix.h"
#include "renderware/audio/rwawave.h"

/* what the object asks of the engine; W 201EC0 (open) and the setters of rwastream.c */
typedef struct RwaStreamCommand {
    RwUInt32 flags;                     /* +0x00, 4 = open; 8 is cleared by an open */
    RwUInt32 pad04;                     /* +0x04, W 1 */
    void    *file;                      /* +0x08, second parameter of 201EC0 */
    RwUInt32 pad0C;                     /* +0x0C, W 0 */
    RwReal   volume;                    /* +0x10, W 1.0 */
    RwUInt32 pad14;                     /* +0x14, W 0 */
} RwaStreamCommand;                     /* 0x18 */

typedef struct RwaStreamEngine {
    RwUInt32         pad00[2];          /* +0x00 */
    RwUInt32         stage;             /* +0x08 (0xF4 of the stream), 2..6; R 200540 */
    void            *header;            /* +0x0C (0xF8), the opened file's description; R RwaStreamGetInfo */
    RwUInt32         pad10;             /* +0x10 (0xFC) */
    RwaObject       *source;            /* +0x14 (0x100), the node that reads the file; its implementation is at 0x58 */
    RwUInt32         pad18[8];          /* +0x18 */
    RwUInt32         playState;         /* +0x38 (0x124), requested */
    RwUInt32         pad3C[11];         /* +0x3C */
    RwUInt32         pad68[2];          /* +0x68 (0x154), given to 200C70 / 200D30 */
    RwaStreamCommand command;           /* +0x70 (0x15C) */
    RwReal           levels[48];        /* +0x88 (0x174), one per channel as far as is known; R 1F9820 */
    RwUInt32         state;             /* +0x148 (0x234), R RwaStreamGetState; W 201C50 0 */
    RwUInt32         pad14C;            /* +0x14C (0x238), W 201C50 0 */
    RwUInt32         pad150;            /* +0x150 (0x23C), W 201C50 0 */
    RwUInt32         pad154[12];        /* +0x154 (0x240) */
} RwaStreamEngine;                      /* 0x184 */

typedef struct RwaStream {
    RwaObject       object;             /* +0x000 */
    RwUInt32        pad028[6];          /* +0x028, W 1F9170 */
    RwUInt32        pad040[32];         /* +0x040 */
    RwUInt32        pad0C0;             /* +0x0C0, R W 1F9350 */
    RwUInt32        pad0C4[6];          /* +0x0C4 */
    RwUInt32        pad0DC[4];          /* +0x0DC, W 1F9170 */
    RwaStreamEngine engine;             /* +0x0EC */
    RwUInt32        pad270;             /* +0x270, W 0 by the constructor */
} RwaStream;                            /* 0x274 */

/* the semaphore (HANDLE) that object and engine share */
// GLOBAL: 0x0076411C
extern void *_rwaStreamSemaphore;

/* starts an open: flags and the file */
// EXTERN: 0x00201EC0
void _rwaStreamCommandOpen(RwaStreamCommand *command, void *file);

#endif /* RENDERWARE_AUDIO_RWASTREAM_H */
