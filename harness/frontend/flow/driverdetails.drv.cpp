// Harness driver for src/frontend/flow/driverdetails.cpp.
#define FLOWSCR_818F0
#include "flowscreen_standins.h"

CB3MyBurnoutStatsState g_state300;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state300;
    s->OnMessage(msg, 0, b, c);
}
