/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/resmem.c: the heap inside the resource arena.
 *
 * Blocks lie one behind the other, each behind a head of 32 bytes, and are chained in address order; a block that becomes free
 * is joined with free neighbours at once.
 */
// RWMATCH-FLAGS: /O2 /Ob1 /G6 /arch:SSE
// /Ob2, the flag of the other files, would inline ResHeapSplitBlock into its only caller _rwResHeapAlloc. Either this file was
// built with /Ob1 or a function that the linker dropped called it as well.
#include "renderware/rwresmem.h"

// GLOBAL: 0x0036D168
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/resmem.c#1 $";

#define rwRESHEAPALIGN(x)       (((x) + 31) & ~31)
#define rwRESHEAPBLOCKUSED      1

typedef struct RwResHeapBlock RwResHeapBlock;

struct RwResHeap {
    RwResHeapBlock *firstBlock;     /* +0x00 */
    RwResHeapBlock *firstFree;      /* +0x04 */
};

struct RwResHeapBlock {
    RwResHeap      *heap;           /* +0x00 */
    RwResHeapBlock *next;           /* +0x04 */
    RwResHeapBlock *prev;           /* +0x08 */
    RwUInt32        size;           /* +0x0C, without this head */
    RwUInt32        flags;          /* +0x10 */
    RwUInt32        pad[3];
};                                  /* 0x20 */

#define rwResHeapBlockIsFree(b) (~(b)->flags & rwRESHEAPBLOCKUSED)

/* cuts a block at `size` bytes and makes the rest a free block, joined with a free one behind it */
// FUNCTION: 0x001E86B0
static void ResHeapSplitBlock(RwResHeapBlock *block, RwUInt32 size)
{
    RwResHeapBlock *next = block->next;
    RwResHeapBlock *rest = (RwResHeapBlock *)((RwUInt8 *)block + size + sizeof(RwResHeapBlock));

    if (next && rwResHeapBlockIsFree(next)) {
        rest->next = next->next;
        rest->size = block->next->size + (block->size - size);
    } else {
        rest->next = next;
        rest->size = block->size - size - sizeof(RwResHeapBlock);
    }
    block->next = rest;
    rest->flags = 0;
    rest->prev = block;
    if (rest->next) {
        rest->next->prev = rest;
    }
    block->size = size;
    rest->heap = block->heap;
}

// FUNCTION: 0x001E8710
RwBool _rwResHeapInit(RwResHeap *heap, RwUInt32 size)
{
    RwResHeapBlock *block = (RwResHeapBlock *)rwRESHEAPALIGN((RwUInt32)(heap + 1));
    RwUInt32 end = ((RwUInt32)heap + size) & ~31;
    RwInt32 room = end - (RwUInt32)block - sizeof(RwResHeapBlock);

    if (room < (RwInt32)sizeof(RwResHeapBlock)) {
        return FALSE;
    }
    block->heap = heap;
    block->next = NULL;
    block->prev = NULL;
    block->flags = 0;
    block->size = room;
    heap->firstBlock = block;
    heap->firstFree = block;
    return TRUE;
}

// FUNCTION: 0x001E8760
RwBool _rwResHeapClose(RwResHeap *heap)
{
    return TRUE;
}

// FUNCTION: 0x001E8770
void _rwResHeapFree(void *memory)
{
    RwResHeapBlock *block = (RwResHeapBlock *)memory - 1;
    RwResHeap      *heap = block->heap;
    RwResHeapBlock *prev = block->prev;
    RwResHeapBlock *next = block->next;

    block->flags = 0;
    if (!heap->firstFree || block < heap->firstFree) {
        heap->firstFree = block;
    }
    if (prev && rwResHeapBlockIsFree(prev)) {
        prev->next = next;
        if (next) {
            next->prev = prev;
        }
        prev->size += block->size + sizeof(RwResHeapBlock);
        block = prev;
    }
    if (next && rwResHeapBlockIsFree(next)) {
        block->next = next->next;
        if (next->next) {
            next->next->prev = block;
        }
        block->size += next->size + sizeof(RwResHeapBlock);
    }
}

/* takes the first free block that is large enough, and cuts it only when more than a head's length is left behind the new head */
// FUNCTION: 0x001E87F0
void *_rwResHeapAlloc(RwResHeap *heap, RwUInt32 size)
{
    RwUInt32 blockSize = rwRESHEAPALIGN(size);
    RwResHeapBlock *found = NULL;
    RwResHeapBlock *block;

    for (block = heap->firstFree; block && !found; block = block->next) {
        if (rwResHeapBlockIsFree(block) && block->size >= blockSize) {
            found = block;
        }
    }
    if (!found) {
        return NULL;
    }
    if (found->size > blockSize + 2 * sizeof(RwResHeapBlock)) {
        ResHeapSplitBlock(found, blockSize);
    }
    if (found == heap->firstFree) {
        do {
            heap->firstFree = heap->firstFree->next;
        } while (heap->firstFree && (heap->firstFree->flags & rwRESHEAPBLOCKUSED));
    }
    found->flags = rwRESHEAPBLOCKUSED;
    return found + 1;
}
