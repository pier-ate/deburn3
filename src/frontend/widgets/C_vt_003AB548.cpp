// Front-end widget TU (config/tu_split.csv tu 328, 0xEE490-0xEE710; no .CRT$XCU segment).
#include "frontend/C_vt_003AB548.h"
#include "frontend/feheaploop.h"        // FreeInLoop

// esc449: CFeTexDict::Free (0x1C68C0, FeFree) expanded at all seven sites, as the game does: a TU-local
// copy of its body (the same as CFeTexDict::FreeInline, frontend/feheap.h).
static __forceinline void ReleaseFree(CFeTexDict *dict, int layer, void *mem)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &dict->m_layers[layer].blocks;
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

// Frees both blocks of a pair. h18w: a helper of its own, because the game turns the first block's pointer into its
// header with `sub eax, 8` (0xEE4C5): VC does that where the freed pointer is not the value the caller tested (with
// the frees written out behind the test it is `add eax, -8`: 122 forms).
static __forceinline void FreePair(CFeBlockPair *pair, int layer)
{
    ReleaseFree(&g_feFade.m_texDict, layer, pair->first);
    pair->first = 0;
    ReleaseFree(&g_feFade.m_texDict, layer, pair->second);
    pair->second = 0;
}

// FUNCTION: 0x000ee490  (harness match since h18w: FreePair for the first pair; h13w 52 -> 3: FreeInLoop in the pair loop, ReleaseFree for the singles; older notes: esc449 348 -> 52: all seven frees expanded through the TU-local ReleaseFree copy, `upper = layer + 1` named, the pair loop as a pointer walk with a count-down (the game keeps 2 in a slot); left: inside the loop ours hoists (layer << 4) + 4 out of the lea (`add esi, 4`) and a `sub eax, 8` / `add eax, -8` pick; earlier: layer+1 is kept as a value and +4 stays in the lea in the game; here (layer+1)*16 is folded and registers differ. Closer with FeFree as the inline CFeTexDict::Free)
// f38n (still 52; docs/research/batches/f38n.md): with a two-pointer ReleaseFree (`slot = &dict->m_layers[layer];
// list = &slot->blocks;`, heap accesses through slot->blocks.heap) the pair loop's rows match, but the three
// conditional singles behind it then take the slot as base ([esi+8] / [esi+4]): 75. One body gives either the loop
// or the straight-line singles (22 forms, build/agent_f38n/both.py). See 0xCD560's note.
// Slot 1: free every block. Pair members are freed together when the first one is set.
void C_vt_003AB548::Release()
{
    int layer = m_layer;
    int upper = layer + 1;
    m_active = false;
    if (m_18.first)
        FreePair(&m_18, upper);
    CFeBlockPair *pr = m_pairs;
    for (int n = 2; n != 0; n--, pr++) {
        if (pr->first) {
            FreeInLoop(layer, pr->first);
            pr->first = 0;
            FreeInLoop(layer, pr->second);
            pr->second = 0;
        }
    }
    if (m_0C) {
        ReleaseFree(&g_feFade.m_texDict, upper, m_0C);
        m_0C = 0;
    }
    if (m_14) {
        ReleaseFree(&g_feFade.m_texDict,layer, m_14);
        m_14 = 0;
    }
    if (m_10) {
        ReleaseFree(&g_feFade.m_texDict,layer, m_10);
        m_10 = 0;
    }
}
