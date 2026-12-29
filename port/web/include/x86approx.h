// deburn3 web build (wb4): the x86 SSE reciprocal estimates, bit for bit.
//
// RSQRTSS / RSQRTPS and RCPSS / RCPPS are approximations (about 12 bits) whose exact results are the CPU's own;
// Emscripten's xmmintrin.h computes 1 / sqrt(x) and 1 / x exactly instead. The game normalises vectors with
// _mm_rsqrt_ss (core/vec4.h CVec4::Normalise 0xFF030, core/anglebetween.h, world/markerboard, crashdirector, audio/trackaudio, net), so
// every such normalise differed from the native build in the low bits. These are table lookups of an Intel CPU's
// results (x86approx_table.inc, written by tools/x86approx.py on the machine whose native build is the reference:
// RSQRTSS depends on the exponent's parity and the top 10 mantissa bits, RCPSS on the top 11; tools/x86approx.py
// --check compares this emulation with the hardware for every float). AMD CPUs give other estimates, so the native
// build itself differs between CPU vendors here.
//
// port/web/include/xmmintrin.h maps _mm_rsqrt_ss / _ps and _mm_rcp_ss / _ps onto these. Plain C in the scalar part, so
// the native check can compile it.
#ifndef B3_X86APPROX_H
#define B3_X86APPROX_H

#include "x86approx_table.inc"

static inline unsigned b3_x86_rsqrt_bits(unsigned x)
{
    unsigned e = (x >> 23) & 0xFF;
    if (e == 0xFF)
        return (x & 0x7FFFFF) ? (x | 0x400000) : (x & 0x80000000u) ? 0xFFC00000u : 0u;   // NaN quieted; +inf -> 0
    if (e == 0)
        return (x & 0x80000000u) | 0x7F800000u;     // zero and denormals (treated as zero): signed infinity
    if (x & 0x80000000u)
        return 0xFFC00000u;                         // negative: the default NaN
    unsigned t = kB3RsqrtTable[((e & 1) << 10) | ((x >> 13) & 1023)];
    int eb = 126 + (int)(e & 1);
    int re = (int)(t >> 23) - ((int)e - eb) / 2;
    return ((unsigned)re << 23) | (t & 0x7FFFFF);
}

static inline unsigned b3_x86_rcp_bits(unsigned x)
{
    unsigned e = (x >> 23) & 0xFF, s = x & 0x80000000u;
    if (e == 0xFF)
        return (x & 0x7FFFFF) ? (x | 0x400000) : s;   // NaN quieted; +-inf -> +-0
    if (e == 0)
        return s | 0x7F800000u;                      // zero and denormals: signed infinity
    unsigned t = kB3RcpTable[(x >> 12) & 2047];
    int re = (int)(t >> 23) - ((int)e - 127);
    if (re <= 0)
        return s;                                    // a denormal result is flushed to zero
    return s | ((unsigned)re << 23) | (t & 0x7FFFFF);
}

static inline float b3_x86_rsqrt_f(float f)
{
    union { float f; unsigned u; } a, r;
    a.f = f;
    r.u = b3_x86_rsqrt_bits(a.u);
    return r.f;
}

static inline float b3_x86_rcp_f(float f)
{
    union { float f; unsigned u; } a, r;
    a.f = f;
    r.u = b3_x86_rcp_bits(a.u);
    return r.f;
}

#endif
