#include "core/vec2.h"
volatile int g0, g1, g2; volatile bool gb; volatile float gf;
void *volatile g_u;
void (*volatile g_fp)();
__declspec(noinline) void LB(int a, int b, bool c) { g0 = a; g1 = b; gb = c; }
__declspec(noinline) void LP(int *a, int *b, int *c) { g0 = *a; g1 = *b; g2 = *c; }
__declspec(noinline) void LF(int *a, float *b, float *c) { gf = *b * *c; g0 = *a; }
__declspec(noinline) void LS(int a, int b, int c) { g0 = a << c; g1 = b; }
__declspec(noinline) void Root() {
#ifndef NOROOT
  CVec2 k((float)g1, 0.0f); g_u = &k;
#endif
  LB(g0, 1, g1 == 3); LP((int*)&g0, (int*)&g1, (int*)&g2); LF((int*)&g0, (float*)&g1, (float*)&g2); LS(g0, g1, g2); }
extern "C" __declspec(dllexport) void HarnessEntry() { Root(); }
