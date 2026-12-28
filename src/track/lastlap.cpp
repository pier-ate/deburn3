// The question whether this is the last turn in a round of the crash tournament (not a lap, see track/lapcounter.h).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/inobject.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "track/series.h"
#include "track/lapcounter.h"

// FUNCTION: 0x0002dd30
// Two players at once (the stage g_special, 0x4D4798) take half as many turns.
bool CCrashTournamentTurn::IsLastTurn()
{
    unsigned char laps;
    if (g_game.current && g_game.current == &g_special)
        laps = numLaps[1] / 2;
    else
        laps = numLaps[1];
    return lap[1] + 1 >= laps;
}
