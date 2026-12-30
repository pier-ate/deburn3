/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbrendst.c: RenderWare's render states in terms of D3D's, the textures'
 * settings and the current shaders.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include "renderware/xbdriver.h"

// GLOBAL: 0x0036C420
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbrendst.c#1 $";

/* D3D's values, by RenderWare's */
// GLOBAL: 0x0036C468
static const DWORD shadeModeConv[] = {0, D3DSHADE_FLAT, D3DSHADE_GOURAUD};
// GLOBAL: 0x0036C474
static const DWORD fogTypeConv[] = {D3DFOG_NONE, D3DFOG_LINEAR, D3DFOG_EXP, D3DFOG_EXP2};
// GLOBAL: 0x0036C484
static const DWORD addressConv[] = {0, D3DTADDRESS_WRAP, D3DTADDRESS_MIRROR, D3DTADDRESS_CLAMP, D3DTADDRESS_BORDER};
// GLOBAL: 0x0036C498
static const DWORD blendConv[] = {
    0,
    D3DBLEND_ZERO,
    D3DBLEND_ONE,
    D3DBLEND_SRCCOLOR,
    D3DBLEND_INVSRCCOLOR,
    D3DBLEND_SRCALPHA,
    D3DBLEND_INVSRCALPHA,
    D3DBLEND_DESTALPHA,
    D3DBLEND_INVDESTALPHA,
    D3DBLEND_DESTCOLOR,
    D3DBLEND_INVDESTCOLOR,
    D3DBLEND_SRCALPHASAT
};
/* by RwTextureFilterMode; from 8 on the same with anisotropic filtering (FILTERANISOTROPICSHIFT) */
// GLOBAL: 0x0036C4C8
static const struct {
    DWORD minMag;
    DWORD mip;
} filterConv[] = {
    {D3DTEXF_NONE, D3DTEXF_NONE},
    {D3DTEXF_POINT, D3DTEXF_NONE},
    {D3DTEXF_LINEAR, D3DTEXF_NONE},
    {D3DTEXF_POINT, D3DTEXF_POINT},
    {D3DTEXF_LINEAR, D3DTEXF_POINT},
    {D3DTEXF_POINT, D3DTEXF_LINEAR},
    {D3DTEXF_LINEAR, D3DTEXF_LINEAR},
    {D3DTEXF_NONE, D3DTEXF_NONE},
    {D3DTEXF_NONE, D3DTEXF_NONE},
    {D3DTEXF_ANISOTROPIC, D3DTEXF_NONE},
    {D3DTEXF_ANISOTROPIC, D3DTEXF_NONE},
    {D3DTEXF_ANISOTROPIC, D3DTEXF_POINT},
    {D3DTEXF_ANISOTROPIC, D3DTEXF_POINT},
    {D3DTEXF_ANISOTROPIC, D3DTEXF_LINEAR},
    {D3DTEXF_ANISOTROPIC, D3DTEXF_LINEAR}
};
#define FILTERANISOTROPICSHIFT 3
// GLOBAL: 0x0036C540
static const DWORD cullModeConv[] = {0, D3DCULL_NONE, D3DCULL_CW, D3DCULL_CCW};
// GLOBAL: 0x0036C550
static const DWORD stencilOperationConv[] = {
    0,
    D3DSTENCILOP_KEEP,
    D3DSTENCILOP_ZERO,
    D3DSTENCILOP_REPLACE,
    D3DSTENCILOP_INCRSAT,
    D3DSTENCILOP_DECRSAT,
    D3DSTENCILOP_INVERT,
    D3DSTENCILOP_INCR,
    D3DSTENCILOP_DECR
};
// GLOBAL: 0x0036C574
static const DWORD compareFunctionConv[] = {
    0,
    D3DCMP_NEVER,
    D3DCMP_LESS,
    D3DCMP_EQUAL,
    D3DCMP_LESSEQUAL,
    D3DCMP_GREATER,
    D3DCMP_NOTEQUAL,
    D3DCMP_GREATEREQUAL,
    D3DCMP_ALWAYS
};

