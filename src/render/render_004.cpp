// render_004 (config/tu_split.csv tu 62, 0x32020-0x328B0, .CRT$XCU segment 56).
// Full-screen effect passes drawn with their own render target (0x4A1D04) and quad vertex buffer
// (0x4A1CF8); callers at 0x3FD08.., 0x401C6.. and 0x188EB2...
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers.
// Not yet attempted:
// - 0x32020 (0x3A1 bytes): builds the 33x7 vertex dome for the effect (cos/sin rings into
//   0x4D7060.., then a locked vertex buffer); inlined D3D lock like render_012.
// - 0x32580 (0x284 bytes): draws the effect quad strip (mode in EBX: 1, 4 or 6); needs stand-ins
//   for the D3D shader-constant helpers (0x34F8F0: register in ECX, data in EAX; 0x34E9A0) and
//   RW 0x1CF153 / 0x1D7D10.
#include <xtl.h>
#include "rw/rwcore_min.h"

extern D3DSurface *g_effectTarget;              // 0x004A1D04
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
extern D3DSurface *g_effectSavedDepth;          // 0x004A1D0C

// FUNCTION: 0x000323d0
// No blending, alpha test or z-writes; z-test on; no culling.
void BeginEffectPass()
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
}

// FUNCTION: 0x000324a0
// Default culling back on, stages 0 and 1 disabled, stage 1 wrapping in v, textures unbound.
void EndEffectPass()
{
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
}

// FUNCTION: 0x00032810
// Saves the current render target and depth buffer and renders into the effect target with no
// depth buffer (the same as CGraphicsManager::PushRenderTarget, 0x3C810, on globals).
void PushEffectTarget()
{
    D3DDevice_GetRenderTarget(&g_effectSavedTarget);
    D3DDevice_GetDepthStencilSurface(&g_effectSavedDepth);
    D3DDevice_SetRenderTarget(g_effectTarget, NULL);
}
