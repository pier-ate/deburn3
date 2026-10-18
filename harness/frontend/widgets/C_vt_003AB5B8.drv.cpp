// Harness driver for src/frontend/widgets/C_vt_003AB5B8.cpp.
#include "frontend/widgetmgr.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"


extern "C" __declspec(dllexport) void HarnessEntry(CB3ConnectionAnimationComponent *w)
{
    w->Init();
}

int   g_feScreenPhase;
float g_audio4AE1FC;
void *volatile g_slot0Escape[] = { &g_feScreenPhase, &g_audio4AE1FC };
extern "C" __declspec(dllexport) void HarnessSlot0(CB3ConnectionAnimationComponent *w)
{
    CFeWidget *p = w;
    p->Slot0(0);
}

CB3ConnectionAnimationComponent g_vtKeep;     // keeps the vtable (and Slot0) alive
extern "C" __declspec(dllexport) void HarnessKeep()
{
    g_vtKeep.Release();
}
