// Harness driver for src/render/render_004.cpp (run with d3d.standins.cpp and rw.standins.cpp).
#include <xtl.h>

D3DSurface *g_effectTarget, *g_effectSavedTarget, *g_effectSavedDepth;

void BeginEffectPass();
void EndEffectPass();
void PushEffectTarget();
void (*g_drawHook)(int);

extern "C" __declspec(dllexport) void HarnessEntry(int pass)
{
    // 0x188EB2: Begin, two quad draws, End; 0x18926E: PushEffectTarget.
    PushEffectTarget();
    BeginEffectPass();
    g_drawHook(pass);
    g_drawHook(pass + 1);
    EndEffectPass();
}
