#ifndef FRONTEND_FEHEAPLOOP_H
#define FRONTEND_FEHEAPLOOP_H

#include "frontend/feheap.h"

// CFeTexDict::Free (0x1C68C0) for loops over one layer (h13w, f38n's two-pointer body): with the layer slot and its
// block list as two pointers VC hoists only layer * 16 out of the loop, as the game does (0xCD560, 0xEEFD0). The
// same operation as CFeTexDict::FreeInline; the straight-line sites keep FreeInline.
static __forceinline void FreeInLoop(int layer, void *mem)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeHeapLayer *slot = &g_feFade.m_texDict.m_layers[layer];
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
