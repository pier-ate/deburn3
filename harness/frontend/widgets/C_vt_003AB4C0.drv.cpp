// Harness driver for src/frontend/widgets/C_vt_003AB4C0.cpp.
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/widgets/w3b_standins.h"

void C_vt_003AB4C0::Slot0(int arg) { g_w3bSink[6] = arg; }
C_vt_003AB4C0 g_w4C0;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
