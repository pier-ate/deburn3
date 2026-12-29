/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/bastream.c: streams over files, memory and the caller's own functions.
 *
 * Opening and closing a stream are not in the game, so the module's free list of streams never gives one out.
 */
#include "renderware/rwstream.h"
#include <string.h>

// GLOBAL: 0x0036C858
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/bastream.c#1 $";

#define E_RW_EOF                 ((RwInt32)0x00000005)
#define E_RW_INVSTREAMTYPE       ((RwInt32)0x0000000E)
#define E_RW_READFAILED          ((RwInt32)0x8000001A)
#define E_RW_WRITEFAILED         ((RwInt32)0x8000001C)

/* a memory stream that is written to grows by at least this much */
#define rwSTREAMMEMORYBLOCK 512

// GLOBAL: 0x003C0B28
static RwInt32 streamFreeListBlockSize = 16;
// GLOBAL: 0x003C0B2C
static RwInt32 streamFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041AB88
static RwModuleInfo streamModule;
// GLOBAL: 0x0041AB90
static RwFreeList streamFreeListStorage;

#define STREAMFREELIST (*RWPLUGINOFFSET(RwFreeList *, RwEngineInstance, streamModule.globalsOffset))

// FUNCTION: 0x001DEA10
void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    streamModule.globalsOffset = offset;
    STREAMFREELIST = RwFreeListCreateAndPreallocateSpace(sizeof(RwStream), streamFreeListBlockSize, 4,
                                                         streamFreeListPreallocBlocks, &streamFreeListStorage,
                                                         rwMEMHINTDUR_GLOBAL | rwID_STREAMMODULE);
    if (!STREAMFREELIST) {
        return NULL;
    }
    streamModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001DEA60
void *_rwStreamModuleClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (STREAMFREELIST) {
        RwFreeListDestroy(STREAMFREELIST);
    }
    streamModule.numInstances--;
    return instance;
}

/* the number of bytes read; fewer than asked for at the end */
// FUNCTION: 0x001DEA90
RwUInt32 RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length)
{
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void    *file = stream->Type.file.fpFile;
        RwUInt32 bytesRead = RwFread(buffer, 1, length, file);

        if (bytesRead != length) {
            if (RwFeof(file)) {
                RWERROR((E_RW_EOF));
            } else {
                RWERROR((E_RW_READFAILED));
            }
        }
        return bytesRead;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory *mem = &stream->Type.memory;

        if (length > mem->nSize - mem->position) {
            length = mem->nSize - mem->position;
            RWERROR((E_RW_EOF));
        }
        memcpy(buffer, &mem->memBlock[mem->position], length);
        mem->position += length;
        return length;
    }
    case rwSTREAMCUSTOM:
        return stream->Type.custom.sfnread(stream->Type.custom.data, buffer, length);
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return 0;
    }
}

// FUNCTION: 0x001DEBE0
RwStream *RwStreamWrite(RwStream *stream, const void *buffer, RwUInt32 length)
{
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void *file = stream->Type.file.fpFile;

        if (RwFwrite(buffer, 1, length, file) != length) {
            RWERROR((E_RW_WRITEFAILED));
            return NULL;
        }
        return stream;
    }
    case rwSTREAMMEMORY: {
        RwUInt32 position;

        if (!stream->Type.memory.memBlock) {
            stream->Type.memory.memBlock =
                (RwUInt8 *)RwMalloc(rwSTREAMMEMORYBLOCK, rwMEMHINTDUR_EVENT | rwID_STREAMMODULE);
            if (!stream->Type.memory.memBlock) {
                RWERROR((E_RW_NOMEM, rwSTREAMMEMORYBLOCK));
                return NULL;
            }
            stream->Type.memory.nSize = rwSTREAMMEMORYBLOCK;
        }
        if (stream->Type.memory.nSize - stream->Type.memory.position < length) {
            RwUInt32 newSize;
            RwUInt8 *newBlock;

            if (length < rwSTREAMMEMORYBLOCK) {
                newSize = stream->Type.memory.nSize + rwSTREAMMEMORYBLOCK;
            } else {
                newSize = stream->Type.memory.nSize + length;
            }
            newBlock = (RwUInt8 *)RwRealloc(stream->Type.memory.memBlock, newSize,
                                            rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_STREAMMODULE);
            if (!newBlock) {
                RWERROR((E_RW_NOMEM, newSize - stream->Type.memory.nSize));
                return NULL;
            }
            stream->Type.memory.memBlock = newBlock;
            stream->Type.memory.nSize = newSize;
        }
        position = stream->Type.memory.position;
        memcpy(stream->Type.memory.memBlock + position, buffer, length);
        stream->Type.memory.position += length;
        return stream;
    }
    case rwSTREAMCUSTOM:
        if (!stream->Type.custom.sfnwrite(stream->Type.custom.data, buffer, length)) {
            return NULL;
        }
        return stream;
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return NULL;
    }
}

// FUNCTION: 0x001DEDA0
RwStream *RwStreamSkip(RwStream *stream, RwUInt32 offset)
{
    if (offset == 0) {
        return stream;
    }
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void *file = stream->Type.file.fpFile;

        if (RwFseek(file, offset, rwSEEKCUR)) {
            if (RwFeof(file)) {
                RWERROR((E_RW_EOF));
            }
            return NULL;
        }
        return stream;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory *mem = &stream->Type.memory;

        if (mem->position + offset > mem->nSize) {
            mem->position = mem->nSize;
            RWERROR((E_RW_EOF));
            return NULL;
        }
        mem->position += offset;
        return stream;
    }
    case rwSTREAMCUSTOM:
        if (!stream->Type.custom.sfnskip(stream->Type.custom.data, offset)) {
            return NULL;
        }
        return stream;
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return NULL;
    }
}
