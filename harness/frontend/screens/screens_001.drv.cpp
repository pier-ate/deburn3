// Harness driver for src/frontend/screens/screens_001.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_E9DA0
#include "screen_standins.h"

const int g_feStepTextIds[4] = { 0xCB2, 0xCB3, 0xCB4, 0xCB5 };
volatile int g_drvSink;
void *volatile g_drvEscape[] = { &g_feCurrentScreen, &g_feFlag_55927F, &g_feScreenTimer, &g_feScreenPhase, &g_feFlag_55927D };

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // Caller 0x64BD0: esi = state step + 1, eax = &g_screenMgr.m_s0D88.
    g_drvSink = g_screenMgr.m_s0D88.Show(n + 1);
}
