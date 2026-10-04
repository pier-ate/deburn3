// render_020 (config/tu_split.csv tu 82, 0x44170-0x44BF0, .CRT$XCU segment 76).
// Drawing the spark pools (render/sparkpool.h) as point sprites. The caller at 0x17F83A runs
// 0x44470 (set-up), DrawSparks for each of 4 pools (stride 0xE150), then EndSparks.
// Not yet attempted: 0x44170 (DrawSparkList, 0x2E9 bytes, pool in EBX): writes the points straight
// into the push buffer (D3DDevice_BeginPush 0x351C20, NV2A methods 0x417FC / 0x59001818).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/sparkpool.h"
#include <d3dx8math.h>


// FUNCTION: 0x00044470  (NONMATCHING: `mov ecx,0x10; lea esi,[m]` scheduled before the 1.0f stores; p54: with the real d3d8ltcg.lib the SetVertexShader flag load is also hoisted above the rep movsd; same cause as 0x43020)
// Same identity-world/rep-movsd scheduling difference as BeginShapeParticles (0x43020); the
// state-cache part matches.
// Point sprites on stage 3: texture * diffuse with alpha kill, blending on, z-test LESS without
// writes, point scaling with only the constant term, identity world, FVF xyz|diffuse.
void BeginSparks()
{
    DWORD zero = FtoDW(0.0f);
    DWORD maxSize = FtoDW(64.0f);      // 0x35BF1C is the pooled 64.0f literal
    RwXbSetStageState(3, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    RwXbSetStageState(3, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(3, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    RwXbSetStageState(3, D3DTSS_ALPHAKILL, D3DTALPHAKILL_ENABLE);
    RwXbSetStageState(3, D3DTSS_COLOROP, D3DTOP_MODULATE);
    RwXbSetStageState(3, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    RwXbSetStageState(3, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_POINTSCALEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_POINTSIZE_MIN, zero);
    RwXbSetRenderState(D3DRS_POINTSIZE_MAX, maxSize);
    RwXbSetRenderState(D3DRS_POINTSCALE_A, zero);
    RwXbSetRenderState(D3DRS_POINTSCALE_C, zero);

    __declspec(align(16)) D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DDevice_SetTransform(D3DTS_WORLD, &identity);
    D3DDevice_SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    D3DDevice_SetPixelShader(0);
}

// FUNCTION: 0x00044860
void DrawSparks(CSparkPool *pool)
{
    switch (pool->blendMode) {
    case 0:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case 1:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    }
    DWORD scaleB = FtoDW(0.8f);
    g_rwXbStageTexture[3] = pool->texture;
    RwXbSetRenderState(D3DRS_POINTSIZE, pool->pointSize);
    RwXbSetRenderState(D3DRS_POINTSCALE_B, scaleB);
    RwXbFlushRenderStates();
    DrawSparkList(pool);
}

// FUNCTION: 0x00044a20
// Stage 3 back to disabled/wrapping, normal blending, point sprites off.
void EndSparks()
{
    RwXbSetStageState(3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(3, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(3, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_POINTSCALEENABLE, FALSE);
    g_rwXbStageTexture[3] = NULL;
}
