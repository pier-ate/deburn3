// 0xFEFD0: acos in degrees. Not online code: a lone maths helper, almost certainly the
// out-of-line copy of a core/maths.h inline (like AtanDeg at 0xBFAE0) placed at the start of the
// module whose own code follows (0xFF090), see docs/research/wave1-net.md. Callers: the car
// physics (0x118BA8, 0x12A60D), which push the float and read XMM0.
//
// MERGE: move ACosDeg into include/core/maths.h (after AtanDeg) and turn this into a
// HEADER_INLINE marker.
#include "core/maths.h"

// FUNCTION: 0x000FEFD0
float ACosDeg(float c)
{
    return (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
}
