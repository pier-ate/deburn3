// 0xFEFD0: acos in degrees. Not online code: a lone maths helper (declared in include/core/maths.h)
// placed at the start of the module whose own code follows (0xFF090), like AtanDeg at 0xBFAE0;
// see docs/research/wave1-net.md. Defined here so that tools/ltcgfull.py emits it.
#include "core/maths.h"

// FUNCTION: 0x000FEFD0
float ACosDeg(float c)
{
    return (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
}
