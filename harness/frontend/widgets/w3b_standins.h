// W3B widget stand-ins for the 2D library's sprite-pool calls (out of line), shaped to the
// game's conventions. Include from one file per harness case.
#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "common/conv.h"

CFeHeapLayer *g_feHeapLayers;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
int           g_feTextureId;
CFeTexDict    g_feTexDict;
void *volatile g_w3bEscape[] = { &g_feHeapLayers, &g_feNextLayer, &g_feWidgets };
static void (*volatile g_w3bClob)();
static volatile int g_w3bSink[16];

#ifndef W3B_INLINE_FEFREE
// 0x1C68C0 CFeTexDict::Free out of line: mem=EAX, layer=ECX, this on the stack, ret 4; a leaf
// that uses EDX and ESI (saved).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    g_w3bSink[8] = (int)mem;
    g_w3bSink[9] = layer;
    CFeBlock *block = (CFeBlock *)g_w3bSink[10];
    CFeBlock *next = block->next;
    block->next = next->prev;
    next->prev = (CFeBlock *)m_layers;
}
#endif

// 0x1C6850: layer=EAX, dict=ECX, parent on the stack, ret 4; a leaf.
CFeSpriteDef *__stdcall FeAllocSprite(int layer, CFeTexDict *dict, int parent)
{
    CONV_STACK(parent);
    CFeBlockList *list = &dict->m_layers[layer].blocks;
    CFeBlock *b = list->heap->freeList;
    ((int *)b)[0x38 / 4] = parent;
    return (CFeSpriteDef *)(b + 1);
}

// 0x1C1610: node=EAX (copied to ESI), calls out.
void FeFreeRootSprite(CFeSpriteDef *node)
{
    g_w3bSink[0] = (int)node;
    g_w3bClob();
    g_w3bSink[1] = node->m_28;
    g_w3bSink[2] = node->m_28 + 1;
    for (int i = 0; i < g_w3bSink[7]; i++) {    // reuses ESI
        g_w3bClob();
        g_w3bSink[3] = i;
    }
}

// The game's callers of widget helpers build 8-aligned frames; call targets from two such
// functions so that LTCG drops their own `and esp,-8` (see wave3-frontend-2.md).
static CVec2 *volatile g_w3bAligned;
#define W3B_ALIGNED_FRAME() CVec2 w3b_v(1.0f, 2.0f); g_w3bAligned = &w3b_v
