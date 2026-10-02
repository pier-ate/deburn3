// AI helpers (config/tu_split.csv tu 471, 0x1717B0-0x1718A0). Names are placeholders.
#include "ai/aicar.h"

// FUNCTION: 0x001717b0
// How far b is ahead of a along a's horizontal direction of travel (a's facing when it is
// standing still). Callers: 0x16A7EF (AI target tracking), 0x173011.
float CarGapAhead(const CCarEntity *a, const CCarEntity *b)
{
    CVec4 diff = Vec4Sub(CarPos(a), CarPos(b));
    CVec4 dir = CarVelocity(a);
    dir.y = 0.0f;
    diff.y = 0.0f;
    if (!(LengthSq(dir) < kVec4ZeroLenSq))
        dir.Normalise();
    else
        dir = CarAt(a);
    return 0.0f - diff.Dot(dir);
}

// FUNCTION: 0x00171880
// Caller 0x170951 (the driver update) tests AL.
bool CAIDriver::IsCarFlag1550()
{
    if (m_car)
        return CarFlag1550(m_car);
    return false;
}
