/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: the pipelines' heap (rwsdk/src/pipe/p2/p2heap.c).
 */
#ifndef RENDERWARE_RXHEAP_H
#define RENDERWARE_RXHEAP_H

#include "rwcore.h"

typedef struct RxHeapBlock RxHeapBlock;
typedef struct RxHeapSuperBlock RxHeapSuperBlock;

typedef struct RxHeapFreeBlock {
    RwUInt32     size;
    RxHeapBlock *ptr;
} RxHeapFreeBlock;

/* the header in front of every block; 0x20 bytes so that the memory behind it stays aligned */
struct RxHeapBlock {
    RxHeapBlock     *prev, *next;
    RwUInt32         size;
    RxHeapFreeBlock *freeEntry;             /* +0x0C, NULL while the block is in use */
    RwUInt32         pad[4];
};

struct RxHeapSuperBlock {
    void             *start;
    RwUInt32          size;
    RxHeapSuperBlock *next;
};

typedef struct RxHeap {
    RwUInt32          superBlockSize;
    RxHeapSuperBlock *head;
    RxHeapBlock      *headBlock;            /* +0x08 */
    RxHeapFreeBlock  *freeBlocks;           /* +0x0C */
    RwUInt32          entriesAlloced;       /* +0x10 */
    RwUInt32          entriesUsed;          /* +0x14 */
    RwBool            dirty;                /* +0x18 */
} RxHeap;                                   /* 0x1C */

RxHeap *RxHeapCreate(RwUInt32 size);
void    RxHeapDestroy(RxHeap *heap);
RwBool  _rxHeapReset(RxHeap *heap);

#define RxHeapReset(heap) (((heap)->dirty == FALSE) ? TRUE : _rxHeapReset(heap))

#endif
