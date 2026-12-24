// FreeRootInline: FeFreeRootSprite 0x1C1610 with the first level of CGt2dFrame::FreeChildren 0x1C1740 expanded, for the
// widget Release functions where the game has the whole body in line (0xC5670, 0xD9860, 0xBF860). The whole-program
// link calls the out-of-line FeFreeRootSprite there, hence the __forceinline copy (i5w, i5x). Same behaviour.
#ifndef FRONTEND_FREEROOT_H
#define FRONTEND_FREEROOT_H

#include "cg1/fenode.h"
#include "frontend/fesprite.h"

// Returns a root sprite node (and its children) to the blocks it came from.
static __forceinline void FreeRootInline(CFeSpriteDef *def)
{
    CGt2dFrame *node = (CGt2dFrame *)def;
    for (CFeBlock *k = node->kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->FreeChildren();
    CFeBlock *head = node->kids.used;
    if (head) {
        CFeBlock *last = head;
        while (last->next)
            last = last->next;
        last->next = node->kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        node->kids.heap->freeList = head;
        node->kids.used = 0;
    }
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

#endif
