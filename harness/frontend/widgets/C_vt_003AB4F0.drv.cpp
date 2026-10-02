// Harness driver for src/frontend/widgets/C_vt_003AB4F0.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#include "widget_standins.h"

void C_vt_003AB4F0::Slot0(int arg) { g_feClob(); }   // 0xBA6A0
// 0xBA990 Close stand-in: this in EAX, copied to ESI (the game frees its sprites in a row).
void C_vt_003AB4F0::Close()
{
    g_feSink[0] = m_layer;
    g_feClob();
    g_feSink[1] = m_handle;
    g_feSink[4] = m_layer;
    for (int i = 0, n = g_feSink[2], k = g_feSink[5]; i < n; i++) {   // reuses the callee-saved homes
        g_feClob();
        g_feSink[3] = i + n + k;
    }
}
C_vt_003AB4F0 g_widget;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widgetMgr.m_w0000.Close();         // e.g. 0x787C0: this in EAX
}
