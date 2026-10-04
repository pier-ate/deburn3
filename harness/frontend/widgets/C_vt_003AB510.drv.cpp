// Harness driver for src/frontend/widgets/C_vt_003AB510.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#include "widget_standins.h"

void C_vt_003AB510::Slot0(int arg) { g_feClob(); }   // 0xEED30
C_vt_003AB510 g_widget;
float g_fe_4088DC, g_fe_571F40;
void *volatile g_escape510[] = { &g_fe_4088DC, &g_fe_571F40 };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widget.Func_EEF50(g_fe_4088DC);
}
