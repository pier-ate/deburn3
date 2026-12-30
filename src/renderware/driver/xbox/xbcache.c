/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbcache.c: D3D's render states and texture stage states behind a cache,
 * and the drawing calls that flush it first.
 *
 * Written from the game's code; no other source of this file is known. The names are descriptive.
 */
#include "renderware/xbdriver.h"

// GLOBAL: 0x0036C390
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbcache.c#1 $";

RwUInt32 g_rwXbStageStateList[D3DTSS_MAX][D3DTSS_MAXSTAGES];
DWORD g_rwXbRenderState[D3DRS_MAX];
DWORD g_rwXbStageState[D3DTSS_MAX][D3DTSS_MAXSTAGES];
RwUInt32 g_rwXbStageStateNumDirty[D3DTSS_MAXSTAGES];
RwBool g_rwXbStageStateDirty[D3DTSS_MAX][D3DTSS_MAXSTAGES];
RwUInt32 g_rwXbRenderStateNumDirty;
D3DBaseTexture *g_rwXbStageTexture[D3DTSS_MAXSTAGES];
RwBool g_rwXbRenderStateDirty[D3DRS_MAX];
RwUInt32 g_rwXbRenderStateList[D3DRS_MAX];

/* the textures D3D has */
// GLOBAL: 0x0041AA34
static D3DBaseTexture *currentTexture[D3DTSS_MAXSTAGES] = {0};

/* a number's bits, as D3D takes them for a render state */
#define RWXBFLOATBITS(value) (*(const RwUInt32 *)&(value))

/* the queued states and the textures, each only if D3D does not have the value yet */
// FUNCTION: 0x001D7040
void RwXbFlushRenderStates(void)
{
    RwUInt32 stage;

    if (g_rwXbRenderStateNumDirty) {
        RwUInt32 i = 0;

        do {
            RwUInt32 state = g_rwXbRenderStateList[i];

            if (g_rwXbRenderState[state] != D3D__RenderState[state]) {
                D3DDevice_SetRenderStateNotInline((D3DRENDERSTATETYPE)state, g_rwXbRenderState[state]);
            }
            g_rwXbRenderStateDirty[state] = FALSE;
            i++;
        } while (i < g_rwXbRenderStateNumDirty);
        g_rwXbRenderStateNumDirty = 0;
    }

    for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++) {
        if (g_rwXbStageStateNumDirty[stage]) {
            RwUInt32 i = 0;

            do {
                RwUInt32 type = g_rwXbStageStateList[i][stage];

                if (g_rwXbStageState[type][stage] != D3D__TextureState[stage][type]) {
                    D3DDevice_SetTextureStageStateNotInline(stage, (D3DTEXTURESTAGESTATETYPE)type, g_rwXbStageState[type][stage]);
                }
                g_rwXbStageStateDirty[type][stage] = FALSE;
                i++;
            } while (i < g_rwXbStageStateNumDirty[stage]);
            g_rwXbStageStateNumDirty[stage] = 0;
        }
    }

    for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++) {
        D3DBaseTexture *texture = g_rwXbStageTexture[stage];

        if (currentTexture[stage] != texture) {
            currentTexture[stage] = texture;
            D3DDevice_SetTexture(stage, texture);
        }
    }
}

/* always to D3D, unlike RwXbSetRenderStateMacro, which leaves a value alone that the cache has already */
// FUNCTION: 0x001D7130
void RwXbSetRenderStateNow(D3DRENDERSTATETYPE state, DWORD value)
{
    g_rwXbRenderState[state] = value;
    D3DDevice_SetRenderStateNotInline(state, value);
}

// FUNCTION: 0x001D7150
void RwXbSetTextureStageStateNow(RwUInt32 stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    g_rwXbStageState[type][stage] = value;
    D3DDevice_SetTextureStageStateNotInline(stage, type, value);
}

