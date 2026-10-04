// Harness driver for src/frontend/widgets/C_vt_003AB528.cpp.
#include "frontend/widgets/feheap.standins.h"
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB4C8.h"

void C_vt_003AB528::Slot0(int arg) {}

C_vt_003AB528 g_w528;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
