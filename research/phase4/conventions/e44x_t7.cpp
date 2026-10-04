volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
#if defined(TA)
struct V2 { __declspec(align(8)) float x; float y; V2() {} V2(float a, float b) { x = a; y = b; } };
#elif defined(TB)
typedef struct __declspec(align(8)) { float x, y; } V2b;
struct V2 : V2b { V2() {} V2(float a, float b) { x = a; y = b; } };
#elif defined(TC)
struct __declspec(align(8)) V2i { float x, y; };
struct V2 { V2i v; V2() {} V2(float a, float b) { v.x = a; v.y = b; } };
#else
struct V2 { float x, y; V2() {} V2(float a, float b) { x = a; y = b; } };
#endif
V2 g_v;
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void Al(int x) {
#ifdef TD
  __declspec(align(8)) V2 k((float)x, 0.0f);
#else
  V2 k((float)x, 0.0f);
#endif
  g_u = &k;
  L3(x, 2, 3); }
__declspec(noinline) void Tmp(int x) { g_v = V2((float)x, 1.0f); g_fp(); }
extern "C" __declspec(dllexport) void HarnessEntry() { Al(g1); Tmp(g0); }
