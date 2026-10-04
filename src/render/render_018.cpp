// render_018 (config/tu_split.csv tu 79, 0x43020-0x43350, .CRT$XCU segment 73).
// Render-state set-up and restore around the mesh-particle draw (0x17F991 calls Begin, then three
// pool draws through 0x42BC0, then End at 0x17F9BC). render_016/017 hold the draw itself.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <d3dx8math.h>
#include "rw/rwcore.h"

// FUNCTION: 0x00043020  (NONMATCHING: `mov ecx,0x10; lea esi,[m]` scheduled before the four 1.0f stores; p54: with the real d3d8ltcg.lib linked the inlined SetVertexShader flag load is also hoisted above the rep movsd; tried: real lib, noalign, ptr from D3DXMatrixIdentity, ctor-built matrix)
// Everything else matches, including the inlined state-cache sets and the inlined SetTransform
// (via the stand-in in harness/render/d3d.standins.cpp). The game sets up the rep movsd after the
// diagonal stores. Tried: chained/explicit identity, D3DXMatrixIdentity as the argument, a pointer
// local, struct copy vs memcpy and three address forms in the stand-in.
// Additive blending (src alpha, one), no alpha test or z-write, colour = 2 * diffuse * texture,
// alpha = diffuse, identity world transform, FVF xyz|diffuse|tex1, no pixel shader.
void BeginShapeParticles()
{
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    RwXbSetStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    RwXbSetStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);

    __declspec(align(16)) D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DDevice_SetTransform(D3DTS_WORLD, &identity);
    D3DDevice_SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    D3DDevice_SetPixelShader(0);
}

// FUNCTION: 0x00043280
// Unbinds the texture, disables stage 0 and goes back to normal alpha blending.
void EndShapeParticles()
{
    g_rwXbStageTexture[0] = NULL;
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}
