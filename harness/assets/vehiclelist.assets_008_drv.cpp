// Harness driver for src/assets/assets_008.cpp: call sites shaped like the originals.
#include "assets/progressiondata.h"
#include "../common/pin.h"

// 19 other callers use the out-of-line cdecl copy; taking its address keeps it (and cdecl).
PIN_FUNC(FindCrashEventIndex);
extern volatile int g_sink;
void CheckProgressionData();
CChallengeInfo *FindCrashEventChallenge(int index);

extern "C" __declspec(dllexport) void HarnessEntry_assets_008(CgsID id, int i)
{
    CheckProgressionData();                   // 0x1619b: plain call during game-object init
    g_sink = FindCrashEventIndex(id);      // push hi; push lo; call; add esp,8
    if (FindCrashEventIndex(id + 1) < 0)
        g_sink = 2;
    g_sink = (int)FindCrashEventChallenge(i);       // 0x1e305: push; call; add esp,4
}
