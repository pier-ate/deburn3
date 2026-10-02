// Widget and 2D-library stand-ins for src/frontend/online/C_vt_003ABF94.cpp (conventions from
// convprobe on the original).
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_lstClob)();
static volatile int g_lstSink[32];
struct CLstPinned { void Touch(); };
#include "core/vec4.h"
static CVec2 *volatile g_lstAligned;
// Callees hold an aligned local (a CVec2), which keeps their callers' stacks aligned (the push ecx slot).
void CLstPinned::Touch() { CVec2 v(1.0f, 2.0f); g_lstAligned = &v; g_lstSink[31] = (int)this; g_lstClob(); }

// 0xBAB00 C_vt_003AB560::Func_BAB00: this=ECX, arg=EAX.
void C_vt_003AB560::Func_BAB00(int arg)
{
    g_lstSink[0] = arg;
    ((CLstPinned *)this)->Touch();
    g_lstSink[1] = m_layer;
}
// 0xBC3E0 C_vt_003AB560::Func_BC3E0: this=EAX; calls out.
void C_vt_003AB560::Func_BC3E0() { g_lstSink[2] = (int)this + 1; g_lstClob(); }
// 0xE3980 C_vt_003AB588::Func_E3980: this=ECX; calls out.
void C_vt_003AB588::Func_E3980() { ((CLstPinned *)this)->Touch(); g_lstSink[3] = 1; }
// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool C_vt_003AB5D8::Init(const CFeListPos *list, const CVec2 *pivot, const CVec2 *anchor, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_lstSink[4] = list->pos;
    g_lstSink[5] = (int)pivot->x;
    g_lstClob();
    g_lstSink[6] = (int)(height + anchor->x);
    return true;
}
// 0xD5AD0 C_vt_003AB5D0::Release (slot 1): this=ECX, calls out.
void C_vt_003AB5D0::Release() { ((CLstPinned *)this)->Touch(); g_lstSink[7] = 1; }
// 0xD4700 C_vt_003AB5D0::Func_D4700: this, a, b on the stack, c in EDX, ret 0xC.
void __fastcall LstFast(int a, int b) { g_lstSink[30] = a + b; g_lstClob(); }
PIN_FUNC(LstFast);
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    LstFast(0, c);
    g_lstSink[8] = a + b + ((int *)this)[3];
}
// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf.
CFeSpriteDef *CFeTexDict::Alloc(int layer, int parent)
{
    CONV_STACK(parent);
    return (CFeSpriteDef *)(layer * 4 + parent + (int)this);
}

