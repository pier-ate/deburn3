/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbsprite.c: drawing and clearing rasters: the driver's side of
 * RwRasterRender, RwRasterRenderFast, RwRasterRenderScaled, RwRasterClear and RwRasterClearRect. They are only in the driver's table
 * (xbdevice.c): RenderWare's functions that call them are not linked into the game.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include "renderware/xbdriver.h"

// GLOBAL: 0x0036CFF8
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbsprite.c#1 $";

/* what is drawn into: the raster on top of RenderWare's stack of raster contexts */
// GLOBAL: 0x0041ADD4
static RwRaster *rasterContext = NULL;

/* a corner of the rectangle, in the push buffer */
typedef struct SpriteVertex {
    RwReal x, y, z, w;
    RwReal u, v;
} SpriteVertex;

/* 0.5: the texels' centres */
#define TEXELCENTER 0.5f

/* The source as a texture on a rectangle, for a target that D3D draws to. */
/*
 * ONLY-MATCHING form: the factor `unit`, which is 1 and leaves no instruction. Without it the height is added before rect->y in the
 * corners 1 and 2 of both branches. The compiler sorts the terms of a sum itself, and the order depends on how many integer
 * expressions it has met before, also on those that it folds away. What the original had there is not known; about 15,000 spellings
 * without such an expression (order and grouping of the terms, locals, inline functions, a walking pointer, an index variable,
 * other forms of the statements in front) do not give the game's order.
 */
#define CORNERNEAR(origin, position)      (RwReal)((origin) + (position) * unit)
#define CORNERFAR(origin, position, size) (RwReal)(((origin) + (position)) * unit + (size))

