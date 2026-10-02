// Harness driver for src/frontend/widgets/C_vt_003AB560.cpp.
#include "frontend/C_vt_003AB560.h"
#include "frontend/widgets/w3b_standins.h"

void C_vt_003AB560::Slot0(int arg) { g_w3bSink[6] = arg; }
C_vt_003AB560 g_w560;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
