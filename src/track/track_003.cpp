// Lap test (config/tu_split.csv tu 53, 0x2DD30-0x2DD80).
#include "game/raceobj.h"
#include "track/lapcounter.h"

// FUNCTION: 0x0002dd30
// In the g_special mode (0x4D4798, see raceobj.h) the race lasts half the laps.
bool CLapCounter::IsOnLastLap()
{
    unsigned char laps;
    if (g_game.current && g_game.current == &g_special)
        laps = numLaps[1] / 2;
    else
        laps = numLaps[1];
    return lap[1] + 1 >= laps;
}
