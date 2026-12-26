// W3B widget stand-ins: the heap globals and FeFree (0x1C68C0), shaped like the game's inlined
// copies (they address the block list, &layers[layer].blocks, not the layer).
#include "frontend/feheap.h"

CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
int           g_sink;

// In the game 0x557A4C sits inside a larger front-end object whose address escapes.
void *volatile harness_escape_feHeapLayers = &g_feFade.m_texDict.m_layers;
void *volatile harness_escape_feNextLayer = &g_feFade.m_nextLayer;
void *volatile harness_escape_feWidgets = &g_feFade.m_widgets;

inline void CFeTexDict::Free(int layer, void *mem)
{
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
typedef void (CFeTexDict::*PFN_FeFree)(int, void *);
PFN_FeFree volatile harness_keep_feFree = &CFeTexDict::Free;
