#include "core/vec2.h"
volatile int g0, g1, g2;
void *volatile g_u;
void (*volatile g_fp)();
CVec2 g_a, g_b, g_c;
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
inline void Bump() { CVec2 p = g_a; p.y += 150.0f; g_c = p; }
inline void BumpEsc() { CVec2 p = g_a; p.y += 150.0f; g_u = &p; }
__declspec(noinline) void Root() {
#if defined(IA)
  g_c = g_a + g_b;
#elif defined(IB)
  Bump();
#elif defined(IC)
  BumpEsc();
#elif defined(ID)
  CVec2 p = g_a; p.y += 150.0f; g_c = p;
#endif
  L3(g0, 9, g2);
}
extern "C" __declspec(dllexport) void HarnessEntry() { Root(); }
