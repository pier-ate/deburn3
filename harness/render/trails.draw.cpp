// Stand-ins and calls for DrawLightTrails and BeginTrailParticles (from harness/render/lensflare.drv.cpp).
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "render/trails.h"
#include "game/b3game.h"

CGraphicsManager g_graphicsManager;
CB3Game g_game;                         // the game's globals that 0x38200 reads, with their real types
// D3D__DirtyFlags is address-taken in the full program: escaped, or LTCG keeps the inlined
// SetTransform's flags in a register across the rep movsd (as in render/sparkpool's driver).
extern "C" DWORD D3D__DirtyFlags;
void *volatile harness_escape_d3d[] = { (void *)&D3D__DirtyFlags, &g_graphicsManager };
// Address-taken so the real lib keeps its standard (stack) conventions, as in the full program.
extern "C" __declspec(dllexport) void *g_keepD3D[] = { (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShader };

// 0x17F7E0: push trail; call 0x367C0 (ret 4), six times; the driver calls it from two sites so it stays out of line.
void __stdcall DrawLightTrails(CTrailSparkType *trail);
extern "C" __declspec(dllexport) void HarnessEntry3(CTrailSparkType *t)
{
    DrawLightTrails(t);
    DrawLightTrails(t + 1);
}

// 0x17F9C9: view=ECX, crashing pushed (ret 4); its only caller is CoronaFxDraw.
void BeginTrailParticles(int view, bool crashing);
extern "C" __declspec(dllexport) void HarnessEntry4(int view, bool crashing)
{
    BeginTrailParticles(view, crashing);
}
