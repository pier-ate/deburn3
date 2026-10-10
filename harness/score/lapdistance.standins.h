// Shared stand-in: CRaceProgress::LapDistance (0x194380, score.cpp) with the real body, so callers see its clobbers
// (EAX, EDX, XMM0-3) and the compiler passes this in ECX as the game does.
#include "game/racers.h"
// ---- 0x194380 CRaceProgress::LapDistance (this=ECX, ret XMM0)
float CRaceProgress::LapDistance()
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (split)
        start = sp[split - 1].distance;
    float seg = sp[split].distance - start;
    if (g_raceState.pointToPoint)
        return splitFrac * seg + start;
    return RaceLength(*(int *)((char *)this + 0x350) + 1) + (splitFrac * seg + start);
}
