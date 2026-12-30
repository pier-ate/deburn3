// Harness driver for src/render/skydome.cpp (run with rw.standins.cpp).
// n3x: the real xgraphicsltcg.lib and d3d8ltcg.lib, in this order: d3d8ltcg's globals.obj is then the last CIL module and
// D3D::MakeRequestedSpace keeps stdcall, as in the game (f41d). BuildSkyDome 0x32020 needs the library's inlined Lock.
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "common/pin.h"
#include "render/graphicsmgr.h"

extern D3DVertexBuffer *g_effectVB;     // 0x004A1CF8
extern int g_skyDomeUpperIndexData;             // 0x004A1CFC
extern int g_skyBackdropTex, g_skyCubeTex, g_skyViewTex;
CGraphicsManager g_graphicsManager;
void *volatile g_effectEscape[] = { &g_graphicsManager, &g_skyViewTex, &g_skyCubeTex, &g_effectVB, &g_skyDomeUpperIndexData };
static void (*volatile g_fpDraw)();
static volatile int g_sinkDraw;
extern "C" void LightDraw(int a, int b, int c) { g_sinkDraw = a + b + c; g_fpDraw(); }   // 0x1D7D10 (cdecl)
PIN_FUNC(LightDraw);
void DrawSkyDome(int mode);
// n3x: native code (RenderWare) calls this library function in the game, which keeps it stdcall (config/ltcgfull_native_refs.txt)
void *volatile g_d3dNativeRefs[] = { (void *)&D3DDevice_SetStreamSource };

void BeginEffectPass();
void EndEffectPass();
void PushEffectTarget();
void (*g_drawHook)(int);
struct SDomeVert { float x, y, z; unsigned diffuse; float u, v, u2, v2; };
extern SDomeVert g_domeVerts[33 * 8 - 1];       // q33x: skydome.cpp's
extern int g_skyDomeLowerIndexData;
void BuildSkyDome(int pass);
void *volatile g_domeEscape[] = { g_domeVerts, &g_skyDomeLowerIndexData };

extern "C" __declspec(dllexport) void HarnessEntry(int pass)
{
    // 0x188EB2: Begin, two quad draws, End; 0x18926E: PushEffectTarget.
    PushEffectTarget();
    BeginEffectPass();
    g_drawHook(pass);
    g_drawHook(pass + 1);
    EndEffectPass();
    DrawSkyDome(pass);      // 0x3FD12: mode in EBX
    BuildSkyDome(1);         // 0x1A9FEF: push 1
    BuildSkyDome(pass);      // 0x1A9FF5: push ebx (two sites: one site lets LTCG register the param)
}
