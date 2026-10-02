// Harness driver for src/frontend/widgets/C_vt_003AB580.cpp.
#include "frontend/widgets/w3b_feheap.h"     // FeFree inline, as the game inlines it here
#include "frontend/C_vt_003AB580.h"

void C_vt_003AB580::Slot0(int arg) {}
C_vt_003AB580 g_w580;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
