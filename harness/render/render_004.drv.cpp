// Harness driver for src/render/render_004.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// Real d3d8ltcg.lib (SetVertexShaderConstant4 / SetPixelShaderConstant, RULES 17) and xgraphicsltcg.lib.
// HARNESS-LINK: xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "common/pin.h"
#include "render/graphicsmgr.h"

D3DSurface *g_effectTarget, *g_effectSavedTarget, *g_effectSavedDepth;
D3DVertexBuffer *g_effectVB;            // 0x004A1CF8
int g_effectDrawArg;                    // 0x004A1CFC
int g_sunTexA, g_sunTexC, g_sunTexB;
CGraphicsManager g_graphicsManager;
void *volatile g_effectEscape[] = { &g_graphicsManager, &g_sunTexA, &g_sunTexB, &g_sunTexC, &g_effectVB, &g_effectDrawArg };
static void (*volatile g_fpDraw)();
static volatile int g_sinkDraw;
extern "C" void LightDraw(int a, int b, int c) { g_sinkDraw = a + b + c; g_fpDraw(); }   // 0x1D7D10 (cdecl)
PIN_FUNC(LightDraw);
void DrawEffectStrip(int mode);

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
    DrawEffectStrip(pass);      // 0x3FD12: mode in EBX
}
