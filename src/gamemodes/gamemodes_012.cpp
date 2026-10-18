// Game-mode rules, group C race reset (provisional; config/tu_split.csv tu 44, 0x28900-0x28940,
// .CRT$XCU segment 38; header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/gamemode.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"

// FUNCTION: 0x00028900
// Slot 27 of 0x3A9280, 0x3A98A0 and 0x3A9EA0; tail-calls the base (0x241E0).
void CGameModeC::ResetForRace()
{
    for (int i = 0; i < g_raceState.numRacers; i++)
        g_raceState.racers[i]->progress.startTimer = g_k3A7964;
    CB3GameMode::ResetForRace();
}
