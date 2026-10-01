// Harness driver for src/frontend/widgets/C_vt_003AB548.cpp.
#include "frontend/widgets/feheap.standins.h"
#include "frontend/C_vt_003AB548.h"

int C_vt_003AB548::Slot0(int arg) { return arg; }

C_vt_003AB548 g_w548;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
