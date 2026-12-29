/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbmemory.c: memory the graphics processor reads. The driver takes large
 * pieces of physical memory ("chunks" here), hands out parts of them for vertex buffers and pixels, and keeps a list of the vertex
 * buffers made for one use, to use them again when the processor has read them.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include "renderware/xbdriver.h"

// GLOBAL: 0x0036CD18
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbmemory.c#1 $";

/* a chunk, or a free part of one; addresses are physical */
typedef struct RwXbMemoryBlock RwXbMemoryBlock;
struct RwXbMemoryBlock {
    RwUInt32         address;
    RwUInt32         size;
    RwXbMemoryBlock *next;              /* +0x08 */
    RwXbMemoryBlock *prev;              /* +0x0C */
};                                      /* 0x10 */

/* in front of each piece handed out */
typedef struct RwXbMemoryHead {
    RwUInt32 address;                   /* where it really begins: alignment may leave room in front */
    RwUInt32 size;                      /* from there on */
} RwXbMemoryHead;

/* a vertex buffer made for one use */
typedef struct RwXbVertexBufferEntry RwXbVertexBufferEntry;
struct RwXbVertexBufferEntry {
    D3DVertexBuffer       *vertexBuffer;
    RwUInt32               size;
    RwXbVertexBufferEntry *next;        /* +0x08 */
    RwXbVertexBufferEntry *prev;        /* +0x0C */
};                                      /* 0x10 */

/* the address under which the program sees physical memory; what is allocated here is write combined, not cached, whatever the name says */
#define CACHEDADDRESS(physical) ((RwUInt32)(physical) | 0x80000000)
#define PHYSICALADDRESS(address) ((RwUInt32)(address) & 0x7FFFFFFF)

#define MEMHINT (rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE)

/* a block out of a list whose first one is `list`, and into it as the first */
#define UNLINK(list, block)                                 \
    do {                                                    \
        if ((block)->prev) {                                \
            (block)->prev->next = (block)->next;            \
        }                                                   \
        if ((block)->next) {                                \
            (block)->next->prev = (block)->prev;            \
        }                                                   \
        if ((list) == (block)) {                            \
            (list) = (block)->next;                         \
        }                                                   \
    } while (0)

#define LINKFIRST(list, block)                              \
    do {                                                    \
        (block)->next = (list);                             \
        (block)->prev = NULL;                               \
        if (list) {                                         \
            (list)->prev = (block);                         \
        }                                                   \
        (list) = (block);                                   \
    } while (0)

/* a vertex buffer's entry out of its list */
#define UNLINKVERTEXBUFFER(entry)                           \
    do {                                                    \
        if ((entry)->next) {                                \
            (entry)->next->prev = (entry)->prev;            \
        }                                                   \
        if ((entry)->prev) {                                \
            (entry)->prev->next = (entry)->next;            \
        }                                                   \
        if (vertexBuffers == (entry)) {                     \
            vertexBuffers = (entry)->next;                  \
        }                                                   \
    } while (0)

/* the largest free block should be the first */
#define MAKEFIRSTIFLARGEST(block)                                           \
    do {                                                                    \
        if (freeBlocks != (block) && freeBlocks->size < (block)->size) {    \
            if ((block)->prev) {                                            \
                (block)->prev->next = (block)->next;                        \
            }                                                               \
            if ((block)->next) {                                            \
                (block)->next->prev = (block)->prev;                        \
            }                                                               \
            (block)->next = freeBlocks;                                     \
            (block)->prev = NULL;                                           \
            freeBlocks->prev = (block);                                     \
            freeBlocks = (block);                                           \
        }                                                                   \
    } while (0)

/* neither set as a stream's source nor still to be read */
#define ISIDLE(vertexBuffer)                                                \
    (!((vertexBuffer)->Common & D3DCOMMON_INTREFCOUNT_MASK) &&              \
     (!(vertexBuffer)->Lock || !D3DDevice_IsFencePending((vertexBuffer)->Lock)))

// GLOBAL: 0x0041AD28
static RwFreeList vertexBufferFreeList = {0};
// GLOBAL: 0x0041AD4C
static RwFreeList vertexBufferEntryFreeList = {0};
// GLOBAL: 0x0041AD70
static RwFreeList chunkFreeList = {0};
// GLOBAL: 0x0041AD94
static RwFreeList blockFreeList = {0};
// GLOBAL: 0x0041ADB8
RwXbMemoryBlock *freeBlocks = NULL;
// GLOBAL: 0x0041ADBC
RwXbMemoryBlock *chunks = NULL;
// GLOBAL: 0x0041ADC0
static RwXbVertexBufferEntry *vertexBuffers = NULL;
/* the one RwXbVertexBufferLockDynamic gave out last */
// GLOBAL: 0x0041ADC4
static D3DVertexBuffer *currentVertexBuffer = NULL;

