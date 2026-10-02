// Harness driver for src/frontend/widgets/C_vt_003AB5C0.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#include "widget_standins.h"

void C_vt_003AB5C0::Slot0(int arg) { g_feClob(); }   // 0xCBA80, not decompiled yet
C_vt_003AB5C0 g_widget;
CFeListPos    g_list;

extern "C" __declspec(dllexport) void HarnessEntry(CFeListPos *list)
{
    CFeWidget *w = &g_widget;
    w->Release();
    if (list->Prev())                   // 0x8E13B: this in ECX
        g_feClob();
    if (g_list.Next())                  // 0x7A494: this in EAX
        g_feClob();
}
