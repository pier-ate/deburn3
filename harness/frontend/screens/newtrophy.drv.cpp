// Harness driver for src/frontend/screens/newtrophy.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_E9DA0
#include "screen_standins.h"

extern const int g_targetGroupTitles[];
volatile int g_drvSink;
void *volatile g_drvEscape[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_loading };

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // Caller 0x64BD0: esi = state step + 1, eax = &g_screenMgr.m_awardPresentation.
    g_drvSink = g_screenMgr.m_awardPresentation.Show(n + 1);
}
