// Harness driver for src/render/render_004.cpp (run with rw.standins.cpp).
// n3x: the real xgraphicsltcg.lib and d3d8ltcg.lib, in this order: d3d8ltcg's globals.obj is then the last CIL module and
// D3D::MakeRequestedSpace keeps stdcall, as in the game (f41d). BuildEffectDome 0x32020 needs the library's inlined Lock.
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "common/pin.h"
#include "render/graphicsmgr.h"

D3DSurface *g_effectTarget;  extern D3DSurface *g_effectSavedTarget;  extern D3DSurface *g_effectSavedDepth;
D3DVertexBuffer *g_effectVB;            // 0x004A1CF8
int g_effectDrawArg;                    // 0x004A1CFC
int g_sunTexA, g_sunTexC, g_sunTexB;
CGraphicsManager g_graphicsManager;
void *volatile g_effectEscape[] = { &g_graphicsManager, &g_sunTexB, &g_sunTexC, &g_effectVB, &g_effectDrawArg };
static void (*volatile g_fpDraw)();
static volatile int g_sinkDraw;
extern "C" void LightDraw(int a, int b, int c) { g_sinkDraw = a + b + c; g_fpDraw(); }   // 0x1D7D10 (cdecl)
PIN_FUNC(LightDraw);
void DrawEffectStrip(int mode);
// n3x: native code (RenderWare) calls this library function in the game, which keeps it stdcall (config/ltcgfull_native_refs.txt)
void *volatile g_d3dNativeRefs[] = { (void *)&D3DDevice_SetStreamSource };

void BeginEffectPass();
void EndEffectPass();
void PushEffectTarget();
void (*g_drawHook)(int);
struct SDomeVert { float x, y, z; unsigned diffuse; float u, v, u2, v2; };
SDomeVert g_domeVerts[33 * 8];
extern float g_domeStepT;  extern float g_domeStepA;  extern float g_domeLoB;  extern float g_domeLoA;  extern float g_domeHiB;  extern float g_domeHiA;
int g_effectDrawArg2;
void BuildEffectDome(int pass);
void *volatile g_domeEscape[] = { g_domeVerts,&g_domeLoA, &g_domeLoB, &g_domeHiA, &g_domeHiB, &g_domeStepT, &g_domeStepA, &g_effectDrawArg2 };

extern "C" __declspec(dllexport) void HarnessEntry(int pass)
{
    // 0x188EB2: Begin, two quad draws, End; 0x18926E: PushEffectTarget.
    PushEffectTarget();
    BeginEffectPass();
    g_drawHook(pass);
    g_drawHook(pass + 1);
    EndEffectPass();
    DrawEffectStrip(pass);      // 0x3FD12: mode in EBX
    BuildEffectDome(1);         // 0x1A9FEF: push 1
    BuildEffectDome(pass);      // 0x1A9FF5: push ebx (two sites: one site lets LTCG register the param)
}
