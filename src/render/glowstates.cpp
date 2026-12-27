// The render states before and after the glow sprites are drawn (DrawGlowPool in glowsprites.cpp): 0x17F991 calls
// BeginShapeParticles, draws three pools, then calls EndShapeParticles.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <xtl.h>
#include <d3dx8math.h>
#include "rw/rwcore.h"

// FUNCTION: 0x00043020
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
