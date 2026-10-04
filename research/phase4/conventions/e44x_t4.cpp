#include "core/vec2.h"
volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void M3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
#ifdef WMID
#define LOC CVec2 k((float)g0, 0.0f); g_u = &k;
#else
#define LOC
#endif
__declspec(noinline) void C1() { LOC g_fp(); L3(g0, 2, 3); }
__declspec(noinline) void C2() { g_fp(); C1(); g_fp(); }
__declspec(noinline) void C3() { g_fp(); C2(); g_fp(); }
__declspec(noinline) void Root() {
#ifndef NOROOT
  CVec2 k((float)g1, 0.0f); g_u = &k;
#endif
  C3(); M3(g1, 5, 6); }
#ifdef INDIRECT
void (*volatile g_root)() = Root;
extern "C" __declspec(dllexport) void HarnessEntry() { g_root(); }
#else
extern "C" __declspec(dllexport) void HarnessEntry() { Root(); }
#endif
