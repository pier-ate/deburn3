// Harness driver for src/track/track_003.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "track/lapcounter.h"

// Stand-ins for globals owned by other TUs.
CB3Game      g_game;                   // 0x004A71A0
CLink         g_special;                // 0x004D4798
// CLink's virtuals (g_special needs its vtable).
void CLink::V00() {}
void CLink::V01() { pad004[1] = 1; }
void CLink::V02() { pad004[2] = 2; }
void CLink::V03() { pad004[3] = 3; }
void CLink::V04() { pad004[4] = 4; }
void CLink::V05() { pad004[5] = 5; }
int  CLink::GetLapCount() { return pad004[6]; }

struct CB3HUDLapTimer { char pad[0xd2]; bool last; char pad2[0xdb - 0xd3]; unsigned char lap, laps; };

extern "C" __declspec(dllexport) void HarnessEntry(CB3HUDLapTimer *w)
{
    // 0x60e14: mov ecx,0x4d5270; call; test al,al; je
    if (g_game.lapCounter.IsOnLastLap())
        w->last = g_game.lapCounter.lap[0] + 1 < g_game.lapCounter.numLaps[0];
    w->lap = g_game.lapCounter.lap[0] + 1;
    w->laps = g_game.lapCounter.numLaps[0];
}
