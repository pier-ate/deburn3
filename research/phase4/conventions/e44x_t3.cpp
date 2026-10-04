volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
#if defined(TD)
struct V2 { union { struct { float x, y; }; double d; }; V2() {} V2(float a, float b) { x = a; y = b; } };
#elif defined(TM)
#include <mmintrin.h>
struct V2 { union { struct { float x, y; }; __m64 m; }; V2() {} V2(float a, float b) { x = a; y = b; } };
#elif defined(TP)
#pragma pack(push, 8)
struct V2 { float x, y; double pad[0]; V2() {} V2(float a, float b) { x = a; y = b; } };
#pragma pack(pop)
#else
struct __declspec(align(8)) V2 { float x, y; V2() {} V2(float a, float b) { x = a; y = b; } };
#endif
V2 g_v;
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void Al(int x) {
  V2 k((float)x, 0.0f); g_u = &k;
  L3(x, 2, 3); }
__declspec(noinline) void Tmp(int x) { g_v = V2((float)x, 1.0f); g_fp(); }
extern "C" __declspec(dllexport) void HarnessEntry() { Al(g1); Tmp(g0); }
