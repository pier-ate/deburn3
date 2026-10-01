// HUD maths helpers on top of include/core (CVec2, CVec4, Min/Max, MinF/MaxF, Lerp, Abs).
// Lerp, MinF/MaxF and the CVec2 component product moved to include/core (header consolidation).
#ifndef HUD_HUDMATH_H
#define HUD_HUDMATH_H

#include <xmmintrin.h>
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"

// MMX integer min/max, __forceinline. core/maths.h's Min/Max (plain `inline`) are NOT expanded in
// 0x51970 under the harness (it calls the out-of-line copies), but the game inlines them there.
// MaxInt also differs from core Max in which operand it movd's: 0x51B10 stores the lap before the
// 0, which with right-to-left argument evaluation means the movd'd zero is the *first* argument.
// Reconciliation (header consolidation): MinInt has core Min's body, and MaxInt(a, b) has core
// Max(b, a)'s body, so the operand order is only a naming difference. What still differs is
// __forceinline: with plain `inline`, the harness calls the out-of-line copies in 0x51970. Kept
// here until it is known whether that is a harness inlining-budget artefact.
__forceinline int MinInt(int a, int b)
{
    int r;
    __asm
    {
        movd    mm0, a
        movd    mm1, b
        pcmpgtd mm0, mm1
        pand    mm1, mm0
        pandn   mm0, qword ptr a
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
}

__forceinline int MaxInt(int a, int b)
{
    int r;
    __asm
    {
        movd    mm0, a
        movd    mm1, a
        pcmpgtd mm0, qword ptr b
        pand    mm1, mm0
        pandn   mm0, qword ptr b
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
}

#endif
