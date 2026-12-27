// Harness driver for src/frontend/flow/renameprofile.cpp.
#define FLOWSCR_7EB60
#include "flowscreen_standins.h"

C_vt_003AC1DC g_state380;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state380;
    s->OnMessage(msg, 0, b, c);
}
