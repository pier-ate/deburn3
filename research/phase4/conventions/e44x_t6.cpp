#include "core/vec2.h"
volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
#define P(n) __declspec(noinline) void P##n() { g_fp(); L3(g0, n, g1); }
P(1) P(2) P(3) P(4) P(5) P(6) P(7) P(8)
__declspec(noinline) void Root() {
  CVec2 k((float)g1, 0.0f); g_u = &k;
#ifdef DIRECT
  L3(g0, 9, g2);
#else
  P1();
#endif
}
extern "C" __declspec(dllexport) void HarnessEntry() { Root(); P2(); P3(); P4(); P5(); P6(); P7(); P8(); }
