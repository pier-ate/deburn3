// Harness driver for src/frontend/widgets/vlist.cpp.
#include "frontend/widgets/feheap.standins.h"
#include "frontend/vlist.h"
#include "frontend/voptionsselect.h"

void C_vt_003AB528::Slot0(int arg) {}

C_vt_003AB528 g_w528;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
