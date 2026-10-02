// Harness driver for src/score/score_006.cpp.
#include "score/combo.h"
volatile int g_sink;

// 0x18f4f9: lea eax,[ebx+0x11f4]; call
extern "C" __declspec(dllexport) void HarnessEntry(char *racer)
{
    g_sink = ((CScoreCombo *)(racer + 0x11F4))->CurrentEvent();
}
