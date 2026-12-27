// Harness driver for src/frontend/flow/progress.cpp.
#define FLOWSCR_80290
#include "flowscreen_standins.h"

CB3MyBurnoutProgressState g_state2E8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state2E8;
    s->OnMessage(msg, 0, b, c);
}
