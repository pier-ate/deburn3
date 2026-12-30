// How a crash starts in the Crash Party with two controllers (CB3Offline2PCrashPartyLogic) and in the Team Crush, which derives from it.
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
// The crash counts for both of the first two racers: for the one whose car it is with its cause, for the other one without
// (HandleCrashStart, score/score.cpp, clears the cause, but counts the crash and starts the crash's record all the same).
void CB3Offline2PCrashPartyLogic::OnCrashStart(CCarEntity *car, const CRaceResult *result)
{
    HandleCrashStart(result, &car->m_racer->progress);
    if (g_raceState.racers[0] == car->m_racer)
        HandleCrashStart(0, &g_raceState.racers[1]->progress);
    else
        HandleCrashStart(0, &g_raceState.racers[0]->progress);
}
