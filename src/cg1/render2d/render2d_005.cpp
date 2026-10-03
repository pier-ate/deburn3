// 2D/UI rendering library: sprite nodes, config/tu_split.csv (0x1C0F50-0x1C57C0). Only the small
// functions are decompiled so far.
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/conv.h"

// FUNCTION: 0x001c1610
// Frees a root node: its children first, then the node itself from its parent's list into the pool.
void FeFreeRootSprite(CFeSpriteDef *def)
{
    CFeNode *node = (CFeNode *)def;
    node->FreeChildren();
    CFeBlockList *list = &node->parent->kids;
    CFeBlock *block = (CFeBlock *)node - 1;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x001c1740
void CFeNode::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CFeNode *)(k + 1))->FreeChildren();
    CFeBlock *head = kids.used;
    if (head) {
        CFeBlock *last = head;
        while (last->next)
            last = last->next;
        last->next = kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        kids.heap->freeList = head;
        kids.used = 0;
    }
}

// FUNCTION: 0x001c17a0
void CFeNodeOwner::SaveRect()
{
    CFeNode *n = m_root;
    // pos and size are copied as four plain dwords, the colour with one movaps
    int *dst = (int *)&n->savedPos;
    const int *src = (const int *)&n->pos;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    n->savedColour = n->colour;
    for (CFeBlock *k = m_root->kids.used; k; k = k->next)
        ((CFeNode *)(k + 1))->ApplyClip(&m_root->savedPos);
}

// FUNCTION: 0x001c4a00
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data)
{
    CFeSprite spr;
    CVec2 pos(0.0f, 0.0f);
    spr.SetImage(&pos, &data->pivot, &data->size, &data->colour, data->texture, &data->uv0,
                 &data->uv1, 0);
    *out = spr.size;
}
