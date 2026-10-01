// E34: the conv.h pins on reference / pointer / float / bool params.
#include "conv.h"
struct V { float x, y; };
volatile float gf; volatile int g0, g1;
__declspec(noinline) void R0(const V &v, int k) { gf = v.x; g0 = k; }
__declspec(noinline) void R1(const V &v, int k) { CONV_STACK(v); gf = v.x; g0 = k; }
__declspec(noinline) void R2(const V &v, int k) { CONV_STACK_ASM(v); gf = v.x; g0 = k; }
__declspec(noinline) void P1(const V *p, int k) { CONV_STACK(p); gf = p->x; g0 = k; }
__declspec(noinline) void F0(float f, int k) { gf = f * f; g0 = k; }
__declspec(noinline) void F1(float f, int k) { CONV_STACK(f); gf = f * f; g0 = k; }
__declspec(noinline) void B1(bool b, int k) { CONV_STACK(b); g1 = b; g0 = k; }
V g_v;
extern "C" __declspec(dllexport) void HarnessEntry(int k, float f)
{
    R0(g_v, k); R1(g_v, k); R2(g_v, k); P1(&g_v, k); F0(f, k); F1(f, k); B1(k > 2, k);
}
