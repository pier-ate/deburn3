// Stand-ins for the callees of CB3OnlineLobbyPage::UpdateHints (0xA30D0, p455_mix).
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/widgetmgr.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_hnClob)();
static volatile int g_hnSink[24];
static volatile float g_hnF[8];

// 0xEDC70 C_vt_003AB550::Func_EDC70: this=EDI (kept), height=XMM2, anchor/pivot/textId on the stack, ret 0xC.
bool C_vt_003AB550::Func_EDC70(const CVec2 *anchor, const CVec2 *pivot, int textId, float height)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(textId);
    int u = g_hnSink[1] + (int)anchor + (int)pivot + textId;
    g_hnF[0] = height;
    XmmBusy2();
    g_hnF[1] = height;
    g_hnClob();
    g_hnSink[2] = (int)this;
    g_hnSink[3] = u;
    g_hnClob();
    g_hnSink[4] = (int)this;
    g_hnSink[0] = u;
    return g_hnSink[5] != 0;
}

void __fastcall HnFast(int a, int b) { g_hnSink[6] = a + b; }
void *volatile g_hnPinFast = (void *)&HnFast;
// 0xD4700 CB3PromptsComponent::Func_D4700: this, a, b on the stack, c in EDX, ret 0xC.
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    ALIGN_NEED();       // esc163: NEED in the game (its plain callers 0x70400/0x70ED0 pad for it)
    HnFast(0, c);       // esc213: c in EDX (2nd arg of a pinned __fastcall sink); `g_hnSink[6] = c` built c=EAX
    g_hnClob();
    g_hnSink[7] = a + b + m_data[0];
    return true;
}

// 0xF1F90 CB3VSelectComponent::SetItemDisabled: this=EAX, disabled=CL, index=EDX.
// esc213: the matched body (src/frontend/widgets/C_vt_003AB558.cpp) with raw offsets; the old sink
// stand-in built index on the stack, callee-pop (standinaudit DIFF).
void CB3VSelectComponent::SetItemDisabled(int index, bool disabled)
{
    char *items = *(char **)(m_data + 4);                       // +0x10
    items[index * 8 + 4] = !disabled;
    RefreshItem(index, *(int *)(m_data + 0x98) == index, *(float *)(m_data + 0xB0));
}

// 0xF1160 CB3VSelectComponent::RefreshItem: this and index on the stack, selected=CL, width=XMM5, ret 8.
void CB3VSelectComponent::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    CONV_STACK(index);
    g_hnF[2] = width;
    g_hnSink[11] = 1 << selected;
    XmmBusy5();
    g_hnF[3] = width;
    g_hnClob();
    g_hnSink[12] = index + (int)this;
}