// FUNCTION: 0x001E6EB0
static void drawSprite(RwRaster *source, RwRect *rect, RwBool isScaled, RwBool isBlended)
{
    RwRaster *texture = source->parent;
    RwRaster *target = rasterContext->parent;
    const RwInt32 unit = 1;
    DWORD zEnable;
    RwBlendFunction srcBlend;
    RwBlendFunction destBlend;
    RwBool vertexAlpha;
    RwBool fogEnable;
    RwCullMode cullMode;
    RwTextureFilterMode filter;
    RwTextureAddressMode addressU;
    RwTextureAddressMode addressV;
    RwRaster *raster;
    D3DVIEWPORT8 viewport;
    DWORD *push;

    if (target->cType == rwRASTERTYPECAMERATEXTURE) {
        RwXbRasterExt *ext = RWXBRASTEREXT(target);
        D3DSurface *surface;

        if (ext->cube) {
            IDirect3DCubeTexture8_GetCubeMapSurface((D3DCubeTexture *)ext->d3d.texture, (D3DCUBEMAP_FACES)ext->face, 0,
                                                    &surface);
        } else {
            IDirect3DTexture8_GetSurfaceLevel((D3DTexture *)ext->d3d.texture, 0, &surface);
        }
        _rwXbSetRenderTarget(surface, NULL);
        D3DResource_Release((D3DResource *)surface);
    } else {
        _rwXbReleaseRenderTarget();
    }

    viewport.X = rasterContext->nOffsetX;
    viewport.Y = rasterContext->nOffsetY;
    viewport.Width = rasterContext->width;
    viewport.Height = rasterContext->height;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    D3DDevice_SetViewport(&viewport);

    _rwXbIm2DSetVertexShader(FALSE, TRUE);
    RwXbSetPixelShader(0);

    zEnable = g_rwXbRenderState[D3DRS_ZENABLE];
    _rwXbRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    _rwXbRenderStateGet(rwRENDERSTATEDESTBLEND, &destBlend);
    _rwXbRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    _rwXbRenderStateGet(rwRENDERSTATEFOGENABLE, &fogEnable);
    _rwXbRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    _rwXbRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
    _rwXbRenderStateGet(rwRENDERSTATETEXTUREADDRESSU, &addressU);
    _rwXbRenderStateGet(rwRENDERSTATETEXTUREADDRESSV, &addressV);
    _rwXbRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);

    RwXbQueueRenderStateMacro(D3DRS_ZENABLE, D3DZB_FALSE);
    if (isBlended) {
        _rwXbRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        _rwXbRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    } else {
        _rwXbRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
        _rwXbRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDZERO);
    }
    _rwXbRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    _rwXbRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    _rwXbRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    _rwXbRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)(isScaled ? rwFILTERLINEAR : rwFILTERNEAREST));
    _rwXbRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    _rwXbRenderStateSetTextureRaster(texture);

    RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    RwXbSetStageStateMacro(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    RwXbFlushRenderStates();

    push = D3DDevice_BeginPush(3 + 4 * sizeof(SpriteVertex) / sizeof(DWORD) + 2);
    *push++ = D3DPUSH_ENCODE(D3DPUSH_SET_BEGIN_END, 1);
    *push++ = D3DPT_QUADLIST;
    *push++ = D3DPUSH_ENCODE(D3DPUSH_NOINCREMENT_FLAG | D3DPUSH_INLINE_ARRAY, 4 * sizeof(SpriteVertex) / sizeof(DWORD));

#define vertex ((SpriteVertex *)push)
    if (isScaled) {
        vertex[0].x = CORNERNEAR(rasterContext->nOffsetX, rect->x);
        vertex[0].y = CORNERNEAR(rasterContext->nOffsetY, rect->y);
        vertex[0].z = 0.0f;
        vertex[0].w = 1.0f;
        vertex[1].x = CORNERNEAR(rasterContext->nOffsetX, rect->x);
        vertex[1].y = CORNERFAR(rasterContext->nOffsetY, rect->y, rect->h);
        vertex[1].z = 0.0f;
        vertex[1].w = 1.0f;
        vertex[2].x = CORNERFAR(rasterContext->nOffsetX, rect->x, rect->w);
        vertex[2].y = CORNERFAR(rasterContext->nOffsetY, rect->y, rect->h);
        vertex[2].z = 0.0f;
        vertex[2].w = 1.0f;
        vertex[3].x = CORNERFAR(rasterContext->nOffsetX, rect->x, rect->w);
        vertex[3].y = CORNERNEAR(rasterContext->nOffsetY, rect->y);
        vertex[3].z = 0.0f;
        vertex[3].w = 1.0f;
    } else {
        vertex[0].x = CORNERNEAR(rasterContext->nOffsetX, rect->x);
        vertex[0].y = CORNERNEAR(rasterContext->nOffsetY, rect->y);
        vertex[0].z = 0.0f;
        vertex[0].w = 1.0f;
        vertex[1].x = CORNERNEAR(rasterContext->nOffsetX, rect->x);
        vertex[1].y = CORNERFAR(rasterContext->nOffsetY, rect->y, source->height);
        vertex[1].z = 0.0f;
        vertex[1].w = 1.0f;
        vertex[2].x = CORNERFAR(rasterContext->nOffsetX, rect->x, source->width);
        vertex[2].y = CORNERFAR(rasterContext->nOffsetY, rect->y, source->height);
        vertex[2].z = 0.0f;
        vertex[2].w = 1.0f;
        vertex[3].x = CORNERFAR(rasterContext->nOffsetX, rect->x, source->width);
        vertex[3].y = CORNERNEAR(rasterContext->nOffsetY, rect->y);
        vertex[3].z = 0.0f;
        vertex[3].w = 1.0f;
    }
    if (source->cType == rwRASTERTYPENORMAL) {
        /* a texture in rows is addressed by texels */
        vertex[0].u = (RwReal)source->nOffsetX + TEXELCENTER;
        vertex[0].v = (RwReal)source->nOffsetY + TEXELCENTER;
        vertex[1].u = (RwReal)source->nOffsetX + TEXELCENTER;
        vertex[1].v = (RwReal)(source->nOffsetY + source->height);
        vertex[2].u = (RwReal)(source->nOffsetX + source->width);
        vertex[2].v = (RwReal)(source->nOffsetY + source->height);
        vertex[3].u = (RwReal)(source->nOffsetX + source->width);
        vertex[3].v = (RwReal)source->nOffsetY + TEXELCENTER;
    } else {
        vertex[0].u = (RwReal)source->nOffsetX / (RwReal)texture->width;
        vertex[0].v = (RwReal)source->nOffsetY / (RwReal)texture->height;
        vertex[1].u = (RwReal)source->nOffsetX / (RwReal)texture->width;
        vertex[1].v = (RwReal)(source->nOffsetY + source->height) / (RwReal)texture->height;
        vertex[2].u = (RwReal)(source->nOffsetX + source->width) / (RwReal)texture->width;
        vertex[2].v = (RwReal)(source->nOffsetY + source->height) / (RwReal)texture->height;
        vertex[3].u = (RwReal)(source->nOffsetX + source->width) / (RwReal)texture->width;
        vertex[3].v = (RwReal)source->nOffsetY / (RwReal)texture->height;
    }
    push += 4 * sizeof(SpriteVertex) / sizeof(DWORD);
#undef vertex

    *push++ = D3DPUSH_ENCODE(D3DPUSH_SET_BEGIN_END, 1);
    *push++ = 0;
    D3DDevice_EndPush(push);

    RwXbQueueRenderStateMacro(D3DRS_ZENABLE, zEnable);
    _rwXbRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    _rwXbRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)destBlend);
    _rwXbRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlpha);
    _rwXbRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)fogEnable);
    _rwXbRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
    _rwXbRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)filter);
    _rwXbRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, (void *)addressU);
    _rwXbRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, (void *)addressV);
    _rwXbRenderStateSetTextureRaster(raster);
}

