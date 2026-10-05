// Stand-in for 0x1C6850 CFeTexDict::Alloc used by 0x4D130: the real body (copy of
// src/cg1/render2d/render2d_006.cpp), a leaf that clobbers EDX/ECX but no XMM register.
#include "render/boostwidget.h"
#include "net/fesprites.h"
#include "core/conv.h"

CFeSpriteDef *CFeTexDict::Alloc(int layer, int parent)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}
