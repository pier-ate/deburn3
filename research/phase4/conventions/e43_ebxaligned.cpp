// E43 (esc15): a lone `this` in EBX direct when the caller is in stack-alignment mode (R7a/R7d).
#include <xmmintrin.h>
#include "core/conv.h"
volatile int g0, g1, g2, g3;
int g_arr[16];
volatile int g_n;
void (*volatile g_fp)();
__m128 *volatile g_keep;
double *volatile g_dk;
struct S {
    int m0, m1, m2, m3;
    void P0(int a);     // 2 loop locals + this, a pinned (ret 4) [like 0x17CBB0]
    void P1(int a);     // as P0, own aligned local
    void P2(int a);     // as P0, a not pinned
    void P3();          // no stack param
    void P4(int a);     // one loop local + this
    void P5();          // ESI/EDI written by an inline memcpy
    void P7();          // P3 + calls a W leaf (NEED)
    void P8();          // P3 + own and-esp-16 + W leaf
    void P6();          // 2 loop locals + this, this used only after the loop
};
#define LOOP2 { int *p = g_arr; for (int n = g_n; n; n--, p++) { g_fp(); *p = n; } }
void S::P0(int a) { CONV_STACK(a); g_fp(); g0 = m0; LOOP2 g1 = m2; g2 = m3 + a; }
void S::P1(int a) { CONV_STACK(a); __m128 k; g_keep = &k; g_fp(); g0 = m0; LOOP2 g1 = m2; g2 = m3 + a; }
void S::P2(int a) { g_fp(); g0 = m0; LOOP2 g1 = m2; g2 = m3 + a; }
void S::P3() { g_fp(); g0 = m0; LOOP2 g1 = m2; g2 = m3; }
void S::P4(int a) { CONV_STACK(a); g_fp(); g0 = m0; for (int n = g_n; n; n--) { g_fp(); g3 = n; } g1 = m2; g2 = m3 + a; }
#include <string.h>
#pragma intrinsic(memcpy)
char g_buf[64], g_src[64];
void S::P5() { g_fp(); g0 = m0; memcpy(g_buf, g_src, g_n); g_fp(); g1 = m2; g2 = m3; }
void S::P6() { LOOP2 g_fp(); g1 = m2; g2 = m3; }
__declspec(noinline) void WLeaf() { double d = 0.0; (void)d; g_fp(); }
void S::P7() { g_fp(); g0 = m0; LOOP2 WLeaf(); g1 = m2; g2 = m3; }
void S::P8() { __m128 k; g_keep = &k; g_fp(); g0 = m0; LOOP2 WLeaf(); g1 = m2; g2 = m3; }
S g_s[4];
__declspec(noinline) void Aligned()
{
#if defined(NOALIGN)
#elif defined(DBL)
    double d = g0; g_dk = &d;
#elif defined(DEADALIGN)
    { __m128 k; (void)k; }
#else
    __m128 k; g_keep = &k;
#endif
#ifdef PTRLOOP
    for (S *s = g_s; s < g_s + g_n; s++) s->P3();
#endif
#ifdef LOOPCALL
    for (int i = 0; i < g_n; i++) g_s[i].P0(i);
#else
    g_s[0].P0(g0);
#endif
    g_s[1].P1(g1); g_s[2].P2(g2); g_s[3].P3(); g_s[0].P4(g3); g_s[1].P5(); g_s[2].P6(); g_s[3].P7(); g_s[0].P8();
    g_fp();
}
extern "C" __declspec(dllexport) void HarnessEntry() { Aligned(); }
