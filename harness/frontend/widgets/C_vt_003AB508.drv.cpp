// Harness driver for src/frontend/widgets/C_vt_003AB508.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#include "widget_standins.h"

void C_vt_003AB508::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
C_vt_003AB508 g_widget;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
}