/* the D3D surface of a raster that is no part of another one; a camera's raster: what is drawn to */
#define GETSURFACE(surface, raster)                                                                                     \
    do {                                                                                                                \
        RwXbRasterExt *ext = RWXBRASTEREXT(raster);                                                                     \
                                                                                                                        \
        if ((raster)->cType != rwRASTERTYPECAMERA) {                                                                    \
            if (ext->cube) {                                                                                            \
                IDirect3DCubeTexture8_GetCubeMapSurface((D3DCubeTexture *)ext->d3d.texture, (D3DCUBEMAP_FACES)ext->face, \
                                                        0, &(surface));                                                 \
            } else {                                                                                                    \
                IDirect3DTexture8_GetSurfaceLevel((D3DTexture *)ext->d3d.texture, 0, &(surface));                       \
            }                                                                                                           \
        } else {                                                                                                        \
            IDirect3DDevice8_GetRenderTarget(_RwXbDevice.device, &(surface));                                           \
        }                                                                                                               \
    } while (0)

/* The source's pixels as they are, between rasters of the same format. */
// FUNCTION: 0x001E74C0
RwBool _rwXbRasterCopy(RwRaster *source, RwRect *rect)
{
    RwRaster *sourceTop = source;
    RwRaster *destTop;
    D3DSurface *sourceSurface;
    D3DSurface *destSurface;
    HRESULT result;

    while (sourceTop->parent != sourceTop) {
        sourceTop = sourceTop->parent;
    }
    GETSURFACE(sourceSurface, sourceTop);

    destTop = rasterContext;
    while (destTop->parent != destTop) {
        destTop = destTop->parent;
    }
    GETSURFACE(destSurface, destTop);

    if (sourceTop->cFormat != destTop->cFormat) {
        result = E_FAIL;
    } else {
        RECT sourceRect;
        POINT destPoint;

        sourceRect.left = source->nOffsetX;
        sourceRect.top = source->nOffsetY;
        sourceRect.right = source->width + sourceRect.left;
        sourceRect.bottom = source->height + sourceRect.top;
        destPoint.x = rasterContext->nOffsetX + rect->x;
        destPoint.y = rasterContext->nOffsetY + rect->y;
        result = IDirect3DDevice8_CopyRects(_RwXbDevice.device, sourceSurface, &sourceRect, 1, destSurface, &destPoint);
    }

    D3DResource_Release((D3DResource *)destSurface);
    D3DResource_Release((D3DResource *)sourceSurface);
    return SUCCEEDED(result);
}

