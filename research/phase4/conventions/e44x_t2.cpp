#include "core/vec2.h"
volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void Mid(int x) { g_fp(); L3(x, 2, 3); }
__declspec(noinline) void Al(int x) {
#ifdef DD
  double d = x; g_u = &d;
#else
  CVec2 k((float)x, 0.0f); g_u = &k;
#endif
  Mid(x); }
extern "C" __declspec(dllexport) void HarnessEntry() { Al(g1); }
