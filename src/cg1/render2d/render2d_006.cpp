// 2D/UI rendering library: texture binding, sprite-pool free and render state setters,
// config/tu_split.csv tu 548 (0x1C57C0-0x1C8690). Only the small functions are decompiled so far.
#include "cg1/twod.h"
#include "frontend/feheap.h"
#include "core/conv.h"
#include "core/vec4.h"

// FUNCTION: 0x001c68c0 (NONMATCHING only the lea operand order differs: [edx+ecx+4] vs the original's [ecx+edx+4]; tried: &m_layers[layer].blocks, layer[m_layers], char* arithmetic x3, list/block declaration order (swapping moves mem to the stack))
// FeFree: returns a sprite block to its layer's heap. The game compiles this `inline` (LTCG
// inlines it into several widgets); written out of line here so the file stands alone.
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &m_layers[layer].blocks;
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

// FUNCTION: 0x001c6af0
// The out-of-line copy of the header's Set2DTexture (texture in ESI).
void Set2DTextureOutOfLine(C2DTexture *tex)
{
    Set2DTexture(tex);
}

// FUNCTION: 0x001c8650
// Sets the half-texel bias applied to the 2D rectangles' UVs.
void Set2DTexelBias(float x, float y)
{
    CVec4 aligned;
    (void)aligned;
    if (g_2dBatchCount > 0)
        Flush2D();
    g_2dTexelBias.x = x;
    g_2dTexelBias.y = y;
}
