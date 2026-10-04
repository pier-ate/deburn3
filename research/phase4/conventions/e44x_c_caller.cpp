#include "core/vec2.h"
volatile int g0, g1, g2;
void *volatile g_u;
void L3(int a, int b, int c);
__declspec(noinline) void Al(int x) { CVec2 k((float)x, 0.0f); g_u = &k; L3(x, 2, 3); }
extern "C" __declspec(dllexport) void HarnessEntry() { Al(g1); }