// GLOBAL: 0x003C0BB4
static RwUInt32 chunkSize = 256 * 1024;
// GLOBAL: 0x003C0BB8
static RwInt32 blockEntriesPerBlock = 256;
// GLOBAL: 0x003C0BBC
static RwInt32 blockPreallocBlocks = 1;
// GLOBAL: 0x003C0BC0
static RwInt32 chunkEntriesPerBlock = 128;
// GLOBAL: 0x003C0BC4
static RwInt32 chunkPreallocBlocks = 1;
// GLOBAL: 0x003C0BC8
static RwInt32 vertexBufferEntriesPerBlock = 341;
// GLOBAL: 0x003C0BCC
static RwInt32 vertexBufferPreallocBlocks = 1;
// GLOBAL: 0x003C0BD0
static RwInt32 vertexBufferEntryEntriesPerBlock = 256;
// GLOBAL: 0x003C0BD4
static RwInt32 vertexBufferEntryPreallocBlocks = 1;

// FUNCTION: 0x001E3B40
RwBool _rwXbMemoryOpen(void)
{
    RwFreeListCreateAndPreallocateSpace(sizeof(RwXbMemoryBlock), blockEntriesPerBlock, sizeof(RwUInt32), blockPreallocBlocks,
                                        &blockFreeList, rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE);
    RwFreeListCreateAndPreallocateSpace(sizeof(RwXbMemoryBlock), chunkEntriesPerBlock, sizeof(RwUInt32), chunkPreallocBlocks,
                                        &chunkFreeList, rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE);
    RwFreeListCreateAndPreallocateSpace(sizeof(D3DVertexBuffer), vertexBufferEntriesPerBlock, sizeof(RwUInt32),
                                        vertexBufferPreallocBlocks, &vertexBufferFreeList,
                                        rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE);
    RwFreeListCreateAndPreallocateSpace(sizeof(RwXbVertexBufferEntry), vertexBufferEntryEntriesPerBlock, sizeof(RwUInt32),
                                        vertexBufferEntryPreallocBlocks, &vertexBufferEntryFreeList,
                                        rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE);
    return TRUE;
}

/* The piece goes together with the free blocks next to it, and a chunk that is free as a whole goes back to the system. */
// FUNCTION: 0x001E3BD0
void _rwXbMemoryFree(void *mem)
{
    const RwXbMemoryHead *head = (const RwXbMemoryHead *)CACHEDADDRESS(mem) - 1;
    RwUInt32 address = head->address;
    RwUInt32 size = head->size;
    RwUInt32 end = address + size;
    RwBool isBefore = FALSE;            /* the free block found lies in front of the piece, not behind it */
    RwXbMemoryBlock *block = freeBlocks;

    while (block) {
        if (block->address + block->size == address) {
            isBefore = TRUE;
            break;
        }
        if (end == block->address) {
            isBefore = FALSE;
            break;
        }
        block = block->next;
    }

    if (block) {
        do {
            RwXbMemoryBlock *chunk;
            RwXbMemoryBlock *merged;

            if (isBefore) {
                block->size += size;
            } else {
                block->address = address;
                block->size += size;
            }
            MAKEFIRSTIFLARGEST(block);

            do {
                chunk = chunks;
                while (chunk) {
                    if (chunk->size <= block->size && (chunk->address == block->address ||
                                                       chunk->address + chunk->size == block->address + block->size)) {
                        break;
                    }
                    chunk = chunk->next;
                }
                if (!chunk) {
                    break;
                }
                if (chunk->address == block->address && chunk->size == block->size) {
                    UNLINK(freeBlocks, block);
                    RwFreeListFree(&blockFreeList, block);
                    block = NULL;
                } else if (chunk->address == block->address && chunk->size < block->size) {
                    block->address += chunk->size;
                    block->size -= chunk->size;
                } else if (chunk->address + chunk->size == block->address + block->size) {
                    block->size -= chunk->size;
                }
                XPhysicalFree((void *)CACHEDADDRESS(chunk->address));
                UNLINK(chunks, chunk);
                RwFreeListFree(&chunkFreeList, chunk);
            } while (block);

            if (block) {
                /* the grown block may now touch another one */
                merged = block;
                address = merged->address;
                size = merged->size;
                end = address + size;
                block = freeBlocks;
                while (block) {
                    if (block->address + block->size == address) {
                        isBefore = TRUE;
                        break;
                    }
                    if (end == block->address) {
                        isBefore = FALSE;
                        break;
                    }
                    block = block->next;
                }
                if (block) {
                    UNLINK(freeBlocks, merged);
                    RwFreeListFree(&blockFreeList, merged);
                }
            }
        } while (block);
    } else {
        block = (RwXbMemoryBlock *)RwFreeListAlloc(&blockFreeList, MEMHINT);
        block->address = address;
        block->size = size;
        if (freeBlocks && freeBlocks->size >= size) {
            block->next = freeBlocks->next;
            block->prev = freeBlocks;
            freeBlocks->next = block;
            if (block->next) {
                block->next->prev = block;
            }
        } else {
            LINKFIRST(freeBlocks, block);
        }
    }
}

