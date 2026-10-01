// Harness driver for src/net/net_019.cpp. The vector is a stack local passed in EAX
// (`lea eax,[esp+x]; call`); the result is ignored.
#include "core/vec4.h"

float NormaliseFast(CVec4 *p);
float GetDot(const CVec4 *a, const CVec4 *b);

CVec4 g_a, g_b;
float g_out;

extern "C" __declspec(dllexport) void HarnessEntry(CVec4 *src)
{
    CVec4 a, b;
    a.v = g_a.v;
    b.v = src->v;
    NormaliseFast(&a);
    NormaliseFast(&b);
    g_a.v = _mm_add_ps(a.v, b.v);
    g_b.v = _mm_sub_ps(a.v, b.v);
}
