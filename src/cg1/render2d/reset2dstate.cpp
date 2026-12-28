// Setting the graphics state for 2D drawing.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"
#include "cg1/spheretree.h"
#include "cg1/twod.h"
#include "rw/rwcore.h"
#include <xtl.h>                        // D3DRS_, D3DTSS_
#include <string.h>

// FUNCTION: 0x001bf760
// Resets the RenderWare Xbox driver to the 2D library's default state: shaders and bound textures
// cleared, the per-stage texture stage states and the global render states queued with their
// defaults (the inlined RwXbSetStageState / RwXbSetRenderState queue pattern), then flushed.
void Reset2DRenderState()
{
    float one = 1.0f;
#define ONE_BITS (*(RwUInt32 *)&one)
    RwXbSetVertexShader(0);
    RwXbSetPixelShader(0);
    RwUInt32 stage = 0;
    memset(g_rwXbStageTexture, 0, sizeof g_rwXbStageTexture);
    do {
        RwXbSetStageState(stage, D3DTSS_COLOROP, D3DTOP_DISABLE);
        RwXbSetStageState(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        RwXbSetStageState(stage, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
        RwXbSetStageState(stage, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
        RwXbSetStageState(stage, D3DTSS_ADDRESSW, D3DTADDRESS_WRAP);
        RwXbSetStageState(stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        RwXbSetStageState(stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        RwXbSetStageState(stage, D3DTSS_MIPFILTER, D3DTEXF_POINT);
        RwXbSetStageState(stage, D3DTSS_MIPMAPLODBIAS, 0);
        RwXbSetStageState(stage, D3DTSS_MAXMIPLEVEL, 0);
        RwXbSetStageState(stage, D3DTSS_COLORKEYOP, 0);
        RwXbSetStageState(stage, D3DTSS_COLORSIGN, 0);
        RwXbSetStageState(stage, D3DTSS_ALPHAKILL, 0);
        RwXbSetStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        RwXbSetStageState(stage, D3DTSS_RESULTARG, D3DTA_CURRENT);
        stage++;
    } while (stage < 4);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_DITHERENABLE, FALSE);
    RwXbSetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    RwXbSetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_SWATHWIDTH, D3DSWATH_128);
    RwXbSetRenderState(D3DRS_POLYGONOFFSETZSLOPESCALE, 0);
    RwXbSetRenderState(D3DRS_POLYGONOFFSETZOFFSET, 0);
    RwXbSetRenderState(D3DRS_POINTOFFSETENABLE, FALSE);
    RwXbSetRenderState(D3DRS_WIREFRAMEOFFSETENABLE, FALSE);
    RwXbSetRenderState(D3DRS_SOLIDOFFSETENABLE, FALSE);
    RwXbSetRenderState(D3DRS_DEPTHCLIPCONTROL, D3DDCC_CULLPRIMITIVE);
    RwXbSetRenderState(D3DRS_STIPPLEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_FOGENABLE, FALSE);
    RwXbSetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_LINEAR);
    RwXbSetRenderState(D3DRS_FOGDENSITY, ONE_BITS);
    RwXbSetRenderState(D3DRS_RANGEFOGENABLE, FALSE);
    RwXbSetRenderState(D3DRS_WRAP0, 0);
    RwXbSetRenderState(D3DRS_WRAP1, 0);
    RwXbSetRenderState(D3DRS_WRAP2, 0);
    RwXbSetRenderState(D3DRS_WRAP3, 0);
    RwXbSetRenderState(D3DRS_LIGHTING, FALSE);
    RwXbSetRenderState(D3DRS_SPECULARENABLE, FALSE);
    RwXbSetRenderState(D3DRS_LOCALVIEWER, TRUE);
    RwXbSetRenderState(D3DRS_COLORVERTEX, TRUE);
    RwXbSetRenderState(D3DRS_BACKSPECULARMATERIALSOURCE, D3DMCS_COLOR2);
    RwXbSetRenderState(D3DRS_BACKDIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    RwXbSetRenderState(D3DRS_BACKAMBIENTMATERIALSOURCE, D3DMCS_COLOR2);
    RwXbSetRenderState(D3DRS_BACKEMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderState(D3DRS_SPECULARMATERIALSOURCE, D3DMCS_COLOR2);
    RwXbSetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    RwXbSetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR2);
    RwXbSetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderState(D3DRS_BACKAMBIENT, 0);
    RwXbSetRenderState(D3DRS_AMBIENT, 0);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    RwXbSetRenderState(D3DRS_FOGCOLOR, 0);
    RwXbSetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    RwXbSetRenderState(D3DRS_BACKFILLMODE, D3DFILL_SOLID);
    RwXbSetRenderState(D3DRS_TWOSIDEDLIGHTING, FALSE);
    RwXbSetRenderState(D3DRS_NORMALIZENORMALS, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderState(D3DRS_STENCILENABLE, FALSE);
    RwXbSetRenderState(D3DRS_FRONTFACE, D3DFRONT_CCW);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderState(D3DRS_ZBIAS, 0);
    RwXbSetRenderState(D3DRS_LOGICOP, D3DLOGICOP_NONE);
    RwXbSetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
    RwXbSetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
    RwXbSetRenderState(D3DRS_MULTISAMPLEMASK, 0xffffffff);
    RwXbSetRenderState(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_1X);
    RwXbSetRenderState(D3DRS_SHADOWFUNC, D3DCMP_NEVER);
    RwXbSetRenderState(D3DRS_LINEWIDTH, ONE_BITS);
    RwXbSetRenderState(D3DRS_DXT1NOISEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_YUVENABLE, FALSE);
    RwXbSetRenderState(D3DRS_OCCLUSIONCULLENABLE, TRUE);
    RwXbSetRenderState(D3DRS_STENCILCULLENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ROPZCMPALWAYSREAD, FALSE);
    RwXbSetRenderState(D3DRS_ROPZREAD, FALSE);
    RwXbSetRenderState(D3DRS_DONOTCULLUNCOMPRESSED, FALSE);
    RwXbFlushRenderStates();
#undef ONE_BITS
}
