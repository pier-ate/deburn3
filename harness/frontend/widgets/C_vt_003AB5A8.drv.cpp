// Harness driver for src/frontend/widgets/C_vt_003AB5A8.cpp.
#include "frontend/C_vt_003AB5A8.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

bool g_fe_411C18;
void *volatile g_escape5A8 = &g_fe_411C18;
void C_vt_003AB5A8::Slot0(int arg) { g_feSink[6] = arg; }
C_vt_003AB5A8 g_w5A8;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
