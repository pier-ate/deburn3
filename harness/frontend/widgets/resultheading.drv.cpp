// Harness driver for src/frontend/widgets/resultheading.cpp.
#include "frontend/resultheading.h"
#define FE_W3B_SET
#define FE_WIDGETMGR
#define FE_TITLETEXT_GAMEBODY   // esc282
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

void *volatile g_escape4B0[] = { &g_frontEndShared.m_white, &g_frontEndShared.m_progress, &g_frontEndShared.m_phase };

float g_fe_5704D4; 
void *volatile g_escape4B0b[] = { &g_frontEndShared.m_white, &g_fe_5704D4 };

CB3EventFinishedComponent g_w4B0;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->UpdateFrame(dt);
    w->Release();
}

extern "C" __declspec(dllexport) void HarnessEntry2(CB3EventFinishedComponent *w)
{
    w->Prepare();
}