/* RenderWare's defaults, into the cache and to D3D */
// FUNCTION: 0x001D7180
void _rwXbCacheOpen(void)
{
    RwReal zero = 0.0f;
    RwReal one = 1.0f;
    RwUInt32 stage;
    RwUInt32 type;

    memset(g_rwXbRenderStateDirty, 0, sizeof(g_rwXbRenderStateDirty));
    memcpy(g_rwXbRenderState, D3D__RenderState, sizeof(g_rwXbRenderState));
    g_rwXbRenderStateNumDirty = 0;

    RwXbSetRenderStateNow(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderStateNow(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    RwXbSetRenderStateNow(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_ALPHAREF, 0);
    RwXbSetRenderStateNow(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderStateNow(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderStateNow(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderStateNow(D3DRS_DITHERENABLE, TRUE);
    RwXbSetRenderStateNow(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    RwXbSetRenderStateNow(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
    RwXbSetRenderStateNow(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
    RwXbSetRenderStateNow(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
    RwXbSetRenderStateNow(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
    RwXbSetRenderStateNow(D3DRS_STENCILREF, 0);
    RwXbSetRenderStateNow(D3DRS_STENCILMASK, 0xFFFFFFFF);
    RwXbSetRenderStateNow(D3DRS_STENCILWRITEMASK, 0xFFFFFFFF);
    RwXbSetRenderStateNow(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderStateNow(D3DRS_BLENDCOLOR, 0);
    RwXbSetRenderStateNow(D3DRS_SWATHWIDTH, D3DSWATH_128);
    RwXbSetRenderStateNow(D3DRS_POLYGONOFFSETZSLOPESCALE, RWXBFLOATBITS(zero));
    RwXbSetRenderStateNow(D3DRS_POLYGONOFFSETZOFFSET, RWXBFLOATBITS(zero));
    RwXbSetRenderStateNow(D3DRS_POINTOFFSETENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_WIREFRAMEOFFSETENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_SOLIDOFFSETENABLE, FALSE);

    RwXbSetRenderStateNow(D3DRS_FOGENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_FOGTABLEMODE, D3DFOG_LINEAR);
    RwXbSetRenderStateNow(D3DRS_FOGSTART, RWXBFLOATBITS(zero));
    RwXbSetRenderStateNow(D3DRS_FOGEND, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_FOGDENSITY, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_RANGEFOGENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_WRAP0, 0);
    RwXbSetRenderStateNow(D3DRS_WRAP1, 0);
    RwXbSetRenderStateNow(D3DRS_WRAP2, 0);
    RwXbSetRenderStateNow(D3DRS_WRAP3, 0);
    RwXbSetRenderStateNow(D3DRS_LIGHTING, FALSE);
    RwXbSetRenderStateNow(D3DRS_SPECULARENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_LOCALVIEWER, FALSE);
    RwXbSetRenderStateNow(D3DRS_COLORVERTEX, TRUE);
    RwXbSetRenderStateNow(D3DRS_BACKSPECULARMATERIALSOURCE, D3DMCS_COLOR2);
    RwXbSetRenderStateNow(D3DRS_BACKDIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    RwXbSetRenderStateNow(D3DRS_BACKAMBIENTMATERIALSOURCE, D3DMCS_COLOR2);
    RwXbSetRenderStateNow(D3DRS_BACKEMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderStateNow(D3DRS_SPECULARMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderStateNow(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderStateNow(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderStateNow(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    RwXbSetRenderStateNow(D3DRS_BACKAMBIENT, 0);
    RwXbSetRenderStateNow(D3DRS_AMBIENT, 0);
    RwXbSetRenderStateNow(D3DRS_POINTSIZE, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_POINTSIZE_MIN, RWXBFLOATBITS(zero));
    RwXbSetRenderStateNow(D3DRS_POINTSPRITEENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_POINTSCALEENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_POINTSCALE_A, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_POINTSCALE_B, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_POINTSCALE_C, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_POINTSIZE_MAX, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_PATCHEDGESTYLE, D3DPATCHEDGE_DISCRETE);
    RwXbSetRenderStateNow(D3DRS_PATCHSEGMENTS, RWXBFLOATBITS(one));

    RwXbSetRenderStateNow(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    RwXbSetRenderStateNow(D3DRS_FOGCOLOR, 0xFFFFFFFF);
    RwXbSetRenderStateNow(D3DRS_FILLMODE, D3DFILL_SOLID);
    RwXbSetRenderStateNow(D3DRS_BACKFILLMODE, D3DFILL_SOLID);
    RwXbSetRenderStateNow(D3DRS_TWOSIDEDLIGHTING, FALSE);
    RwXbSetRenderStateNow(D3DRS_NORMALIZENORMALS, FALSE);
    RwXbSetRenderStateNow(D3DRS_ZENABLE, D3DZB_TRUE);
    RwXbSetRenderStateNow(D3DRS_STENCILENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
    RwXbSetRenderStateNow(D3DRS_FRONTFACE, D3DFRONT_CCW);
    RwXbSetRenderStateNow(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderStateNow(D3DRS_TEXTUREFACTOR, 0);
    RwXbSetRenderStateNow(D3DRS_ZBIAS, 0);
    RwXbSetRenderStateNow(D3DRS_LOGICOP, D3DLOGICOP_NONE);
    RwXbSetRenderStateNow(D3DRS_EDGEANTIALIAS, FALSE);
    RwXbSetRenderStateNow(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
    RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMASK, 0xFFFFFFFF);
    RwXbSetRenderStateNow(D3DRS_SHADOWFUNC, D3DCMP_NEVER);
    RwXbSetRenderStateNow(D3DRS_LINEWIDTH, RWXBFLOATBITS(one));
    RwXbSetRenderStateNow(D3DRS_DXT1NOISEENABLE, TRUE);
    RwXbSetRenderStateNow(D3DRS_YUVENABLE, FALSE);
    RwXbSetRenderStateNow(D3DRS_OCCLUSIONCULLENABLE, TRUE);
    RwXbSetRenderStateNow(D3DRS_STENCILCULLENABLE, TRUE);
    RwXbSetRenderStateNow(D3DRS_ROPZCMPALWAYSREAD, FALSE);
    RwXbSetRenderStateNow(D3DRS_ROPZREAD, FALSE);
    RwXbSetRenderStateNow(D3DRS_DONOTCULLUNCOMPRESSED, FALSE);

    /* how the back buffer's samples become pixels */
    switch (_RwXbDevice.mode.multiSampleType) {
    case D3DMULTISAMPLE_2_SAMPLES_MULTISAMPLE_LINEAR:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_LINEAR);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_2X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_2X);
        break;
    case D3DMULTISAMPLE_2_SAMPLES_MULTISAMPLE_QUINCUNX:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_QUINCUNX);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_2X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_2X);
        break;
    case D3DMULTISAMPLE_4_SAMPLES_MULTISAMPLE_LINEAR:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_LINEAR);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_4X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_4X);
        break;
    case D3DMULTISAMPLE_4_SAMPLES_MULTISAMPLE_GAUSSIAN:
    case D3DMULTISAMPLE_9_SAMPLES_MULTISAMPLE_GAUSSIAN:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_GAUSSIANCUBIC);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_4X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_4X);
        break;
    case D3DMULTISAMPLE_2_SAMPLES_SUPERSAMPLE_HORIZONTAL_LINEAR:
    case D3DMULTISAMPLE_2_SAMPLES_SUPERSAMPLE_VERTICAL_LINEAR:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_LINEAR);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_1X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_1X);
        break;
    case D3DMULTISAMPLE_4_SAMPLES_SUPERSAMPLE_LINEAR:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_LINEAR);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_1X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_1X);
        break;
    case D3DMULTISAMPLE_4_SAMPLES_SUPERSAMPLE_GAUSSIAN:
    case D3DMULTISAMPLE_9_SAMPLES_SUPERSAMPLE_GAUSSIAN:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_GAUSSIANCUBIC);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_1X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_1X);
        break;
    case D3DMULTISAMPLE_NONE:
    default:
        RwXbSetRenderStateNow(D3DRS_SWAPFILTER, D3DTEXF_POINT);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLEMODE, D3DMULTISAMPLEMODE_1X);
        RwXbSetRenderStateNow(D3DRS_MULTISAMPLERENDERTARGETMODE, D3DMULTISAMPLEMODE_1X);
        break;
    }

    for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++) {
        g_rwXbStageStateNumDirty[stage] = 0;
        for (type = 0; type < D3DTSS_MAX; type++) {
            g_rwXbStageState[type][stage] = D3D__TextureState[stage][type];
            g_rwXbStageStateDirty[type][stage] = FALSE;
        }
    }

    RwXbSetTextureStageStateNow(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    RwXbSetTextureStageStateNow(0, D3DTSS_COLORARG0, D3DTA_CURRENT);
    RwXbSetTextureStageStateNow(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    RwXbSetTextureStageStateNow(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    RwXbSetTextureStageStateNow(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    RwXbSetTextureStageStateNow(0, D3DTSS_ALPHAARG0, D3DTA_CURRENT);
    RwXbSetTextureStageStateNow(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetTextureStageStateNow(0, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
    RwXbSetTextureStageStateNow(0, D3DTSS_RESULTARG, D3DTA_CURRENT);
    RwXbSetTextureStageStateNow(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    RwXbSetTextureStageStateNow(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetTextureStageStateNow(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetTextureStageStateNow(0, D3DTSS_ADDRESSW, D3DTADDRESS_WRAP);
    RwXbSetTextureStageStateNow(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    RwXbSetTextureStageStateNow(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    RwXbSetTextureStageStateNow(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
    RwXbSetTextureStageStateNow(0, D3DTSS_MIPMAPLODBIAS, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_MAXMIPLEVEL, 0);
    RwXbSetTextureStageStateNow(0, D3DTSS_MAXANISOTROPY, 1);
    RwXbSetTextureStageStateNow(0, D3DTSS_COLORKEYOP, D3DTCOLORKEYOP_DISABLE);
    RwXbSetTextureStageStateNow(0, D3DTSS_COLORSIGN, 0);
    RwXbSetTextureStageStateNow(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetTextureStageStateNow(0, D3DTSS_BUMPENVMAT00, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_BUMPENVMAT01, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_BUMPENVMAT10, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_BUMPENVMAT11, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_BUMPENVLSCALE, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_BUMPENVLOFFSET, RWXBFLOATBITS(zero));
    RwXbSetTextureStageStateNow(0, D3DTSS_TEXCOORDINDEX, 0);
    RwXbSetTextureStageStateNow(0, D3DTSS_BORDERCOLOR, 0xFF000000);
    RwXbSetTextureStageStateNow(0, D3DTSS_COLORKEYCOLOR, 0);

    for (stage = 1; stage < D3DTSS_MAXSTAGES; stage++) {
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLOROP, D3DTOP_DISABLE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLORARG0, D3DTA_CURRENT);
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLORARG2, D3DTA_CURRENT);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ALPHAARG0, D3DTA_CURRENT);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
        RwXbSetTextureStageStateNow(stage, D3DTSS_RESULTARG, D3DTA_CURRENT);
        RwXbSetTextureStageStateNow(stage, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ADDRESSW, D3DTADDRESS_WRAP);
        RwXbSetTextureStageStateNow(stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        RwXbSetTextureStageStateNow(stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        RwXbSetTextureStageStateNow(stage, D3DTSS_MIPFILTER, D3DTEXF_NONE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_MIPMAPLODBIAS, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_MAXMIPLEVEL, 0);
        RwXbSetTextureStageStateNow(stage, D3DTSS_MAXANISOTROPY, 1);
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLORKEYOP, D3DTCOLORKEYOP_DISABLE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLORSIGN, 0);
        RwXbSetTextureStageStateNow(stage, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
        RwXbSetTextureStageStateNow(stage, D3DTSS_BUMPENVMAT00, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_BUMPENVMAT01, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_BUMPENVMAT10, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_BUMPENVMAT11, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_BUMPENVLSCALE, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_BUMPENVLOFFSET, RWXBFLOATBITS(zero));
        RwXbSetTextureStageStateNow(stage, D3DTSS_TEXCOORDINDEX, stage);
        RwXbSetTextureStageStateNow(stage, D3DTSS_BORDERCOLOR, 0xFF000000);
        RwXbSetTextureStageStateNow(stage, D3DTSS_COLORKEYCOLOR, 0);
    }

    for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++) {
        D3DDevice_SetTexture(stage, NULL);
        g_rwXbStageTexture[stage] = NULL;
        currentTexture[stage] = NULL;
    }
}

// FUNCTION: 0x001D7D10
void RwXbDrawIndexedPrimitive(D3DPRIMITIVETYPE primType, RwUInt32 numIndices, const RwUInt16 *indices)
{
    RwXbFlushRenderStates();
    D3DDevice_DrawIndexedVertices(primType, numIndices, indices);
}

// FUNCTION: 0x001D7D30
void RwXbDrawPrimitive(D3DPRIMITIVETYPE primType, RwUInt32 startVertex, RwUInt32 numVertices)
{
    RwXbFlushRenderStates();
    D3DDevice_DrawVertices(primType, startVertex, numVertices);
}

// FUNCTION: 0x001D7D50
void RwXbDrawPrimitiveUP(D3DPRIMITIVETYPE primType, RwUInt32 numVertices, const void *vertices, RwUInt32 stride)
{
    RwXbFlushRenderStates();
    D3DDevice_DrawVerticesUP(primType, numVertices, vertices, stride);
}

// FUNCTION: 0x001D7D70
void RwXbSetRenderTarget(D3DSurface *renderTarget, D3DSurface *depthStencil)
{
    RwXbFlushRenderStates();
    D3DDevice_SetRenderTarget(renderTarget, depthStencil);
}
