// Harness driver for src/frontend/widgets/vlist.cpp.
#include "frontend/widgets/feheap.standins.h"
#include "frontend/vlist.h"
#include "frontend/voptionsselect.h"

void CB3VListComponent::UpdateFrame(int arg) {}

CB3VListComponent g_w528;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