// FUNCTION: 0x001E3E60
void RwXbVertexBufferDestroy(D3DVertexBuffer *vertexBuffer)
{
    if (vertexBuffer->Common & D3DCOMMON_D3DCREATED) {
        D3DResource_Release((D3DResource *)vertexBuffer);
    } else {
        if (vertexBuffer->Common & D3DCOMMON_INTREFCOUNT_MASK) {
            D3DDevice_SetStreamSource(0, NULL, 0);
            if (vertexBuffer->Common & D3DCOMMON_INTREFCOUNT_MASK) {
                D3DDevice_SetStreamSource(1, NULL, 0);
            }
        }
        D3DResource_BlockUntilNotBusy((D3DResource *)vertexBuffer);
        _rwXbMemoryFree((void *)vertexBuffer->Data);
        RwFreeListFree(&vertexBufferFreeList, vertexBuffer);
    }
}

// FUNCTION: 0x001E3EC0
void _rwXbVertexBuffersClose(void)
{
    while (vertexBuffers) {
        RwXbVertexBufferEntry *next = vertexBuffers->next;

        RwXbVertexBufferDestroy(vertexBuffers->vertexBuffer);
        RwFreeListFree(&vertexBufferEntryFreeList, vertexBuffers);
        vertexBuffers = next;
    }
    RwFreeListDestroy(&vertexBufferEntryFreeList);
    currentVertexBuffer = NULL;
}

/* Destroys vertex buffers of the list until `size` bytes are free: the idle ones, and with `force` then any, waiting for the processor.
   Returns the bytes that became free. */
// FUNCTION: 0x001E3F70
RwUInt32 _rwXbVertexBuffersFree(RwUInt32 size, RwBool force)
{
    RwUInt32 freed = 0;

    if (vertexBuffers) {
        RwXbVertexBufferEntry *entry = vertexBuffers;

        while (entry) {
            D3DVertexBuffer *vertexBuffer = entry->vertexBuffer;
            RwXbVertexBufferEntry *next = entry->next;

            if (ISIDLE(vertexBuffer)) {
                if (currentVertexBuffer == vertexBuffer) {
                    currentVertexBuffer = NULL;
                }
                RwXbVertexBufferDestroy(vertexBuffer);
                UNLINKVERTEXBUFFER(entry);
                freed += entry->size;
                RwFreeListFree(&vertexBufferEntryFreeList, entry);
                if (freed >= size) {
                    return freed;
                }
            }
            entry = next;
        }

        if (force) {
            entry = vertexBuffers;
            while (entry) {
                RwXbVertexBufferEntry *next = entry->next;

                if (currentVertexBuffer == entry->vertexBuffer) {
                    currentVertexBuffer = NULL;
                }
                RwXbVertexBufferDestroy(entry->vertexBuffer);
                UNLINKVERTEXBUFFER(entry);
                freed += entry->size;
                RwFreeListFree(&vertexBufferEntryFreeList, entry);
                if (freed >= size) {
                    return freed;
                }
                entry = next;
            }
        }
    }
    return freed;
}

/* at the end of the list: the oldest are looked at first */
// FUNCTION: 0x001E40A0
void _rwXbVertexBufferAppend(D3DVertexBuffer *vertexBuffer, RwUInt32 size)
{
    RwXbVertexBufferEntry *entry = (RwXbVertexBufferEntry *)RwFreeListAlloc(&vertexBufferEntryFreeList, MEMHINT);
    RwXbVertexBufferEntry *last;

    entry->vertexBuffer = vertexBuffer;
    entry->size = size;

    last = vertexBuffers;
    while (last && last->next) {
        last = last->next;
    }
    entry->next = NULL;
    entry->prev = last;
    if (last) {
        last->next = entry;
    }
    if (!vertexBuffers) {
        vertexBuffers = entry;
    }
}

