// HUD maths helpers on top of include/core (CVec2, CVec4, Min/Max, MinF/MaxF, Lerp, Abs).
// Lerp, MinF/MaxF and the CVec2 component product moved to include/core (header consolidation).
#ifndef HUD_HUDMATH_H
#define HUD_HUDMATH_H

#include <xmmintrin.h>
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"

// core/maths.h Min/Max (MMX asm, HAND-ASM there) forced inline. With plain `inline` the harness
// calls the out-of-line copies in 0x51970, but the game inlines them there; a __forceinline wrapper
// that only calls the core helper expands it (esc18; the same as profile_001's MaxI/MinI).
// MaxInt(a, b) is core Max(b, a): 0x51B10 stores the lap before the 0, so with right-to-left
// argument evaluation the movd'd zero is the *first* argument.
__forceinline int MinInt(int a, int b)
{
    return Min(a, b);
}

__forceinline int MaxInt(int a, int b)
{
    return Max(b, a);
}

#endif