/* the current states in RenderWare's values, as far as D3D's do not say them */
typedef struct RwXbRenderStateCache {
    RwBool    zTestEnable;
    RwBool    zWriteEnable;
    RwStencilOperation stencilFail;
    RwStencilOperation stencilZFail;
    RwStencilOperation stencilPass;             /* +0x10 */
    RwStencilFunction  stencilFunction;
    RwBool    vertexAlpha;                      /* +0x18, the application wants blending */
    RwBool    textureAlpha;                     /* +0x1C, the texture has alpha: blending without being told */
    RwCullMode cullMode;                        /* +0x20 */
    RwFogType fogType;
    RwShadeMode shadeMode;
    RwRaster *textureRaster;                    /* +0x2C */
    RwTextureFilterMode textureFilter;          /* +0x30, bit FILTERANISOTROPICSHIFT: anisotropic */
    RwTextureAddressMode textureAddressU;
    RwTextureAddressMode textureAddressV;
    RwInt32   maxAnisotropy;                    /* +0x3C */
    RwBlendFunction srcBlend;                   /* +0x40 */
    RwBlendFunction destBlend;
} RwXbRenderStateCache;                         /* 0x48 */
/* the only texture stage whose raster, filter and addressing the cache holds; the others are set without a look at what they were */
#define CACHEDSTAGE 0

// GLOBAL: 0x0041AA70
static RwXbRenderStateCache cache = {0};
// GLOBAL: 0x0041AAB8
static DWORD currentVertexShader = 0;
// GLOBAL: 0x0041AABC
static DWORD currentPixelShader = 0;
// GLOBAL: 0x0041AAC0
static RwAlphaTestFunction alphaTestFunction = 0;
/* the alpha test while there is blending: off if all pixels pass */
// GLOBAL: 0x0041AAC4
static RwBool alphaTestEnable = FALSE;
/* where a plugin keeps a texture's anisotropy (a byte); 0: there is no such plugin. The game never sets it. */
// GLOBAL: 0x0041AAC8
RwInt32 _RwXbTextureAnisotropyOffset = 0;

// FUNCTION: 0x001D9640
void _rwXbRenderStateOpen(void)
{
    cache.fogType = rwFOGTYPENAFOGTYPE + 1;
    cache.shadeMode = rwSHADEMODEGOURAUD;
    cache.zTestEnable = TRUE;
    cache.zWriteEnable = TRUE;
    cache.stencilFail = rwSTENCILOPERATIONKEEP;
    cache.stencilZFail = rwSTENCILOPERATIONKEEP;
    cache.stencilPass = rwSTENCILOPERATIONKEEP;
    cache.stencilFunction = rwSTENCILFUNCTIONALWAYS;
    cache.textureRaster = NULL;
    cache.textureFilter = rwFILTERLINEAR;
    cache.maxAnisotropy = 1;
    cache.textureAddressU = rwTEXTUREADDRESSWRAP;
    cache.textureAddressV = rwTEXTUREADDRESSWRAP;
    cache.srcBlend = rwBLENDSRCALPHA;
    cache.destBlend = rwBLENDINVSRCALPHA;
    cache.vertexAlpha = FALSE;
    cache.textureAlpha = FALSE;
    cache.cullMode = rwCULLMODECULLBACK;

    currentVertexShader = 0;
    D3DDevice_SetVertexShader(0);
    currentPixelShader = 0;
    D3DDevice_SetPixelShader(0);

    alphaTestFunction = rwALPHATESTFUNCTIONGREATER;
    alphaTestEnable = TRUE;

    _rwXbCacheOpen();
}

