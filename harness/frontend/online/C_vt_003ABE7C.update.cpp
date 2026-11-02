// Stand-ins for src/frontend/online/C_vt_003ABE7C.cpp's 0x9CB60 (UpdateList, p505_fe): the list widget,
// scroll bar and font text callees (copies of C_vt_003ABE74.results.cpp's).
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
#include "textpanel_stubs.h"

static volatile int g_ulSink[8];
static const void *volatile g_ulEsc[8];
static void (*volatile g_ulClob)();

// 0xED090 CB3TableComponent::Func_ED090: this=ECX, first=EDI, five stack arguments (ret 0x14); calls out.
bool CB3TableComponent::Func_ED090(bool first, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                               const void *table, bool flag)
{
    CONV_STACK(anchor); CONV_STACK(pivot); CONV_STACK(size); CONV_STACK(table); CONV_STACK(flag);
    g_ulEsc[0] = anchor; g_ulEsc[1] = pivot; g_ulEsc[2] = size; g_ulEsc[3] = table;
    g_ulSink[0] = first + flag + *(int *)this;
    g_ulClob();
    return true;
}
// 0xED6C0 CB3TableComponent::Func_ED6C0: this on the stack (ret 4), calls out.
void CB3TableComponent::Func_ED6C0() { CONV_STACK_THIS(); g_ulSink[1] = 1; g_ulClob(); }
// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_ulEsc[4] = pivot; g_ulEsc[5] = list; g_ulEsc[6] = anchor;
    g_ulSink[2] = (int)(height * height);   // esc352: a register use = XMM0 (cvttss2si [mem] kept it on the stack)
    g_ulClob();
    return true;
}
CVec4 g_feColourSelected;
