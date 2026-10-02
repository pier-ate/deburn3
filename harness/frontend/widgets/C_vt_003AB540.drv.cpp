// Harness driver for src/frontend/widgets/C_vt_003AB540.cpp.
#include "frontend/C_vt_003AB540.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

void C_vt_003AB540::Slot0(int arg) {}
C_vt_003AB540 g_w540;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
