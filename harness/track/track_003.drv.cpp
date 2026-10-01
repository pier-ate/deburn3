// Harness driver for src/track/track_003.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "track/lapcounter.h"

// Stand-ins for globals owned by other TUs.
CRaceObj      g_race;                   // 0x004A71A0
CLink         g_special;                // 0x004D4798
CLapCounter g_lapCounter;           // 0x004D5270

struct CLapWidget { char pad[0xd2]; bool last; char pad2[0xdb - 0xd3]; unsigned char lap, laps; };

extern "C" __declspec(dllexport) void HarnessEntry(CLapWidget *w)
{
    // 0x60e14: mov ecx,0x4d5270; call; test al,al; je
    if (g_lapCounter.IsOnLastLap())
        w->last = g_lapCounter.lap[0] + 1 < g_lapCounter.numLaps[0];
    w->lap = g_lapCounter.lap[0] + 1;
    w->laps = g_lapCounter.numLaps[0];
}
