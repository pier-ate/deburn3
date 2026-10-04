// Harness driver for src/frontend/widgets/C_vt_003AB5B8.cpp.
#include "frontend/widgetmgr.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

void C_vt_003AB5B8::Slot0(int arg) { g_feSink[6] = arg; }
void C_vt_003AB5B8::Release() { g_feSink[7] = 1; }

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003AB5B8 *w)
{
    w->Init();
}
