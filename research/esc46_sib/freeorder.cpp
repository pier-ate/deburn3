// esc46_sib: FeFree 0x1C68C0 out of line. The parameter order alone decides the SIB base/index order.
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc46_sib/freeorder.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Free
// D<int>::FreeR (int layer, void *mem): mov edx,[esp+4]; mov edx,[edx+0x2c]; shl ecx,4; add eax,-8; lea edx,[ecx+edx+4] ...
//   = the game's 0x1C68C0 instruction for instruction (mem=EAX, layer=ECX, this on the stack, ret 4).
// D<int>::Free (void *mem, int layer): the same code with lea edx,[edx+ecx+4] (src/cg1/render2d/render2d_006.cpp today).
// short/unsigned short/signed char layers add a movsx/movzx and give [ecx+edx] in either order.
#include "frontend/feheap.h"
#include "core/conv.h"

template <class IDX> struct D
{
    char          m_pad00[0x2C];
    CFeHeapLayer *m_layers;
    __declspec(noinline) void Free(void *mem, IDX layer)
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
    __declspec(noinline) void FreeR(IDX layer, void *mem)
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
};
D<int> g_di;
D<short> g_ds;
D<unsigned> g_du;
struct W { char pad[8]; short m_layer; };
W *volatile g_w;
void *volatile g_mem;

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: g_di.Free(g_mem, g_w->m_layer); break;
    case 1: g_ds.Free(g_mem, g_w->m_layer); break;
    case 2: g_du.Free(g_mem, g_w->m_layer); break;
    case 5: g_di.FreeR(g_w->m_layer, g_mem); break;
    case 6: g_ds.FreeR(g_w->m_layer, g_mem); break;
    }
}
