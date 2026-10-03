// Harness driver for src/frontend/screens/awarddebug.cpp.
#include "frontend/p17_fe.h"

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