// FUNCTION: 0x001E4100
void RwXbVertexBufferSetStreamSource(RwUInt32 stride)
{
    D3DDevice_SetStreamSource(0, currentVertexBuffer, stride);
}

// FUNCTION: 0x001E4120
void _rwXbMemoryClose(void)
{
    _rwXbVertexBuffersClose();

    while (freeBlocks) {
        RwXbMemoryBlock *next = freeBlocks->next;

        RwFreeListFree(&blockFreeList, freeBlocks);
        freeBlocks = next;
    }
    while (chunks) {
        RwXbMemoryBlock *next = chunks->next;

        if (chunks->address) {
            XPhysicalFree((void *)CACHEDADDRESS(chunks->address));
        }
        RwFreeListFree(&chunkFreeList, chunks);
        chunks = next;
    }

    RwFreeListDestroy(&chunkFreeList);
    RwFreeListDestroy(&blockFreeList);
    RwFreeListDestroy(&vertexBufferFreeList);
}

/* Takes the first free block with room, else a new chunk; without memory for that, all vertex buffers for one use and the empty blocks of
   the free lists go, and smaller chunks are tried. Every call first destroys idle vertex buffers for one use, up to `size` bytes.
   The result is a physical address, or NULL; `alignment` is a power of two */
// FUNCTION: 0x001E41B0
void *_rwXbMemoryAlloc(RwUInt32 size, RwUInt32 alignment)
{
    RwXbMemoryBlock *block;
    RwXbMemoryHead *head;
    RwUInt32 address;

    alignment--;
    _rwXbVertexBuffersFree(size, FALSE);

    block = freeBlocks;
    while (block) {
        if (block->size > size) {
            address = (block->address + sizeof(RwXbMemoryHead) + alignment) & ~alignment;
            if (block->address + block->size >= address + size) {
                break;
            }
        }
        block = block->next;
    }

    if (!block) {
        RwBool isRetry = FALSE;
        RwBool isLarge = FALSE;         /* the piece needs a chunk of its own size */
        RwXbMemoryBlock *chunk;

        block = (RwXbMemoryBlock *)RwFreeListAlloc(&blockFreeList, MEMHINT);
        block->size = chunkSize;
        for (;;) {
            if (block->size < size + alignment + sizeof(RwXbMemoryHead)) {
                block->size = (size + alignment + sizeof(RwXbMemoryHead) + 0xFFF) & ~0xFFF;
                isLarge = TRUE;
            }
            block->address = PHYSICALADDRESS(XPhysicalAlloc(block->size, MAXULONG_PTR, 0, PAGE_READWRITE | PAGE_WRITECOMBINE));
            if (!block->address) {
                if (!isRetry) {
                    _rwXbVertexBuffersFree(block->size, TRUE);
                    RwFreeListPurgeAllFreeLists();
                    isRetry = TRUE;
                    continue;
                }
                if (!isLarge) {
                    block->size >>= 1;
                    continue;
                }
                RwFreeListFree(&blockFreeList, block);
                return NULL;
            }
            break;
        }
        LINKFIRST(freeBlocks, block);

        chunk = (RwXbMemoryBlock *)RwFreeListAlloc(&chunkFreeList, MEMHINT);
        chunk->address = block->address;
        chunk->size = block->size;
        LINKFIRST(chunks, chunk);

        address = (block->address + sizeof(RwXbMemoryHead) + alignment) & ~alignment;
    }

    head = (RwXbMemoryHead *)CACHEDADDRESS(address - sizeof(RwXbMemoryHead));
    if (address - block->address - sizeof(RwXbMemoryHead) > 256) {
        /* what is free in front stays a block; it goes behind the larger ones */
        RwXbMemoryBlock *front = (RwXbMemoryBlock *)RwFreeListAlloc(&blockFreeList, MEMHINT);
        RwXbMemoryBlock *prev;

        front->address = block->address;
        front->size = address - block->address - sizeof(RwXbMemoryHead);
        prev = block;
        while (prev->next && prev->next->size > front->size) {
            prev = prev->next;
        }
        front->next = prev->next;
        if (front->next) {
            front->next->prev = front;
        }
        front->prev = prev;
        prev->next = front;

        head->address = address - sizeof(RwXbMemoryHead);
        head->size = size + sizeof(RwXbMemoryHead);
    } else {
        head->address = block->address;
        head->size = address - block->address + size;
    }

    if (block->address + block->size > address + size) {
        block->size = block->address + block->size - address - size;
        block->address = address + size;
        MAKEFIRSTIFLARGEST(block);
    } else {
        block->size = 0;
        UNLINK(freeBlocks, block);
        RwFreeListFree(&blockFreeList, block);
    }
    return (void *)address;
}

