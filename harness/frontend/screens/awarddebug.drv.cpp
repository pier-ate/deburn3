// Harness driver for src/frontend/screens/awarddebug.cpp.
#include "frontend/flowviews.h"
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };

static void (*volatile g_clob)();
static volatile int g_sink[4];
CAwardCounter g_counters[4];

// The callers (0x7B1F1, 0x7B236) pass a counter in EDI and a step on the stack, then call on.
void AwardCaller(CAwardCounter *c, int up)
{
    c->Adjust(up ? 1 : -1);
    g_clob();
    g_sink[0] = (int)c;
    c->Adjust(-1);
    g_clob();
    g_sink[1] += (int)c;
}

extern "C" __declspec(dllexport) void HarnessEntry(int i, int up)
{
    AwardCaller(&g_counters[i], up);
}

// 0x7ADF0 CB3MyBurnoutDevelopmentPage::Activate (p211_fe): called from 0x67E3E with this in EAX.
CB3MyBurnoutDevelopmentPage g_unlockMenu;
void CB3MyBurnoutDevelopmentPage::Release() {}
extern "C" __declspec(dllexport) void HarnessActivate() { g_unlockMenu.Activate(); }
// 0x7AF50 Update: reached through the vtable.
extern "C" __declspec(dllexport) void HarnessSlot0() { CScreen *s = &g_unlockMenu; s->Update(); }

// 0x7B4D0 RaiseGoalCounter: called from 0x7B0B2 with the goal index in ECX (m_target of the screen).
void RaiseGoalCounter(int goal);
extern "C" __declspec(dllexport) void HarnessRaise() { RaiseGoalCounter(g_unlockMenu.m_target); }
