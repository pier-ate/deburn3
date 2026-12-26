// track_r056: the game's source file of row 56 of config/xcu/header_profiles.csv. Part of C_vt_003AA0F8.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "track/series.h"
#include "track/lapcounter.h"

// ---- track_003.cpp until q2x (tools/filemerge.py) ----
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
