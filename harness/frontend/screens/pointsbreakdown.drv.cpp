// Harness driver for src/frontend/screens/pointsbreakdown.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"
#include "frontend/screenviews.h"
#include "core/textbank.h"

// 0xE78B0: this=ECX, mode=EAX.
bool CB3PostEventComponent::PrepareSummary(int mode)
{
    g_ssSink[0] = mode;
    g_ssSink[1] = (int)this;
    g_ssClob();
    return true;
}

void CB3EventPointsPage::Release() {}
CB3EventPointsPage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry(int mode)
{
    PrepareEventPointsPage(&g_screenMgr.m_eventPoints, mode);     // 0x65145 (push mode; push 0x55CB70)
    CScreen *s = &g_screen;
    s->Update();
}
