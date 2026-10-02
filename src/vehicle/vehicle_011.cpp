// Race results (provisional; config/tu_split.csv tu 491, 0x18E820-0x18EA50, .CRT$XCU segment
// 472; header blocks H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "vehicle/raceresults.h"

// FUNCTION: 0x0018e820
bool CRaceResults::Init()
{
    count = 0;
    localSlot = g_raceState.racerPool[0].progress.slot;
    for (int i = 0; i < 6; i++)
        enabled[i] = 1;
    modeValue = g_race.current->mode->Slot11();
    return true;
}

// FUNCTION: 0x0018e860  (NONMATCHING: the game loads the second element first; register roles match)
// qsort order: racers ahead first.
int CompareRacers(const void *a, const void *b)
{
    const CRacer *rb = *(CRacer *const *)b;
    const CRacer *ra = *(CRacer *const *)a;
    return RaceProgressAhead(&rb->progress, &ra->progress) ? -1 : 1;
}
