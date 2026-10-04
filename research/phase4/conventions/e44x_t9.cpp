#include "core/vec2.h"
volatile int g0, g1, g2;
void (*volatile g_fp)();
CVec2 g_c;
__declspec(noinline) void L3(const CVec2 *a, const CVec2 *b, int c) { g_c.x = a->x * b->y; g2 = c; }
INL void Helper(float x, int c) { CVec2 p(x, 1.0f), q(2.0f, x); L3(&p, &q, c); }
__declspec(noinline) void Root() { g_fp(); Helper((float)g0, g1); }
extern "C" __declspec(dllexport) void HarnessEntry() { Root(); }
