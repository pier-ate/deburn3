// Harness driver for src/frontend/widgets/connectionanimation.cpp.
#include "frontend/widgetmgr.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"


extern "C" __declspec(dllexport) void HarnessEntry(CB3ConnectionAnimationComponent *w)
{
    w->Init();
}

void *volatile g_slot0Escape[] = { &g_frontEndShared.m_phase, &g_timeStep };
extern "C" __declspec(dllexport) void HarnessSlot0(CB3ConnectionAnimationComponent *w)
{
    CFeWidget *p = w;
    p->UpdateFrame(0);
}

CB3ConnectionAnimationComponent g_vtKeep;     // keeps the vtable (and UpdateFrame) alive
extern "C" __declspec(dllexport) void HarnessKeep()
{
    g_vtKeep.Release();
}
