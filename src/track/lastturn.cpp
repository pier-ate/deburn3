// The question whether this is the last turn in a round of the crash tournament (not a lap, see track/crashtournament.h).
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
#include "game/b3game.h"
#include "game/racers.h"
#include "track/series.h"
#include "track/crashtournament.h"

// FUNCTION: 0x0002dd30
// Two players at once (the stage g_splitScreenStage, 0x4D4798) take half as many turns.
bool CCrashTournamentTurn::IsLastTurn()
{
    unsigned char turns;
    if (g_game.current && g_game.current == &g_splitScreenStage)
        turns = count[1] / 2;
    else
        turns = count[1];
    return current[1] + 1 >= turns;
}