/* FALSE for a state without an answer; the stencil states have one and give FALSE all the same */
// FUNCTION: 0x001D9700
RwBool _rwXbRenderStateGet(RwInt32 state, void *value)
{
    switch (state) {
    case rwRENDERSTATEFOGENABLE:
        *(RwBool *)value = g_rwXbRenderState[D3DRS_FOGENABLE];
        return TRUE;
    case rwRENDERSTATEFOGTYPE:
        *(RwFogType *)value = cache.fogType;
        return TRUE;
    case rwRENDERSTATEFOGCOLOR:
        *(RwUInt32 *)value = g_rwXbRenderState[D3DRS_FOGCOLOR];
        return TRUE;
    case rwRENDERSTATEFOGDENSITY:
        *(DWORD *)value = g_rwXbRenderState[D3DRS_FOGDENSITY];
        return TRUE;
    case rwRENDERSTATETEXTUREADDRESS:
        if (cache.textureAddressU == cache.textureAddressV) {
            *(RwTextureAddressMode *)value = cache.textureAddressU;
            return TRUE;
        }
        return FALSE;
    case rwRENDERSTATETEXTUREADDRESSU:
        *(RwTextureAddressMode *)value = cache.textureAddressU;
        return TRUE;
    case rwRENDERSTATETEXTUREADDRESSV:
        *(RwTextureAddressMode *)value = cache.textureAddressV;
        return TRUE;
    case rwRENDERSTATETEXTUREFILTER:
        *(RwTextureFilterMode *)value = cache.textureFilter;
        return TRUE;
    case rwRENDERSTATETEXTURERASTER:
        *(RwRaster **)value = cache.textureRaster;
        return TRUE;
    case rwRENDERSTATEZWRITEENABLE:
        *(RwBool *)value = cache.zWriteEnable;
        return TRUE;
    case rwRENDERSTATEZTESTENABLE:
        *(RwBool *)value = cache.zTestEnable;
        return TRUE;
    case rwRENDERSTATESRCBLEND:
        *(RwBlendFunction *)value = cache.srcBlend;
        return TRUE;
    case rwRENDERSTATEDESTBLEND:
        *(RwBlendFunction *)value = cache.destBlend;
        return TRUE;
    case rwRENDERSTATESHADEMODE:
        *(RwShadeMode *)value = cache.shadeMode;
        return TRUE;
    case rwRENDERSTATEVERTEXALPHAENABLE:
        *(RwBool *)value = cache.vertexAlpha;
        return TRUE;
    case rwRENDERSTATEBORDERCOLOR:
        *(RwUInt32 *)value = g_rwXbStageState[D3DTSS_BORDERCOLOR][0];
        return TRUE;
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        *(RwBool *)value = TRUE;
        return TRUE;
    case rwRENDERSTATECULLMODE:
        *(RwCullMode *)value = cache.cullMode;
        return TRUE;
    case rwRENDERSTATESTENCILENABLE:
        *(RwBool *)value = g_rwXbRenderState[D3DRS_STENCILENABLE];
        return FALSE;
    case rwRENDERSTATESTENCILFUNCTIONREF:
        *(RwUInt32 *)value = g_rwXbRenderState[D3DRS_STENCILREF];
        return FALSE;
    case rwRENDERSTATESTENCILFUNCTIONMASK:
        *(RwUInt32 *)value = g_rwXbRenderState[D3DRS_STENCILMASK];
        return FALSE;
    case rwRENDERSTATESTENCILFUNCTIONWRITEMASK:
        *(RwUInt32 *)value = g_rwXbRenderState[D3DRS_STENCILWRITEMASK];
        return FALSE;
    case rwRENDERSTATESTENCILFAIL:
        *(RwStencilOperation *)value = cache.stencilFail;
        return FALSE;
    case rwRENDERSTATESTENCILZFAIL:
        *(RwStencilOperation *)value = cache.stencilZFail;
        return FALSE;
    case rwRENDERSTATESTENCILPASS:
        *(RwStencilOperation *)value = cache.stencilPass;
        return FALSE;
    case rwRENDERSTATESTENCILFUNCTION:
        *(RwStencilFunction *)value = cache.stencilFunction;
        return FALSE;
    case rwRENDERSTATEALPHATESTFUNCTION:
        *(RwAlphaTestFunction *)value = alphaTestFunction;
        return TRUE;
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        *(RwUInt32 *)value = g_rwXbRenderState[D3DRS_ALPHAREF];
        return TRUE;
    }
    return FALSE;
}

/* linear fog takes its planes from the current camera, so it can be set only between that camera's begin and end of the update */
// FUNCTION: 0x001D9970
static RwBool setFogType(RwFogType type)
{
    if (type != cache.fogType) {
        RwXbQueueRenderStateMacro(D3DRS_FOGTABLEMODE, fogTypeConv[type]);
        cache.fogType = type;
    }
    if (type == rwFOGTYPELINEAR) {
        RwReal start = _RwXbCurrentCamera->fogPlane;
        RwReal end = _RwXbCurrentCamera->farPlane;

        RwXbQueueRenderStateMacro(D3DRS_FOGSTART, *(DWORD *)&start);
        RwXbQueueRenderStateMacro(D3DRS_FOGEND, *(DWORD *)&end);
    }
    return TRUE;
}

