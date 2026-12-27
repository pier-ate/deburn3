// Harness driver for src/net/normalisefast.cpp. The vector is a stack local passed in EAX
// (`lea eax,[esp+x]; call`); the result is ignored.
#include "core/vec4.h"

float GetDot(const CVec4 *a, const CVec4 *b);

CVec4 g_a, g_b;
float g_out;

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CVec4 *src)
{
    CVec4 a, b;
    a.v = g_a.v;
    b.v = src->v;
    a.NormaliseFast();
    b.NormaliseFast();
    g_a.v = _mm_add_ps(a.v, b.v);
    g_b.v = _mm_sub_ps(a.v, b.v);
}
#pragma inline_depth()
