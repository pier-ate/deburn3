// Harness driver for src/render/render_011.cpp: call sites shaped like 0x104BC7.
#include "core/vec4.h"

CVec4 g_vecs[4];
int   g_sink;

#pragma inline_depth(0)

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x104BB2: v = obj->dir (copied to a local); if (IsNearZero(v)) ...
    CVec4 v = g_vecs[0];
    g_vecs[2] = v;
    if (IsNearZero(v))
        g_sink = 1;
    if (IsNearZero(g_vecs[1]))
        g_sink = 2;
}

#pragma inline_depth()
