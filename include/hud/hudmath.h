// HUD maths helpers on top of include/core (CVec2, CVec4, Min/Max, Abs).
//
// MERGE ITEM: Lerp, the CVec2 component product and MinF/MaxF are not HUD-specific and could move
// into include/core/vec4.h, vec2.h and maths.h.
#ifndef HUD_HUDMATH_H
#define HUD_HUDMATH_H

#include <xmmintrin.h>
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"

// Component-wise product. Used as `size * CVec2(1.0f, 0.5f)` in sprite placement: x*1 folds away,
// but the operand is still built in memory and copied, which is the pattern at 0x51790/0x50300.
inline CVec2 operator*(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    return r;
}

// a + (b - a) * t in SSE inline asm. The HUD code spills both addresses to stack slots (b's
// first) and reloads them into ESI/EDI. Referencing the parameters directly in the asm (as
// references or as pointers) lets VC fold a constant address into `mov esi, imm`; going through
// pointer locals reproduces the spill.
inline CVec4 Lerp(const CVec4 &a, const CVec4 &b, float t)
{
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
}

// MMX integer min/max, __forceinline. core/maths.h's Min/Max (plain `inline`) are NOT expanded in
// 0x51970 under the harness (it calls the out-of-line copies), but the game inlines them there.
// MaxInt also differs from core Max in which operand it movd's: 0x51B10 stores the lap before the
// 0, which with right-to-left argument evaluation means the movd'd zero is the *first* argument.
// MERGE ITEM: reconcile with core Min/Max (budget-dependent inlining; operand order).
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

// SSE min/max in inline asm (arguments spilled, result through memory): 0xF6954, 0x4FD36.
inline float MinF(float a, float b)
{
    float r;
    __asm
    {
        movss   xmm0, a
        minss   xmm0, b
        movss   r, xmm0
    }
    return r;
}

inline float MaxF(float a, float b)
{
    float r;
    __asm
    {
        movss   xmm0, a
        maxss   xmm0, b
        movss   r, xmm0
    }
    return r;
}

#endif
