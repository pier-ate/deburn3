// tools/x86approx/check.c (wb4): port/web/include/x86approx.h's emulation against this CPU's RSQRTSS / RCPSS for
// every 32-bit input (with the game's DAZ + FTZ set, as the native build runs, and without). Exit 0 if all equal.
#include <stdio.h>
#include <string.h>
#include <xmmintrin.h>
#include "../../port/web/include/x86approx.h"     // (not on the include path: port/web/include shadows MSVC's)

static unsigned long long Run(void)
{
    unsigned long long bad = 0;
    unsigned x = 0;
    do {
        float f;
        memcpy(&f, &x, 4);
        __m128 v = _mm_set_ss(f);
        float a = _mm_cvtss_f32(_mm_rsqrt_ss(v)), b = _mm_cvtss_f32(_mm_rcp_ss(v));
        unsigned ua, ub;
        memcpy(&ua, &a, 4);
        memcpy(&ub, &b, 4);
        if (ua != b3_x86_rsqrt_bits(x) || ub != b3_x86_rcp_bits(x)) {
            if (bad < 8)
                printf("  %08X: rsqrt hw %08X emu %08X, rcp hw %08X emu %08X\n", x, ua, b3_x86_rsqrt_bits(x), ub,
                       b3_x86_rcp_bits(x));
            bad++;
        }
        x++;
    } while (x != 0);
    return bad;
}

int main(void)
{
    unsigned long long a = Run();
    printf("default MXCSR: %llu mismatches\n", a);
    _mm_setcsr(_mm_getcsr() | 0x8040);      // FTZ + DAZ (the game's mode)
    unsigned long long b = Run();
    printf("DAZ + FTZ: %llu mismatches\n", b);
    return a || b;
}
