// Harness driver for src/frontend/flow/C_vt_003AC1D0.cpp.
#define FLOWSCR_80290
#include "flowscreen_standins.h"

C_vt_003AC1D0 g_state2E8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state2E8;
    s->OnMessage(msg, 0, b, c);
}
