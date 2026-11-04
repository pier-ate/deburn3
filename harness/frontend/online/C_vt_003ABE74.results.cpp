// Stand-ins for src/frontend/online/C_vt_003ABE74.cpp's 0xA9D10 (ShowResults): the list widget, scroll bar,
// font text and the list-view globals (esc44_parked).
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
#define TP_FONTTEXT_CLOB
#include "textpanel_stubs.h"

static volatile int g_rsSink[8];
static const void *volatile g_rsEsc[8];
static void (*volatile g_rsClob)();

// 0xED090 CB3TableComponent::Func_ED090: this=ECX, first=EDI, five stack arguments (ret 0x14); calls out.
bool CB3TableComponent::Func_ED090(bool first, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                               const void *table, bool flag)
{
    CONV_STACK(anchor); CONV_STACK(pivot); CONV_STACK(size); CONV_STACK(table); CONV_STACK(flag);
    // esc363: the game's opening (first tested at entry into m_30, this kept in EDI with ESI/EBX also live
    // across the call); `first` used once in a sum stayed on the stack (ret 0x1C/0x18), and so did it while
    // the four escape stores at entry held EAX/ECX/EDX: they go after the call.
    int keep = g_rsSink[5];
    char *p = (char *)this;
    p[0xA] = 1;
    p[0xB] = 0;
    *(int *)(p + 0x30) = first ? 1 : 0;
    if (flag)
        *(int *)(p + 0x30) |= 2;
    *(int *)(p + 0x1C) = 0;
    g_rsSink[0] = *(short *)(p + 8) + 1 + keep;
    g_rsClob();
    g_rsEsc[0] = anchor; g_rsEsc[1] = pivot; g_rsEsc[2] = size; g_rsEsc[3] = table;
    g_rsSink[3] = *(int *)(p + 4) + keep;
    return true;
}
// 0xED6C0 CB3TableComponent::Func_ED6C0: this on the stack (ret 4), calls out.
void CB3TableComponent::Func_ED6C0() { CONV_STACK_THIS(); g_rsSink[1] = 1; g_rsClob(); }
// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_rsEsc[4] = pivot; g_rsEsc[5] = list; g_rsEsc[6] = anchor;
    g_rsSink[2] = (int)(height * height);   // esc352: a register use = XMM0 (cvttss2si [mem] kept it on the stack)
    g_rsClob();
    return true;
}

float g_fe_56F050, g_fe_56F018, g_fe_56EFF8, g_fe_56EFBC, g_fe_56EFF0;
CVec2 g_fe_56EFD8;
CVec4 g_feColourSelected;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56EFF0, g_fe_56F050, g_fe_56EFBC
void *volatile g_rsEscape[] = { &g_fe_56F018, &g_fe_56EFF8, &g_fe_56EFD8, &g_feColourSelected, &g_widgetMgr.m_w4A10.Raw<CFeListPos *>(0x0C), &g_widgetMgr.m_w4A10.m_0B, &g_widgetMgr.m_w4A10.Raw<void *>(0x10),
                                &g_widgetMgr.m_w4A10.Raw<int>(0x18), &g_widgetMgr.m_w4A10.Raw<int>(0x1C) };
