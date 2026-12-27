// HUD maths helpers on top of include/core (CVec2, CVec4, Min/Max, MinF/MaxF, Lerp, Abs).
#ifndef HUD_HUDMATH_H
#define HUD_HUDMATH_H

#include <xmmintrin.h>
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"

// core/maths.h Min/Max for functions in which the game expands them (0x51970); must be __forceinline.
// MaxInt(a, b) must be Max(b, a), in that order (0x51B10).
__forceinline int MinInt(int a, int b)
{
    return Min(a, b);
}

__forceinline int MaxInt(int a, int b)
{
    return Max(b, a);
}

#endif
