// AI helpers (config/tu_split.csv tu 471, 0x1717B0-0x1718A0). Names are placeholders.
#include "ai/aicar.h"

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
