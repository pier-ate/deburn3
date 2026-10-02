// Harness driver for src/frontend/widgets/C_vt_003AB4F0.cpp.
#define W3A_WIDGETMGR
#define W3A_FEFREE
#include "w3a_standins.h"

void C_vt_003AB4F0::Slot0(int arg) { g_w3Clob(); }   // 0xBA6A0
// 0xBA990 Close stand-in: this in EAX, copied to ESI (the game frees its sprites in a row).
void C_vt_003AB4F0::Close()
{
    g_w3Sink[0] = m_layer;
    g_w3Clob();
    g_w3Sink[1] = m_handle;
    g_w3Sink[4] = m_layer;
    for (int i = 0, n = g_w3Sink[2], k = g_w3Sink[5]; i < n; i++) {   // reuses the callee-saved homes
        g_w3Clob();
        g_w3Sink[3] = i + n + k;
    }
}
C_vt_003AB4F0 g_widget;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widgetMgr.m_w0000.Close();         // e.g. 0x787C0: this in EAX
}
