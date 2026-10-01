// Harness driver for src/render/render_024.cpp: call sites like 0xD79F7 (in place, 4 corners).
#include "render/matrix2d.h"

CVec2 g_quad[4];                        // 0x0049FAD0
CVec2 g_quad2[4];                       // 0x0049FAF0
float g_f[8];

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    CMatrix2D m;
    m.x.x = g_f[0]; m.x.y = g_f[1];
    m.y.x = g_f[2]; m.y.y = g_f[3];
    m.t.x = g_f[4]; m.t.y = g_f[5];
    TransformPoints(g_quad, g_quad, 4, m);
    TransformPoints(g_quad2, g_quad, n, m);
}