// FUNCTION: 0x001D9A50
static RwBool setTextureAddress(RwTextureAddressMode address, RwUInt32 stage)
{
    RwXbQueueStageStateMacro(stage, D3DTSS_ADDRESSU, addressConv[address]);
    RwXbQueueStageStateMacro(stage, D3DTSS_ADDRESSV, addressConv[address]);
    if (stage == CACHEDSTAGE) {
        cache.textureAddressU = address;
        cache.textureAddressV = address;
    }
    return TRUE;
}

// FUNCTION: 0x001D9AF0
static RwBool setTextureFilter(RwTextureFilterMode filter, RwUInt32 stage)
{
    RwXbQueueStageStateMacro(stage, D3DTSS_MINFILTER, filterConv[filter].minMag);
    RwXbQueueStageStateMacro(stage, D3DTSS_MAGFILTER, filterConv[filter].minMag);
    RwXbQueueStageStateMacro(stage, D3DTSS_MIPFILTER, filterConv[filter].mip);
    if (stage == CACHEDSTAGE) {
        cache.textureFilter = filter;
    }
    return TRUE;
}

/* no more blending for the texture's sake */
#define TEXTUREALPHAOFF()                                           \
    do {                                                            \
        if (cache.textureAlpha) {                                   \
            if (!cache.vertexAlpha) {                               \
                RwXbQueueRenderStateMacro(D3DRS_ALPHABLENDENABLE, FALSE); \
                RwXbQueueRenderStateMacro(D3DRS_ALPHATESTENABLE, FALSE);  \
            }                                                       \
            cache.textureAlpha = FALSE;                             \
        }                                                           \
    } while (0)

/* only for stage 0 does the cache know the raster, and only its alpha switches blending and the alpha test on */
// FUNCTION: 0x001D9BC0
static void setTextureRaster(RwRaster *raster, RwUInt32 stage)
{
    if (stage == CACHEDSTAGE) {
        if (raster != cache.textureRaster) {
            if (raster) {
                RwXbRasterExt *ext = RWXBRASTEREXT(raster);

                g_rwXbStageTexture[0] = ext->d3d.texture;
                if (ext->palette) {
                    D3DDevice_SetPalette(0, ext->palette);
                }
                if (ext->alpha) {
                    if (!cache.textureAlpha) {
                        if (!cache.vertexAlpha) {
                            RwXbQueueRenderStateMacro(D3DRS_ALPHABLENDENABLE, TRUE);
                            RwXbQueueRenderStateMacro(D3DRS_ALPHATESTENABLE, alphaTestEnable);
                        }
                        cache.textureAlpha = TRUE;
                    }
                } else {
                    TEXTUREALPHAOFF();
                }
            } else {
                g_rwXbStageTexture[0] = NULL;
                TEXTUREALPHAOFF();
            }
            cache.textureRaster = raster;
        }
    } else if (raster) {
        RwXbRasterExt *ext = RWXBRASTEREXT(raster);

        g_rwXbStageTexture[stage] = ext->d3d.texture;
        if (ext->palette) {
            D3DDevice_SetPalette(stage, ext->palette);
        }
    } else {
        g_rwXbStageTexture[stage] = NULL;
    }
}

