/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/p2heap.c: a heap of super blocks for the pipelines.
 */
#include "renderware/rxheap.h"

// GLOBAL: 0x0036D1B0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/p2heap.c#1 $";

#define rwID_HEAPMODULE 0x0409

#define HEAPFREEBLOCKSTEP 32            /* the list of free blocks grows by this many */
#define HEAPMINSIZE       0x400
#define HEAPMINSUPERBLOCK 0x80
#define HEAPSUPERBLOCKALIGN 128

// FUNCTION: 0x001E8880
static RxHeapFreeBlock *HeapFreeBlocksNewEntry(RxHeap *heap)
{
    RxHeapFreeBlock *freeBlocks = heap->freeBlocks;
    RwUInt32 used = heap->entriesUsed;

    if (heap->entriesAlloced <= used) {
        freeBlocks = (RxHeapFreeBlock *)RwRealloc(heap->freeBlocks,
                                                  (heap->entriesAlloced += HEAPFREEBLOCKSTEP) * sizeof(RxHeapFreeBlock),
                                                  rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rwID_HEAPMODULE);
        if (freeBlocks == NULL) {
            RWERROR((E_RW_NOMEM, heap->entriesAlloced * sizeof(RxHeapFreeBlock)));
            heap->entriesAlloced -= HEAPFREEBLOCKSTEP;
        } else {
            if (freeBlocks != heap->freeBlocks && used > 0) {
                /* the list moved: each free block refers to its entry */
                RxHeapFreeBlock *entry = freeBlocks;

                do {
                    entry->ptr->freeEntry = entry;
                    entry++;
                } while (--used);
            }
            heap->freeBlocks = freeBlocks;
        }
    }
    if (freeBlocks != NULL) {
        freeBlocks += heap->entriesUsed++;
    }
    return freeBlocks;
}

/* one free block between two empty ones, joined to the super block in front */
// FUNCTION: 0x001E8920
static RwBool HeapSuperBlockReset(RxHeapSuperBlock *superBlock, RxHeapSuperBlock *prev, RxHeap *heap)
{
    RxHeapFreeBlock *freeEntry = HeapFreeBlocksNewEntry(heap);

    if (freeEntry != NULL) {
        RxHeapBlock *first = (RxHeapBlock *)superBlock->start;
        RxHeapBlock *freeBlock = first + 1;
        RxHeapBlock *last = (RxHeapBlock *)((RwUInt8 *)superBlock->start + superBlock->size - sizeof(RxHeapBlock));

        first->prev = NULL;
        first->next = NULL;
        first->size = 0;
        first->freeEntry = NULL;
        *last = *first;

        first->next = freeBlock;
        freeBlock->prev = first;
        freeBlock->next = last;
        last->prev = freeBlock;
        freeBlock->size = (RwUInt8 *)last - ((RwUInt8 *)freeBlock + sizeof(RxHeapBlock));
        freeBlock->freeEntry = freeEntry;
        freeEntry->ptr = freeBlock;
        freeEntry->size = freeBlock->size;

        if (prev != NULL) {
            RxHeapBlock *prevLast = (RxHeapBlock *)((RwUInt8 *)prev->start + prev->size - sizeof(RxHeapBlock));

            prevLast->next = first;
            first->prev = prevLast;
        }
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001E89A0
RwBool _rxHeapReset(RxHeap *heap)
{
    RxHeapSuperBlock *prev = NULL;
    RxHeapSuperBlock *superBlock;

    heap->entriesUsed = 0;

    /* the later super blocks first, the first one last */
    superBlock = heap->head->next;
    while (superBlock != NULL) {
        if (!HeapSuperBlockReset(superBlock, prev, heap)) {
            return FALSE;
        }
        if (prev == NULL) {
            heap->headBlock = (RxHeapBlock *)superBlock->start;
        }
        prev = superBlock;
        superBlock = superBlock->next;
    }

    superBlock = heap->head;
    if (!HeapSuperBlockReset(superBlock, prev, heap)) {
        return FALSE;
    }
    if (prev == NULL) {
        heap->headBlock = (RxHeapBlock *)superBlock->start;
    }
    heap->dirty = FALSE;
    return TRUE;
}

// FUNCTION: 0x001E8A10
void RxHeapDestroy(RxHeap *heap)
{
    if (heap != NULL) {
        RxHeapSuperBlock *superBlock;

        if (heap->freeBlocks != NULL) {
            RwFree(heap->freeBlocks);
            heap->freeBlocks = NULL;
        }
        superBlock = heap->head;
        while (superBlock != NULL) {
            RxHeapSuperBlock *next = superBlock->next;

            RwFree(superBlock);
            superBlock = next;
        }
        RwFree(heap);
    }
}

static RxHeapSuperBlock *HeapSuperBlockCreate(RwUInt32 size)
{
    RxHeapSuperBlock *superBlock = (RxHeapSuperBlock *)RwMalloc(size + sizeof(RxHeapSuperBlock) + (HEAPSUPERBLOCKALIGN - 1),
                                                                rwMEMHINTDUR_GLOBAL | rwMEMHINTFLAG_RESIZABLE | rwID_HEAPMODULE);

    if (superBlock != NULL) {
        superBlock->start = (void *)(((RwUInt32)superBlock + sizeof(RxHeapSuperBlock) + (HEAPSUPERBLOCKALIGN - 1)) &
                                     ~(HEAPSUPERBLOCKALIGN - 1));
        superBlock->size = size;
        superBlock->next = NULL;
    }
    return superBlock;
}

// FUNCTION: 0x001E8A60
RxHeap *RxHeapCreate(RwUInt32 size)
{
    RxHeap *heap;

    if (size < HEAPMINSIZE) {
        size = HEAPMINSIZE;
    }
    heap = (RxHeap *)RwMalloc(sizeof(RxHeap), rwMEMHINTDUR_GLOBAL | rwID_HEAPMODULE);
    if (heap != NULL) {
        RxHeapSuperBlock *superBlock;

        size = (size + 31) & ~31;
        if (size < HEAPMINSUPERBLOCK) {
            size = HEAPMINSUPERBLOCK;
        }
        superBlock = HeapSuperBlockCreate(size);
        if (superBlock != NULL) {
            heap->superBlockSize = size;
            heap->head = superBlock;
            heap->freeBlocks = NULL;
            heap->entriesAlloced = 0;
            heap->entriesUsed = 0;
            heap->dirty = TRUE;
            if (RxHeapReset(heap)) {
                return heap;
            }
            RwFree(superBlock);
        }
        RwFree(heap);
    }
    return NULL;
}
