// deburn3 web build (wb4): Emscripten's xmmintrin.h, with the reciprocal estimates made bit-exact x86 results
// (x86approx.h: Emscripten computes them exactly, x86 estimates them; the game's vector normalise uses
// _mm_rsqrt_ss).
#pragma once
#include_next <xmmintrin.h>
#include "x86approx.h"

static __inline__ __m128 __attribute__((__always_inline__, __nodebug__)) b3_mm_rsqrt_ps(__m128 a)
{
    __m128 r;
    for (int i = 0; i < 4; i++)
        r[i] = b3_x86_rsqrt_f(a[i]);
    return r;
}
static __inline__ __m128 __attribute__((__always_inline__, __nodebug__)) b3_mm_rsqrt_ss(__m128 a)
{
    a[0] = b3_x86_rsqrt_f(a[0]);
    return a;
}
static __inline__ __m128 __attribute__((__always_inline__, __nodebug__)) b3_mm_rcp_ps(__m128 a)
{
    __m128 r;
    for (int i = 0; i < 4; i++)
        r[i] = b3_x86_rcp_f(a[i]);
    return r;
}
static __inline__ __m128 __attribute__((__always_inline__, __nodebug__)) b3_mm_rcp_ss(__m128 a)
{
    a[0] = b3_x86_rcp_f(a[0]);
    return a;
}
#undef _mm_rsqrt_ps
#define _mm_rsqrt_ps(a) b3_mm_rsqrt_ps(a)
#define _mm_rsqrt_ss(a) b3_mm_rsqrt_ss(a)
#define _mm_rcp_ps(a) b3_mm_rcp_ps(a)
#define _mm_rcp_ss(a) b3_mm_rcp_ss(a)
