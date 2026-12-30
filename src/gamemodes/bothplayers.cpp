// The test of two offline modes for "both racers are players".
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
#include "gamemodes/offlinemodes.h"

// FUNCTION: 0x000243a0
// Slot 65: on a split screen a takedown is only shown when both are players.
bool CB3Offline2PRoadRageLogic::UseTakedownCamera(const CRacer *a, const CRacer *b)
{
    return a->progress.kind == RACERKIND_PLAYER && b->progress.kind == RACERKIND_PLAYER;
}

// The same body once more; the linker folds the two.
bool CB3Offline2PRaceLogic::UseTakedownCamera(const CRacer *a, const CRacer *b)
{
    return a->progress.kind == RACERKIND_PLAYER && b->progress.kind == RACERKIND_PLAYER;
}
