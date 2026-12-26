// Shared stand-ins for the wave-1 widget TUs.
#include "frontend/feheap.h"

CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
int           g_sink;

// In the game 0x557A4C sits inside a larger front-end object whose address escapes, so code
// re-reads it after every store through a block pointer. Taking its address reproduces that.
void *volatile harness_escape_feHeapLayers = &g_feFade.m_texDict.m_layers;
void *volatile harness_escape_feNextLayer = &g_feFade.m_nextLayer;
void *volatile harness_escape_feWidgets = &g_feFade.m_widgets;

// 0x1C68C0 CFeTexDict::Free: `inline` in the 2D library's file, so LTCG inlines it across files.
// The address keeps the out-of-line copy (as the game's 0x1C68C0).
inline void CFeTexDict::Free(int layer, void *mem)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeHeapLayer *l = &m_layers[layer];
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        l->blocks.used = block->next;
    }
    block->next = l->blocks.heap->freeList;
    if (block->next)
        block->next->prev = block;
    l->blocks.heap->freeList = block;
}
typedef void (CFeTexDict::*PFN_FeFree)(int, void *);
PFN_FeFree volatile harness_keep_feFree = &CFeTexDict::Free;