/* into a camera's raster or texture a rectangle with the source as texture; everything else is copied and cannot be scaled */
// FUNCTION: 0x001E75F0
static RwBool renderRaster(RwRaster *source, RwRect *rect, RwBool isScaled, RwBool isBlended)
{
    switch (rasterContext->cType) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
        switch (source->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERA:
        case rwRASTERTYPECAMERATEXTURE:
            if (!isScaled) {
                return _rwXbRasterCopy(source, rect);
            }
            RWERROR((2, "SRC, DST Raster render combination not supported"));
            return FALSE;
        case rwRASTERTYPEZBUFFER:
            RWERROR((2, "SRC, DST Raster render combination not supported"));
            return FALSE;
        }
        break;
    case rwRASTERTYPECAMERA:
    case rwRASTERTYPECAMERATEXTURE:
        switch (source->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            drawSprite(source, rect, isScaled, isBlended);
            break;
        case rwRASTERTYPECAMERA:
            if (!isScaled) {
                return _rwXbRasterCopy(source, rect);
            }
            RWERROR((2, "SRC, DST Raster render combination not supported"));
            return FALSE;
        case rwRASTERTYPEZBUFFER:
            RWERROR((2, "SRC, DST Raster render combination not supported"));
            return FALSE;
        }
        break;
    default:
        RWERROR((2, "SRC, DST Raster render combination not supported"));
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001E7730
RwBool _rwXbRasterRender(void *pOut, void *pInOut, RwInt32 nIn)
{
    return renderRaster((RwRaster *)pOut, (RwRect *)pInOut, FALSE, TRUE);
}

// FUNCTION: 0x001E7750
RwBool _rwXbRasterRenderFast(void *pOut, void *pInOut, RwInt32 nIn)
{
    return renderRaster((RwRaster *)pOut, (RwRect *)pInOut, FALSE, FALSE);
}

// FUNCTION: 0x001E7770
RwBool _rwXbRasterRenderScaled(void *pOut, void *pInOut, RwInt32 nIn)
{
    return renderRaster((RwRaster *)pOut, (RwRect *)pInOut, TRUE, TRUE);
}

/* D3D clears within the viewport */
#define CLEARVIEWPORT(rect, flags, color)                                       \
    do {                                                                        \
        D3DVIEWPORT8 viewport;                                                  \
                                                                                \
        viewport.X = rasterContext->nOffsetX + (rect)->x;                       \
        viewport.Y = rasterContext->nOffsetY + (rect)->y;                       \
        viewport.Width = (rect)->w;                                             \
        viewport.Height = (rect)->h;                                            \
        viewport.MinZ = 0.0f;                                                   \
        viewport.MaxZ = 1.0f;                                                   \
        D3DDevice_SetViewport(&viewport);                                       \
        D3DDevice_Clear(0, NULL, (flags), (color), 1.0f, 0);                    \
    } while (0)

/* `pixelValue` is a D3DCOLOR for a camera's raster, else in the raster's own format; a z buffer always gets the farthest value */
// FUNCTION: 0x001E7790
RwBool _rwXbRasterClearPixels(RwRect *rect, RwInt32 pixelValue)
{
    RwBool isLockedHere = FALSE;

    switch (rasterContext->cType) {
    case rwRASTERTYPECAMERA:
        CLEARVIEWPORT(rect, D3DCLEAR_TARGET, pixelValue);
        break;

    case rwRASTERTYPEZBUFFER:
        CLEARVIEWPORT(rect, D3DCLEAR_ZBUFFER, 0);
        break;

    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        isLockedHere = FALSE;
        if (rasterContext->parent == rasterContext && rect->x == 0 && rect->y == 0 && rasterContext->width == rect->w &&
            rasterContext->height == rect->h) {
            if (!(rasterContext->privateFlags & rwRASTERPIXELLOCKEDWRITE)) {
                isLockedHere = TRUE;
                RwRasterLock(rasterContext, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
            }
            if (pixelValue == 0) {
                memset(rasterContext->cpPixels, 0, rasterContext->stride * rasterContext->height);
            } else {
                switch (rasterContext->depth) {
                case 4:
                case 8:
                    memset(rasterContext->cpPixels, (RwUInt8)pixelValue, rasterContext->stride * rasterContext->height);
                    break;
                case 16: {
                    RwInt32 x, y;

                    for (y = 0; y < rasterContext->height; y++) {
                        RwUInt16 *pixel = (RwUInt16 *)(rasterContext->cpPixels + rasterContext->stride * y);

                        for (x = 0; x < rasterContext->width; x++) {
                            *pixel++ = (RwUInt16)pixelValue;
                        }
                    }
                    break;
                }
                case 24:
                case 32: {
                    RwInt32 x, y;

                    for (y = 0; y < rasterContext->height; y++) {
                        RwUInt32 *pixel = (RwUInt32 *)(rasterContext->cpPixels + rasterContext->stride * y);

                        for (x = 0; x < rasterContext->width; x++) {
                            *pixel++ = pixelValue;
                        }
                    }
                    break;
                }
                default:
                    RWERROR((E_RW_INVRASTERDEPTH));
                    break;
                }
            }
            if (isLockedHere) {
                RwRasterUnlock(rasterContext);
            }
        } else {
            RWERROR((2, "Only the entire raster can be cleared"));
            return FALSE;
        }
        break;

    default:
        RWERROR((E_RW_INVRASTERFORMAT));
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001E7AB0
RwBool _rwXbRasterClearRect(void *pOut, void *pInOut, RwInt32 nIn)
{
    return _rwXbRasterClearPixels((RwRect *)pInOut, nIn);
}

// FUNCTION: 0x001E7AD0
RwBool _rwXbRasterClear(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRect rect;

    rect.x = 0;
    rect.y = 0;
    rect.w = rasterContext->width;
    rect.h = rasterContext->height;
    return _rwXbRasterClearPixels(&rect, nIn);
}

// FUNCTION: 0x001E7B10
RwBool _rwXbSetRasterContext(void *pOut, void *pInOut, RwInt32 nIn)
{
    rasterContext = (RwRaster *)pInOut;
    return TRUE;
}
