// E44c (esc19): which caller property limits a callee to two scratch-register parameters?
#include "core/vec2.h"
volatile int g0, g1, g2, g3;
void *volatile g_u;
void (*volatile g_fp)();
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void K3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; g_fp(); }
__declspec(noinline) void Plain(int x) { L3(x, 2, 3); K3(x, 4, 5); }
__declspec(noinline) void Al(int x)
{
#if defined(F2)
    { CVec2 k((float)x, 0.0f); g_u = &k; g_fp(); }
    L3(x, 2, 3); K3(x, 4, 5);
#elif defined(F4)
    L3(x, 2, 3); K3(x, 4, 5);
    { CVec2 k((float)x, 0.0f); g_u = &k; g_fp(); }
#elif defined(F5)
    CVec2 k((float)x, 0.0f); k.y = 2.0f; g0 = (int)k.x; g1 = (int)k.y;
    L3(x, 2, 3); K3(x, 4, 5);
#elif defined(F6)
    if (x == 7) { CVec2 k((float)x, 0.0f); g_u = &k; g_fp(); return; }
    L3(x, 2, 3); K3(x, 4, 5);
#else
    CVec2 k((float)x, 0.0f); g_u = &k;
    L3(x, 2, 3); K3(x, 4, 5);
#endif
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
#ifdef F1
    Plain(g0);
#endif
    Al(g1);
}
