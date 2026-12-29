// A second form of the menus' "free one block", for the loops that free many (see frontend/feheap.h for the heap).
#ifndef FRONTEND_FEHEAPLOOP_H
#define FRONTEND_FEHEAPLOOP_H

#include "frontend/feheap.h"

// CFeSpritePool::Free (0x1C68C0) for loops over one layer (0xCD560, 0xEEFD0). Does the same as CFeSpritePool::FreeInline;
// must keep the layer and its block list as two pointers.
static __forceinline void FreeInLoop(int layer, void *mem)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeHeapLayer *slot = &g_frontEndShared.m_spritePool.m_layers[layer];
    CFeBlockList *list = &slot->blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = slot->blocks.heap->freeList;
    if (block->next)
        block->next->prev = block;
    slot->blocks.heap->freeList = block;
}

#endif