// FUNCTION: 0x001D9D40
void RwXbSetTexture(RwTexture *texture, RwUInt32 stage)
{
    if (texture) {
        RwTextureAddressMode addressU = (RwTextureAddressMode)((texture->filterAddressing >> 8) & 0xF);
        RwTextureAddressMode addressV = (RwTextureAddressMode)((texture->filterAddressing >> 12) & 0xF);
        RwTextureFilterMode filter;
        RwInt32 maxAnisotropy;

        if (_RwXbTextureAnisotropyOffset > 0) {
            maxAnisotropy = *RWPLUGINOFFSET(RwUInt8, texture, _RwXbTextureAnisotropyOffset);
            filter = (RwTextureFilterMode)((texture->filterAddressing & 0xFF) | ((maxAnisotropy > 1) << FILTERANISOTROPICSHIFT));
        } else {
            maxAnisotropy = 1;
            filter = (RwTextureFilterMode)(texture->filterAddressing & 0xFF);
        }

        if (stage == CACHEDSTAGE) {
            if (addressU != cache.textureAddressU) {
                RwXbQueueStageStateMacro(0, D3DTSS_ADDRESSU, addressConv[addressU]);
                cache.textureAddressU = addressU;
            }
            if (addressV != cache.textureAddressV) {
                RwXbQueueStageStateMacro(0, D3DTSS_ADDRESSV, addressConv[addressV]);
                cache.textureAddressV = addressV;
            }
            if (filter != cache.textureFilter) {
                RwXbQueueStageStateMacro(0, D3DTSS_MINFILTER, filterConv[filter].minMag);
                RwXbQueueStageStateMacro(0, D3DTSS_MAGFILTER, filterConv[filter].minMag);
                RwXbQueueStageStateMacro(0, D3DTSS_MIPFILTER, filterConv[filter].mip);
                cache.textureFilter = filter;
            }
            if (maxAnisotropy != cache.maxAnisotropy) {
                RwXbQueueStageStateMacro(0, D3DTSS_MAXANISOTROPY, maxAnisotropy);
                cache.maxAnisotropy = maxAnisotropy;
            }
            setTextureRaster(texture->raster, 0);
        } else {
            RwXbQueueStageStateMacro(stage, D3DTSS_ADDRESSU, addressConv[addressU]);
            RwXbQueueStageStateMacro(stage, D3DTSS_ADDRESSV, addressConv[addressV]);
            RwXbQueueStageStateMacro(stage, D3DTSS_MINFILTER, filterConv[filter].minMag);
            RwXbQueueStageStateMacro(stage, D3DTSS_MAGFILTER, filterConv[filter].minMag);
            RwXbQueueStageStateMacro(stage, D3DTSS_MIPFILTER, filterConv[filter].mip);
            RwXbQueueStageStateMacro(stage, D3DTSS_MAXANISOTROPY, maxAnisotropy);
            setTextureRaster(texture->raster, stage);
        }
    } else if (stage == CACHEDSTAGE) {
        if (cache.textureRaster) {
            g_rwXbStageTexture[0] = NULL;
            TEXTUREALPHAOFF();
            cache.textureRaster = NULL;
        }
    } else {
        g_rwXbStageTexture[stage] = NULL;
    }
}

// FUNCTION: 0x001DA140
RwBool _rwXbRenderStateSetTextureRaster(RwRaster *raster)
{
    setTextureRaster(raster, 0);
    return TRUE;
}

/* the raster's D3D texture is about to go */
// FUNCTION: 0x001DA160
void _rwXbRenderStateRasterDestroyed(const RwRaster *raster)
{
    if (cache.textureRaster == raster && cache.textureRaster) {
        g_rwXbStageTexture[0] = NULL;
        TEXTUREALPHAOFF();
        cache.textureRaster = NULL;
    }
}

