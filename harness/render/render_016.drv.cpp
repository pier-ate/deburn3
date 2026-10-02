// Harness driver for src/render/render_016.cpp. 0x187896 etc.: pool in ECX, pos in EDX, 4 pushes.
#include "render/glowpool.h"

CGlowPool *g_pools;
RwV3d *g_glowPos;
CVec4 *g_glowDir;
float g_glowSize;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_pools[i].Add(*g_glowPos, *g_glowDir, 800.0f, g_glowSize, 1.0f);
    g_pools[i + 1].Add(*g_glowPos, *g_glowDir, 400.0f, g_glowSize, 0.5f);
}
