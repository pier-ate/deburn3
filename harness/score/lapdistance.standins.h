// Shared stand-in: CRaceProgress::LapDistance (0x194380, score.cpp) with the real body (copied from hud_standins.h).
#include "game/racers.h"
// ---- 0x194380 CRaceProgress::LapDistance (this=ECX, ret XMM0)
float CRaceProgress::LapDistance()
{
    int n = g_raceState.numSplits;
    if (n == 0)
        return 0.0f;
    CSplit *splits = g_raceState.splits;
    float start = 0.0f;
    if (split)
        start = splits[split - 1].distance;
    float len = splits[split].distance - start;
    if (g_raceState.pointToPoint)
        return splitFrac * len + start;
    return (float)lap * splits[n - 1].distance + splitFrac * len + start;
}

