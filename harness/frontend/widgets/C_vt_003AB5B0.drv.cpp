// Harness driver for src/frontend/widgets/C_vt_003AB5B0.cpp.
#include "frontend/widgets/w3b_feheap.h"
#include "frontend/C_vt_003AB5B0.h"

void C_vt_003AB5B0::Slot0(int arg) {}
C_vt_003AB5B0 g_w5B0;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
