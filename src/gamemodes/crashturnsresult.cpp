// The race result of the mode for two racers, CB3Offline2PCrashPartyLogic.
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
#include "gamemodes/offlinemodes.h"
#include "gamemodes/racestats.h"

// FUNCTION: 0x00027cc0
// The crashed car's racer gets the result; the other one of the first two racers has its result cleared.
// `racer` is really the car (CCarEntity).
void CB3Offline2PCrashPartyLogic::OnCrashStart(CRacer *racer, const CRaceResult *result)
{
    HandleCrashStart(result, &((CCarEntity *)racer)->m_racer->progress);
    if (g_raceState.racers[0] == ((CCarEntity *)racer)->m_racer)
        HandleCrashStart(0, &g_raceState.racers[1]->progress);
    else
        HandleCrashStart(0, &g_raceState.racers[0]->progress);
}
