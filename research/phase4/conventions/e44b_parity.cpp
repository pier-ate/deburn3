// E44b (esc19): does an aligned caller change how many parameters a plain leaf takes on the stack?
#include "core/vec2.h"
#include <xmmintrin.h>
__m128 *volatile g_q;
void *volatile g_u;
#include <mmintrin.h>
volatile int g0, g1, g2, g3, g4, g5;
CVec2 *volatile g_k;
void (*volatile g_fp)();
__declspec(noinline) void L1(int a) { g0 = a; }
__declspec(noinline) void L2(int a, int b) { g0 = a; g1 = b; }
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void L4(int a, int b, int c, int d) { g0 = a; g1 = b; g2 = c; g3 = d; }
__declspec(noinline) void L5(int a, int b, int c, int d, int e) { g0 = a; g1 = b; g2 = c; g3 = d; g4 = e; }
__declspec(noinline) void L6(int a, int b, int c, int d, int e, int f) { g0 = a; g1 = b; g2 = c; g3 = d; g4 = e; g5 = f; }
struct S { int m[4];
  __declspec(noinline) void M0() { m[0] = 1; }
  __declspec(noinline) void M1(int a) { m[0] = a; }
  __declspec(noinline) void M2(int a, int b) { m[0] = a; m[1] = b; }
  __declspec(noinline) void M3(int a, int b, int c) { m[0] = a; m[1] = b; m[2] = c; }
  __declspec(noinline) void M4(int a, int b, int c, int d) { m[0] = a; m[1] = b; m[2] = c; m[3] = d; }
};
S g_s;
__declspec(noinline) void Caller(int x)
{
#if defined(ALIGNED) || defined(AE)
    CVec2 k((float)x, 0.0f); g_k = &k;
#elif defined(V16)
    __m128 q; g_q = &q;
#elif defined(UD)
    union TUD { struct { float x, y; } f; double d; } u; u.f.x = (float)x; u.f.y = 0; g_u = &u;
#elif defined(M64)
    struct SM { union { struct { float x, y; } f; __m64 m; }; } u; u.f.x = (float)x; u.f.y = 0; g_u = &u;
#elif defined(LIVED)
    double d = x; g_u = &d;
#elif defined(A16)
    struct __declspec(align(16)) TA16 { float v[4]; } a; a.v[0] = (float)x; g_u = &a;
#elif defined(A4)
    struct __declspec(align(4)) TA4 { float v[2]; } a; a.v[0] = (float)x; g_u = &a;
#elif defined(PARR)
    struct TP { float v[2]; } a; a.v[0] = (float)x; g_u = &a;
#elif defined(PXY)
    struct TQ { float x, y; } a; a.x = (float)x; g_u = &a;
#elif defined(RXY)
    struct __declspec(align(4)) TR { float x, y; } a; a.x = (float)x; g_u = &a;
#elif defined(IARR)
    int a[2]; a[0] = x; g_u = a;
#elif defined(IONE)
    int a = x; g_u = &a;
#elif defined(DEAD8)
    { double d = 0.0; (void)d; }
#endif
    L1(x); L2(x, 2); L3(x, 2, 3); L4(x, 2, 3, 4); L5(x, 2, 3, 4, 5); L6(x, 2, 3, 4, 5, 6);
    g_s.M0(); g_s.M1(x); g_s.M2(x, 2); g_s.M3(x, 2, 3); g_s.M4(x, 2, 3, 4);
}
#ifdef AE
__declspec(noinline) void W1() { CVec2 k(1.0f, 0.0f); g_k = &k; }
__declspec(noinline) void W2() { CVec2 k(2.0f, 0.0f); g_k = &k; }
__declspec(noinline) void W3() { CVec2 k(3.0f, 0.0f); g_k = &k; }
extern "C" __declspec(dllexport) void HarnessEntry() { W1(); W2(); W3(); Caller(g0); }
#else
extern "C" __declspec(dllexport) void HarnessEntry() { Caller(g0); }
#endif
