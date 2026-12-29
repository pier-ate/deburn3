/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: streams and the chunks in them (src/plcore/bastream.c, babinary.c).
 *
 * The game never opens a stream: RwStreamOpen is not linked, and only RenderWare's own functions that read and write objects, which
 * nobody calls, use what is left. The game's models and textures have their own file formats.
 */
#ifndef RENDERWARE_RWSTREAM_H
#define RENDERWARE_RWSTREAM_H

#include "rwcore.h"

#define rwID_STREAMMODULE 0x0404

typedef enum RwStreamType {
    rwNASTREAM = 0,
    rwSTREAMFILE,           /* an open file of the caller */
    rwSTREAMFILENAME,
    rwSTREAMMEMORY,
    rwSTREAMCUSTOM
} RwStreamType;

typedef enum RwStreamAccessType {
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD,
    rwSTREAMWRITE,
    rwSTREAMAPPEND
} RwStreamAccessType;

typedef struct RwStreamFile {
    void *fpFile;
} RwStreamFile;

typedef struct RwStreamMemory {
    RwUInt32 position;
    RwUInt32 nSize;
    RwUInt8 *memBlock;
} RwStreamMemory;

typedef struct RwStreamCustom {
    RwBool   (*sfnclose)(void *data);
    RwUInt32 (*sfnread)(void *data, void *buffer, RwUInt32 length);
    RwBool   (*sfnwrite)(void *data, const void *buffer, RwUInt32 length);
    RwBool   (*sfnskip)(void *data, RwUInt32 offset);
    void     *data;
} RwStreamCustom;

struct RwStream {
    RwStreamType       type;        /* +0x00 */
    RwStreamAccessType accessType;  /* +0x04 */
    RwInt32            position;    /* +0x08, not used by the functions that are left; a memory stream has its own */
    union {
        RwStreamFile   file;
        RwStreamMemory memory;
        RwStreamCustom custom;
    } Type;                         /* +0x0C */
    RwBool             rwOwned;     /* +0x20, from the module's free list */
};                                  /* 0x24 */

RwUInt32  RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length);
RwStream *RwStreamWrite(RwStream *stream, const void *buffer, RwUInt32 length);
RwStream *RwStreamSkip(RwStream *stream, RwUInt32 offset);

/* ---- chunks ------------------------------------------------------------------------------------------------------- */

#define rwID_STRUCT 1

/* Every chunk starts with its type, its length and the version of the library that wrote it. */
RwStream *_rwStreamWriteVersionedChunkHeader(RwStream *stream, RwInt32 type, RwInt32 size, RwUInt32 version, RwUInt32 buildNum);
RwBool    _rwStreamReadChunkHeader(RwStream *stream, RwUInt32 *type, RwUInt32 *length, RwUInt32 *version, RwUInt32 *buildNum);
RwBool    RwStreamFindChunk(RwStream *stream, RwUInt32 type, RwUInt32 *lengthOut, RwUInt32 *versionOut);
RwStream *RwStreamWriteInt32(RwStream *stream, const RwInt32 *ints, RwUInt32 numBytes);
RwStream *RwStreamReadInt32(RwStream *stream, RwInt32 *ints, RwUInt32 numBytes);

#endif
