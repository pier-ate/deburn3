// Harness driver for src/frontend/widgets/C_vt_003AB510.cpp.
#define W3A_WIDGETMGR
#define W3A_FEFREE
#define W3A_FREEROOT
#include "w3a_standins.h"

void C_vt_003AB510::Slot0(int arg) { g_w3Clob(); }   // 0xEED30
C_vt_003AB510 g_widget;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
}
