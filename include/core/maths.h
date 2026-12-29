// Scalar maths helpers and constants.
//
// HAND-ASM: these are Criterion's own inline-asm helpers, not compiler output: x87 for the float
// functions (fabs, fsin, fcos, fptan, fpatan, fist), SSE for Sqrt, MinF, MaxF and ClampF, MMX for the integer Min and Max. The
// library functions or intrinsics in their place give other code (docs/research/ltcg-matching.md, "Inline asm: when and
// how"). Each helper has a plain C body for non-x86 builds (#else of _M_IX86).
//
// Angles are in radians, except in the functions with Deg in their name.
//
// Each __asm statement runs to the end of its line, so one-line asm statements can't share a line
// with the closing brace.
#ifndef CORE_MATHS_H
#define CORE_MATHS_H

#include <xmmintrin.h>
#include "core/defs.h"
#if !defined(_M_IX86)
#include <math.h>                      // portable fallbacks below (the x86 build keeps the original asm)
#endif

// Float constants. They must be float literals: a double literal gives another constant.
#define PI              3.1415927f
#define DEG_TO_RAD      0.017453292f    // 0x3A1248 (pool)
#define RAD_TO_DEG      57.29578f
#define SQRT2           1.4142135f      // 0x3A34B8 (pool)

// ---------------------------------------------------------------------------------------------
// Integer min/max: MMX compare-and-select in inline asm. `pandn mm0, a` reads 8 bytes, so the upper
// half is whatever lies behind a; it is ignored.

// 0x000114E0 (out-of-line copy)
inline int Min(int a, int b)
{
#if defined(_M_IX86)
    int r;
    __asm {
        movd    mm0, a
        movd    mm1, b
        pcmpgtd mm0, mm1        // mask = a > b
        pand    mm1, mm0        // b & mask
        pandn   mm0, a          // a & ~mask
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
#else
    return a < b ? a : b;
#endif
}

// 0x00011510 (out-of-line copy)
inline int Max(int a, int b)
{
#if defined(_M_IX86)
    int r;
    __asm {
        movd    mm0, b
        movd    mm1, b
        pcmpgtd mm0, a          // mask = b > a
        pand    mm1, mm0        // b & mask
        pandn   mm0, a          // a & ~mask
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
#else
    return a > b ? a : b;
#endif
}

// 0x00013B80 (out-of-line copy): x limited to [lo, hi].
inline int Clamp(int x, int lo, int hi)
{
    return Min(Max(x, lo), hi);
}

// ---------------------------------------------------------------------------------------------
// x87 helpers.

inline float Abs(float x)
{
#if defined(_M_IX86)
    __asm fld x
    __asm fabs
    __asm fstp x
    return x;
#else
    return fabsf(x);
#endif
}

// Integer absolute value in inline asm (cdq / xor / sub), as in the world streamer (0x19D100).
inline int AbsInt(int x)
{
#if defined(_M_IX86)
    int r;
    __asm {
        mov     eax, x
        cdq
        xor     eax, edx
        sub     eax, edx
        mov     r, eax
    }
    return r;
#else
    return x < 0 ? -x : x;
#endif
}

inline float Sin(float x)
{
#if defined(_M_IX86)
    float r;
    __asm fld x
    __asm fsin
    __asm fstp r
    return r;
#else
    return sinf(x);
#endif
}

inline float Cos(float x)
{
#if defined(_M_IX86)
    float r;
    __asm fld x
    __asm fcos
    __asm fstp r
    return r;
#else
    return cosf(x);
#endif
}

// x87 tangent (fptan pushes 1.0, which is dropped). Used by the view camera.
inline float Tan(float x)
{
#if defined(_M_IX86)
    float r;
    __asm fld x
    __asm fptan
    __asm ffree st(0)
    __asm fincstp
    __asm fstp r
    return r;
#else
    return tanf(x);
#endif
}

inline float ATan2(float y, float x)
{
#if defined(_M_IX86)
    float r;
    __asm fld y
    __asm fld x
    __asm fpatan
    __asm fstp r
    return r;
#else
    return atan2f(y, x);
#endif
}

// SSE float min/max, also inline asm. Out-of-line copy of MaxF at 0x000198E0; MinF has no known copy.
inline float MinF(float a, float b)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm minss xmm0, b
    __asm movss r, xmm0
    return r;
#else
    return a < b ? a : b;
#endif
}

inline float MaxF(float a, float b)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm maxss xmm0, b
    __asm movss r, xmm0
    return r;
#else
    return a > b ? a : b;
#endif
}

// x clamped to [lo, hi], in one asm block (maxss, then minss). Used by 0x135740, 0x152400 (audio) and
// 0x168D60 (ai). No out-of-line copy is known.
inline float ClampF(float x, float lo, float hi)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, x
    __asm maxss xmm0, lo
    __asm minss xmm0, hi
    __asm movss r, xmm0
    return r;
#else
    float r = x > lo ? x : lo;
    return r < hi ? r : hi;
#endif
}

// Floor via fist/fisub and the sign of the remainder; out-of-line copy at 0x0001AF40.
inline float Floor(float x)
{
#if defined(_M_IX86)
    int i;
    float rem;
    __asm {
        fld   x
        fist  i
        fisub i
        fstp  rem
        mov   eax, i
        mov   edx, rem
        add   edx, 0x7fffffff     // carry if rem < 0 (sign bit set, nonzero)
        sbb   eax, 0
        mov   i, eax
    }
    return (float)i;
#else
    return floorf(x);
#endif
}

#ifndef CORE_ANGLESDEG_H
// atan in degrees; out-of-line copy at 0x000BFAE0. The files that use it include core/anglesdeg.h first and get that copy instead.
// This one must stay for the other files, although they do not use it: removing it changes their code.
inline float AtanDeg(float t)
{
    return ATan2(t, 1.0f) * RAD_TO_DEG;
}
#endif

// Square root: SSE, but also inline asm.
inline float Sqrt(float x)
{
#if defined(_M_IX86)
    float r;
    __asm sqrtss xmm0, x
    __asm movss r, xmm0
    return r;
#else
    return sqrtf(x);
#endif
}

// acos in degrees (0x000FEFD0; used by the car physics, 0x118BA8 and 0x12A60D). Defined in
// src/net/acosdeg.cpp.
float ACosDeg(float c);

// |x| within 2^-16 of zero. Out-of-line copy at 0x00019FB0, called by the car physics (0x104BA5,
// 0x1244EC, 0x12FAF2).
inline bool IsNearZero(float x)
{
    if (Abs(x) <= 1.5258789e-05f)
        return true;
    return false;
}

// Linear interpolation between two endpoints. The step must be a statement of its own: as one expression
// `a + (b - a) * t` with constant endpoints the compiler turns the sum round (0xC4450). The game's odd
// constants (0.20000005 = 1.2f - 1.0f) show where a lerp between literal end points was used.
inline float LerpF(float a, float b, float t)
{
    float d = (b - a) * t;
    return d + a;
}

#endif
