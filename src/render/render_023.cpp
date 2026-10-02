// render_023 (config/tu_split.csv tu 86, 0x45EE0-0x48090, .CRT$XCU segment 80).
// Full-screen blur passes drawn from the frame-end path (0x1AE68E calls 0x461C0 with the blur
// parameters in EAX, then 0x474D0): four screen-aligned quads sampling the back buffer.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"

// FUNCTION: 0x00045ee0
// States for the blur quads: opaque, no z, no culling, all four stages clamped, pre-transformed
// vertices with four texture coordinate sets.
void SetScreenBlurStates()
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
    RwXbSetRenderState(D3DRS_DITHERENABLE, TRUE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(2, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(2, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS);
}
