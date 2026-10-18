// Widget and 2D-library stand-ins for src/frontend/online/C_vt_003ABF94.cpp (conventions from
// convprobe on the original).
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "frontend/feheap.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_lstClob)();
static volatile int g_lstSink[32];
struct CLstPinned { void Touch(); };
#include "core/vec4.h"
static CVec2 *volatile g_lstAligned;
// Callees hold an aligned local (a CVec2), which keeps their callers' stacks aligned (the push ecx slot).
void CLstPinned::Touch() { CVec2 v(1.0f, 2.0f); g_lstAligned = &v; g_lstSink[31] = (int)this; g_lstClob(); }

// 0xBAB00 CB3BuddyDisplayComponent::Func_BAB00: this=ECX, arg=EAX.
bool CB3BuddyDisplayComponent::Func_BAB00(int arg)
{
    g_lstSink[0] = arg << (int)this;    // this in ECX (shift count), arg in EAX; both used before the call
    g_lstSink[1] = m_layer;
    g_lstClob();
    return true;
}
// 0xBC3E0 CB3BuddyDisplayComponent::Func_BC3E0: this=EAX; calls out.
void CB3BuddyDisplayComponent::Func_BC3E0() { ALIGN_NEED(); g_lstSink[2] = (int)this + 1; g_lstClob(); }  // ebp8 frame: W
// 0xE3980 CB3ScrollVSelectComponent::Func_E3980: this=ECX; calls out.
void CB3ScrollVSelectComponent::Func_E3980() { ((CLstPinned *)this)->Touch(); g_lstSink[3] = 1; }
// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8; realigns
// to 16 (the a8330 stand-in's shape: pivot as a shift count keeps it in ECX, height stored before the call).
static volatile float g_lstF;
static CVec4 *volatile g_lstAligned16;
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_lstSink[4] = list->pos << (int)pivot;
    g_lstSink[5] = (int)pivot->x;
    g_lstF = height;
    CVec4 al;
    al.x = 1.0f;
    g_lstAligned16 = &al;
    g_lstClob();
    g_lstSink[6] = (int)anchor->x;
    return true;
}
// 0xD5AD0 CB3PromptsComponent::Release (slot 1): this=ECX, calls out.
void CB3PromptsComponent::Release() { ((CLstPinned *)this)->Touch(); g_lstSink[7] = 1; }
// 0xD4700 CB3PromptsComponent::Func_D4700: this, a, b on the stack, c in EDX, ret 0xC.
void __fastcall LstFast(int a, int b) { g_lstSink[30] = a + b; g_lstClob(); }
PIN_FUNC(LstFast);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    LstFast(0, c);
    g_lstSink[8] = a + b + ((int *)this)[3];
    return true;
}
// 0x1C6850 CFeTexDict::Alloc: the real body (copy of src/cg1/render2d/render2d_006.cpp via C_vt_003ABE74.join.cpp),
// a leaf: this=ECX, layer=EAX, parent on the stack (ret 4).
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
    *(int *)spr->m_38 = parent;
    return spr;
}
