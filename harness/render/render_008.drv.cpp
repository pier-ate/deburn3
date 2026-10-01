// Harness driver for src/render/render_008.cpp (run with rw.standins.cpp).
#include "render/vec4ext.h"
#include "core/matrix.h"

void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count);
void ResetEffectStates();

CVec4   g_v[16];
CMatrix g_m;
float   g_f;
int     g_sink;

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // 0x10A0F8: v = a * s (stack, 16-aligned); if (LengthSq(v) > 1.0f) ...
    CVec4 v;
    v.v = _mm_mul_ps(g_v[0].v, _mm_load1_ps(&g_f));
    if (LengthSq(v) > 1.0f)
        g_sink = 1;
    // 0x10AEFA: in-place transform of a vertex list.
    TransformPointsSSE(&g_m, g_v, g_v, n);
    ResetEffectStates();
}
#pragma inline_depth()
