// Harness driver for src/render/render_005.cpp: out-of-line copies of CVec4 header inlines,
// called the way the big render/frontend functions call them (0x34B92, 0xFF339).
#include "render/vec4ext.h"

CVec4 g_v[8];
float g_f[4];

#pragma inline_depth(0)

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x34B84: r = MulInPlace(a, b); r is used afterwards, a too.
    CVec4 a = g_v[i], b = g_v[i + 1];
    CVec4 r = MulInPlace(a, b);
    g_v[2] = r;
    g_v[3] = a;

    // 0xFF332: c = Cross(x, y) with x in ECX, y pushed (caller pops).
    CVec4 c = Cross(g_v[4], g_v[i + 2]);
    g_v[5] = c;
    CVec4 d = Cross(c, g_v[6]);
    g_v[7] = d;
}

#pragma inline_depth()
