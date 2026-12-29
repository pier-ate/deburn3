// Two small helpers of the AI drivers. Their names are ours.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "ai/cargap.h"
#include "game/racers.h"

// How many places a human player may be ahead of an AI racer and still count as just ahead of it, by the category of the first
// player's car. The only reader is HumanJustAhead in b3aidriver.cpp (inlined in 0x1734C0).
extern const int kiRankSlack[7] = { 1, 1, 2, 2, 3, 3, 1 };              // 0x003A29EC

// FUNCTION: 0x001717b0
// How many metres b is ahead of a along the road at a (along a's own direction when it has no road); below 0 when it is behind.
float CarGapAhead(const CRacer *a, const CRacer *b)
{
    CVec4 diff = Vec4Sub(a->Position(), b->Position());
    CVec4 dir = a->progress.RoadDirection();
    dir.y = 0.0f;
    diff.y = 0.0f;
    if (!(LengthSq(dir) < kVec4ZeroLenSq))
        dir.Normalise();
    else
        dir = a->At();
    return 0.0f - diff.Dot(dir);
}

// FUNCTION: 0x00171880
// Whether the racer has a car that is simulated in full (asked by the AI car's update, 0x170951, which looks after the cars out
// of the player's range only if this is false).
bool CRacer::HasFullPhysics()
{
    if (progress.car)
        return progress.car->m_fullPhysics;
    return false;
}