// FUNCTION: 0x001E4460
D3DVertexBuffer *RwXbVertexBufferCreate(RwUInt32 size)
{
    D3DVertexBuffer *vertexBuffer = (D3DVertexBuffer *)RwFreeListAlloc(&vertexBufferFreeList, MEMHINT);

    vertexBuffer->Data = (DWORD)_rwXbMemoryAlloc((size + 31) & ~31, 1);
    vertexBuffer->Lock = 0;
    vertexBuffer->Common = D3DCOMMON_TYPE_VERTEXBUFFER | 1;
    if (!vertexBuffer->Data) {
        RwFreeListFree(&vertexBufferFreeList, vertexBuffer);
        RWERROR((2, "Failed to create a vertex buffer."));
        return NULL;
    }
    return vertexBuffer;
}

/*
 * Memory for the vertices of one drawing call, which RwXbVertexBufferSetStreamSource then sets: the idle vertex buffer that fits
 * best, or a new one. One fits if it is less than twice as large as asked for. The other idle ones met on the way are destroyed; the
 * search ends at one with at most 32 bytes to spare.
 */
// FUNCTION: 0x001E44E0
BYTE *RwXbVertexBufferLockDynamic(RwUInt32 size)
{
    RwXbVertexBufferEntry *entry;
    RwXbVertexBufferEntry *best;
    RwInt32 bestSpare;

    currentVertexBuffer = NULL;
    bestSpare = 0x7FFFFFFF;
    entry = vertexBuffers;
    best = NULL;
    while (entry) {
        RwXbVertexBufferEntry *next = entry->next;
        D3DVertexBuffer *vertexBuffer = entry->vertexBuffer;

        if (ISIDLE(vertexBuffer)) {
            RwInt32 spare = entry->size - size;

            if (spare >= 0 && spare < (RwInt32)size && spare < bestSpare) {
                if (best) {
                    RwXbVertexBufferDestroy(best->vertexBuffer);
                    UNLINKVERTEXBUFFER(best);
                    RwFreeListFree(&vertexBufferEntryFreeList, best);
                }
                best = entry;
                bestSpare = spare;
                if (spare <= 32) {
                    break;
                }
            } else {
                RwXbVertexBufferDestroy(vertexBuffer);
                UNLINKVERTEXBUFFER(entry);
                RwFreeListFree(&vertexBufferEntryFreeList, entry);
            }
        }
        entry = next;
    }

    if (!best) {
        do {
            currentVertexBuffer = RwXbVertexBufferCreate(size);
        } while (!currentVertexBuffer && _rwXbVertexBuffersFree(size, TRUE) > 0);
        if (!currentVertexBuffer) {
            return NULL;
        }
        _rwXbVertexBufferAppend(currentVertexBuffer, size);
    } else {
        currentVertexBuffer = best->vertexBuffer;
    }
    return D3DVertexBuffer_Lock2(currentVertexBuffer, 0);
}

/*
 * To write a vertex buffer anew while the processor may still read it: the header gets the memory of a new one, and the old
 * memory goes to the list. Without memory for that the processor has to finish first.
 */
// FUNCTION: 0x001E46D0
BYTE *RwXbVertexBufferLockDiscard(D3DVertexBuffer *vertexBuffer, RwUInt32 size)
{
    D3DVertexBuffer *replacement = RwXbVertexBufferCreate(size);

    if (replacement) {
        BYTE *data = D3DVertexBuffer_Lock2(replacement, 0);
        D3DVertexBuffer old;

        if (vertexBuffer->Common & D3DCOMMON_INTREFCOUNT_MASK) {
            D3DDevice_SetStreamSource(0, NULL, 0);
            if (vertexBuffer->Common & D3DCOMMON_INTREFCOUNT_MASK) {
                D3DDevice_SetStreamSource(1, NULL, 0);
            }
        }
        old = *vertexBuffer;
        *vertexBuffer = *replacement;
        *replacement = old;
        _rwXbVertexBufferAppend(replacement, size);
        return data;
    }
    return D3DVertexBuffer_Lock2(vertexBuffer, 0);
}
