// Game-mode rules: race results (provisional; config/tu_split.csv tu 40, 0x27CC0-0x27D20,
// .CRT$XCU segment 34; header blocks H1 H2 H3 H5 H4).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/racestats.h"

// FUNCTION: 0x00027cc0
// The opponent gets the result; whichever of the first two racers isn't the opponent has its
// result cleared.
void C_vt_003A93E8::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    if (g_raceState.racers[0] == racer->progress.opponent)
        SetRaceResult(0, &g_raceState.racers[1]->progress);
    else
        SetRaceResult(0, &g_raceState.racers[0]->progress);
}
