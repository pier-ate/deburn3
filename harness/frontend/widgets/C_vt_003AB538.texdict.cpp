// esc333: 0x1C6850 CFeTexDict::Alloc was undefined under /FORCE:UNRESOLVED (tools/foldaudit.py FOLD/CALL/unres
// with the other unresolved callees of 0xD0890). The real body (copy of harness/frontend/online/C_vt_003ABE34.enter.cpp):
// a leaf; the game's takes this/layer in EAX/ECX and parent on the stack (ret 4). 0xD0890 925 -> 906.
#include "frontend/feheap.h"
#include "core/conv.h"

CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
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
    *(int *)((char *)spr + 0x38) = parent;
    return spr;
}