/* D3D's depth buffer is needed for the test and for writing: it goes off with the second of the two */
// FUNCTION: 0x001DA200
static RwBool setZTestEnable(RwBool enable)
{
    if (enable) {
        if (!cache.zTestEnable) {
            cache.zTestEnable = TRUE;
            if (!cache.zWriteEnable) {
                RwXbQueueRenderStateMacro(D3DRS_ZENABLE, D3DZB_TRUE);
            }
            RwXbQueueRenderStateMacro(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        }
    } else {
        if (cache.zTestEnable) {
            cache.zTestEnable = FALSE;
            if (!cache.zWriteEnable) {
                RwXbQueueRenderStateMacro(D3DRS_ZENABLE, D3DZB_FALSE);
            }
            RwXbQueueRenderStateMacro(D3DRS_ZFUNC, D3DCMP_ALWAYS);
        }
    }
    return TRUE;
}

// FUNCTION: 0x001DA300
static RwBool setZWriteEnable(RwBool enable)
{
    if (enable) {
        if (!cache.zWriteEnable) {
            cache.zWriteEnable = TRUE;
            if (!cache.zTestEnable) {
                RwXbQueueRenderStateMacro(D3DRS_ZENABLE, D3DZB_TRUE);
            }
            RwXbQueueRenderStateMacro(D3DRS_ZWRITEENABLE, TRUE);
        }
    } else {
        if (cache.zWriteEnable) {
            cache.zWriteEnable = FALSE;
            if (!cache.zTestEnable) {
                RwXbQueueRenderStateMacro(D3DRS_ZENABLE, D3DZB_FALSE);
            }
            RwXbQueueRenderStateMacro(D3DRS_ZWRITEENABLE, FALSE);
        }
    }
    return TRUE;
}

// FUNCTION: 0x001DA3F0
static RwBool setSrcBlend(RwBlendFunction function)
{
    if (function != cache.srcBlend) {
        RwXbQueueRenderStateMacro(D3DRS_SRCBLEND, blendConv[function]);
        cache.srcBlend = function;
    }
    return TRUE;
}

// FUNCTION: 0x001DA440
static RwBool setDestBlend(RwBlendFunction function)
{
    if (function != cache.destBlend) {
        RwXbQueueRenderStateMacro(D3DRS_DESTBLEND, blendConv[function]);
        cache.destBlend = function;
    }
    return TRUE;
}

// FUNCTION: 0x001DA490
static RwBool setShadeMode(RwShadeMode mode)
{
    if (mode != cache.shadeMode) {
        RwXbQueueRenderStateMacro(D3DRS_SHADEMODE, shadeModeConv[mode]);
        cache.shadeMode = mode;
    }
    return TRUE;
}

// FUNCTION: 0x001DA4E0
static RwBool setVertexAlpha(RwBool enable)
{
    if (enable) {
        if (!cache.vertexAlpha) {
            if (!cache.textureAlpha) {
                RwXbQueueRenderStateMacro(D3DRS_ALPHABLENDENABLE, TRUE);
                RwXbQueueRenderStateMacro(D3DRS_ALPHATESTENABLE, alphaTestEnable);
            }
            cache.vertexAlpha = TRUE;
        }
    } else {
        if (cache.vertexAlpha) {
            if (!cache.textureAlpha) {
                RwXbQueueRenderStateMacro(D3DRS_ALPHABLENDENABLE, FALSE);
                RwXbQueueRenderStateMacro(D3DRS_ALPHATESTENABLE, FALSE);
            }
            cache.vertexAlpha = FALSE;
        }
    }
    return TRUE;
}

// FUNCTION: 0x001DA5D0
static RwBool setCullMode(RwCullMode mode)
{
    if (mode != cache.cullMode) {
        RwXbQueueRenderStateMacro(D3DRS_CULLMODE, cullModeConv[mode]);
        cache.cullMode = mode;
    }
    return TRUE;
}

// FUNCTION: 0x001DA620
RwBool _rwXbRenderStateStencilFail(RwStencilOperation operation)
{
    if (operation != cache.stencilFail) {
        RwXbQueueRenderStateMacro(D3DRS_STENCILFAIL, stencilOperationConv[operation]);
        cache.stencilFail = operation;
    }
    return TRUE;
}

// FUNCTION: 0x001DA670
RwBool _rwXbRenderStateStencilZFail(RwStencilOperation operation)
{
    if (operation != cache.stencilZFail) {
        RwXbQueueRenderStateMacro(D3DRS_STENCILZFAIL, stencilOperationConv[operation]);
        cache.stencilZFail = operation;
    }
    return TRUE;
}

// FUNCTION: 0x001DA6C0
RwBool _rwXbRenderStateStencilPass(RwStencilOperation operation)
{
    if (operation != cache.stencilPass) {
        RwXbQueueRenderStateMacro(D3DRS_STENCILPASS, stencilOperationConv[operation]);
        cache.stencilPass = operation;
    }
    return TRUE;
}

// FUNCTION: 0x001DA710
RwBool _rwXbRenderStateStencilFunction(RwStencilFunction function)
{
    if (function != cache.stencilFunction) {
        RwXbQueueRenderStateMacro(D3DRS_STENCILFUNC, compareFunctionConv[function]);
        cache.stencilFunction = function;
    }
    return TRUE;
}

// FUNCTION: 0x001DA760
RwBool _rwXbRenderStateSet(RwInt32 state, void *value)
{
    RwBool result = TRUE;

    switch (state) {
    case rwRENDERSTATEFOGENABLE:
        RwXbQueueRenderStateMacro(D3DRS_FOGENABLE, value);
        return result;
    case rwRENDERSTATEFOGCOLOR:
        RwXbQueueRenderStateMacro(D3DRS_FOGCOLOR, value);
        return result;
    case rwRENDERSTATEFOGTYPE:
        return setFogType((RwFogType)value);
    case rwRENDERSTATEFOGDENSITY:
        RwXbQueueRenderStateMacro(D3DRS_FOGDENSITY, *(DWORD *)value);
        return result;
    case rwRENDERSTATETEXTUREADDRESS:
        return setTextureAddress((RwTextureAddressMode)value, 0);
    case rwRENDERSTATETEXTUREADDRESSU:
        RwXbQueueStageStateMacro(0, D3DTSS_ADDRESSU, addressConv[(RwTextureAddressMode)value]);
        cache.textureAddressU = (RwTextureAddressMode)value;
        return result;
    case rwRENDERSTATETEXTUREADDRESSV:
        RwXbQueueStageStateMacro(0, D3DTSS_ADDRESSV, addressConv[(RwTextureAddressMode)value]);
        cache.textureAddressV = (RwTextureAddressMode)value;
        return result;
    case rwRENDERSTATETEXTUREFILTER:
        return setTextureFilter((RwTextureFilterMode)value, 0);
    case rwRENDERSTATETEXTURERASTER:
        return _rwXbRenderStateSetTextureRaster((RwRaster *)value);
    case rwRENDERSTATEZWRITEENABLE:
        return setZWriteEnable((RwBool)value);
    case rwRENDERSTATEZTESTENABLE:
        return setZTestEnable((RwBool)value);
    case rwRENDERSTATESRCBLEND:
        return setSrcBlend((RwBlendFunction)value);
    case rwRENDERSTATEDESTBLEND:
        return setDestBlend((RwBlendFunction)value);
    case rwRENDERSTATESHADEMODE:
        return setShadeMode((RwShadeMode)value);
    case rwRENDERSTATEVERTEXALPHAENABLE:
        return setVertexAlpha((RwBool)value);
    case rwRENDERSTATEBORDERCOLOR:
        RwXbQueueStageStateMacro(0, D3DTSS_BORDERCOLOR, value);
        return result;
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        if (!value) {
            result = FALSE;         /* the hardware always corrects it */
        }
        return result;
    case rwRENDERSTATECULLMODE:
        return setCullMode((RwCullMode)value);
    case rwRENDERSTATESTENCILENABLE:
        RwXbQueueRenderStateMacro(D3DRS_STENCILENABLE, value);
        return result;
    case rwRENDERSTATESTENCILFAIL:
        return _rwXbRenderStateStencilFail((RwStencilOperation)value);
    case rwRENDERSTATESTENCILZFAIL:
        return _rwXbRenderStateStencilZFail((RwStencilOperation)value);
    case rwRENDERSTATESTENCILPASS:
        return _rwXbRenderStateStencilPass((RwStencilOperation)value);
    case rwRENDERSTATESTENCILFUNCTION:
        return _rwXbRenderStateStencilFunction((RwStencilFunction)value);
    case rwRENDERSTATESTENCILFUNCTIONREF:
        RwXbQueueRenderStateMacro(D3DRS_STENCILREF, value);
        return result;
    case rwRENDERSTATESTENCILFUNCTIONMASK:
        RwXbQueueRenderStateMacro(D3DRS_STENCILMASK, value);
        return result;
    case rwRENDERSTATESTENCILFUNCTIONWRITEMASK:
        RwXbQueueRenderStateMacro(D3DRS_STENCILWRITEMASK, value);
        return result;
    case rwRENDERSTATEALPHATESTFUNCTION:
        if ((RwAlphaTestFunction)value != alphaTestFunction) {
            alphaTestFunction = (RwAlphaTestFunction)value;
            alphaTestEnable = (alphaTestFunction != rwALPHATESTFUNCTIONALWAYS);
            if (g_rwXbRenderState[D3DRS_ALPHABLENDENABLE]) {
                RwXbQueueRenderStateMacro(D3DRS_ALPHATESTENABLE, alphaTestEnable);
            }
            RwXbQueueRenderStateMacro(D3DRS_ALPHAFUNC, compareFunctionConv[alphaTestFunction]);
        }
        return result;
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        RwXbQueueRenderStateMacro(D3DRS_ALPHAREF, value);
        return result;
    }
    return FALSE;
}

// FUNCTION: 0x001DABA0
void RwXbSetVertexShader(DWORD handle)
{
    if (currentVertexShader != handle) {
        currentVertexShader = handle;
        D3DDevice_SetVertexShader(handle);
    }
}

// FUNCTION: 0x001DABC0
DWORD RwXbGetVertexShader(void)
{
    return currentVertexShader;
}

// FUNCTION: 0x001DABD0
void RwXbSetPixelShader(DWORD handle)
{
    if (currentPixelShader != handle) {
        currentPixelShader = handle;
        D3DDevice_SetPixelShader(handle);
        g_rwXbRenderState[D3DRS_PSTEXTUREMODES] = D3D__RenderState[D3DRS_PSTEXTUREMODES];  /* the shader changes it */
    }
}
