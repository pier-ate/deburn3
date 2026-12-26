// AI helpers (config/tu_split.csv tu 471, 0x1717B0-0x1718A0). Names are placeholders.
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
#include "core/consts/oldnames.h"
#include "ai/aicar.h"

// The file's own constants (row 470 of config/xcu/header_profiles.csv): how many places a human player may be ahead of an AI racer, per game
// mode. The only reader is 0x1734C0 in ai_016.cpp.
extern const int kiRankSlack[7] = { 1, 1, 2, 2, 3, 3, 1 };              // 0x003A29EC

// FUNCTION: 0x001717b0
// How far b is ahead of a along a's horizontal direction of travel (a's facing when it is
// standing still). Callers: 0x16A7EF (AI target tracking), 0x173011.
float CarGapAhead(const CCarEntity *a, const CCarEntity *b)
{
    CVec4 diff = Vec4Sub(a->m_world.row[3], b->m_world.row[3]);
    CVec4 dir = a->m_velocity;
    dir.y = 0.0f;
    diff.y = 0.0f;
    if (!(LengthSq(dir) < kVec4ZeroLenSq))
        dir.Normalise();
    else
        dir = a->m_world.row[2];
    return 0.0f - diff.Dot(dir);
}

// FUNCTION: 0x00171880
// Caller 0x170951 (the driver update) tests AL.
bool CAIDriver::IsCarFlag1550()
{
    if (m_car)
        return m_car->m_1550;
    return false;
}
