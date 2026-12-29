/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbraster.c: rasters: their D3D textures, palettes and surfaces, and
 * locking them.
 *
 * The errors set by number: 0x8000000D the format does not go with the raster's type, 0x8000000E the raster cannot be locked,
 * 0x80000010 it is too small, 0x80000011 it cannot be unlocked, 2 a failure that the message describes.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include "renderware/xbdriver.h"

/* without it the header leaves out the palette's function */
#ifndef _XBOX
#define _XBOX
#endif
#include <xgraphics.h>

// GLOBAL: 0x0036C648
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbraster.c#1 $";

/* the headers of the textures and palettes; their pixels come from _rwXbMemoryAlloc */
// GLOBAL: 0x0041AAD8
static RwFreeList *textureFreeList = NULL;
// GLOBAL: 0x0041AADC
static RwFreeList *paletteFreeList = NULL;

// GLOBAL: 0x00759288
RwInt32 _RwXbRasterExtOffset;

/* a raster format in D3D's terms */
typedef struct RasterFormat {
    RwInt32 d3dFormat;
    RwUInt8 depth;                      /* bits per pixel */
    RwUInt8 alpha;
} RasterFormat;

#define NUMRASTERFORMATS 11             /* rwRASTERFORMATDEFAULT .. rwRASTERFORMAT555, >> 8 */

/* swizzled ones for textures, then those in rows for normal rasters */
// GLOBAL: 0x003C0948
static RasterFormat rasterFormats[2][NUMRASTERFORMATS] = {
    {
        { -1, 0, FALSE },
        { D3DFMT_A1R5G5B5, 16, TRUE },
        { D3DFMT_R5G6B5, 16, FALSE },
        { D3DFMT_A4R4G4B4, 16, TRUE },
        { D3DFMT_L8, 8, FALSE },
        { D3DFMT_A8R8G8B8, 32, TRUE },
        { D3DFMT_X8R8G8B8, 32, FALSE },
        { D3DFMT_LIN_D16, 16, FALSE },
        { D3DFMT_LIN_D24S8, 32, FALSE },
        { D3DFMT_LIN_D24S8, 32, FALSE },
        { D3DFMT_X1R5G5B5, 16, FALSE }
    },
    {
        { -1, 0, FALSE },
        { D3DFMT_LIN_A1R5G5B5, 16, TRUE },
        { D3DFMT_LIN_R5G6B5, 16, FALSE },
        { D3DFMT_LIN_A4R4G4B4, 16, TRUE },
        { D3DFMT_LIN_L8, 8, FALSE },
        { D3DFMT_LIN_A8R8G8B8, 32, TRUE },
        { D3DFMT_LIN_X8R8G8B8, 32, FALSE },
        { D3DFMT_LIN_D16, 16, FALSE },
        { D3DFMT_LIN_D24S8, 32, FALSE },
        { D3DFMT_LIN_D24S8, 32, FALSE },
        { D3DFMT_LIN_X1R5G5B5, 16, FALSE }
    }
};

/* a z buffer's formats */
// GLOBAL: 0x003C09F8
static RwInt32 depthFormats[NUMRASTERFORMATS] = {
    D3DFMT_LIN_D24S8,
    -1,
    -1,
    -1,
    -1,
    -1,
    -1,
    D3DFMT_LIN_D16,
    -1,
    D3DFMT_LIN_D24S8,
    -1
};

#define RASTERFORMAT(raster)      ((raster)->cFormat << 8)
#define RASTERFORMATINDEX(format) (((format) & rwRASTERFORMATPIXELFORMATMASK) >> 8)

#define PALETTEALIGNMENT 0x40           /* as D3D wants them */
#define TEXTUREALIGNMENT 0x80
#define MINRENDERPITCH   64             /* the smallest row the hardware can draw to, in bytes */

#define NOTLOCKED 0xFF                  /* RwXbRasterExt::lockedLevel */

// FUNCTION: 0x001DBCC0
RwBool _rwXbRasterPluginAttach(void)
{
    _RwXbRasterExtOffset = RwRasterRegisterPlugin(sizeof(RwXbRasterExt), 0x40C, NULL, NULL, NULL);
    return _RwXbRasterExtOffset >= 0;
}

// FUNCTION: 0x001DBCF0
RwBool _rwXbRasterOpen(void)
{
    if (!textureFreeList) {
        textureFreeList = RwFreeListCreate(sizeof(D3DTexture), 204, 4, rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE);
    }
    if (!paletteFreeList) {
        paletteFreeList = RwFreeListCreate(sizeof(D3DPalette), 341, 4, rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE);
    }
    return textureFreeList && paletteFreeList;
}

// FUNCTION: 0x001DBD50
void _rwXbRasterClose(void)
{
    if (paletteFreeList) {
        RwFreeListDestroy(paletteFreeList);
        paletteFreeList = NULL;
    }
    if (textureFreeList) {
        RwFreeListDestroy(textureFreeList);
        textureFreeList = NULL;
    }
}

// FUNCTION: 0x001DBD90
static void lockLevel(RwXbRasterExt *ext, RwUInt8 level, RwUInt8 **pixels, RwInt32 *pitch, DWORD flags)
{
    D3DLOCKED_RECT lockedRect;

    if (ext->cube) {
        D3DCubeTexture_LockRect((D3DCubeTexture *)ext->d3d.texture, (D3DCUBEMAP_FACES)ext->face, level, &lockedRect, NULL, flags);
    } else {
        D3DTexture_LockRect((D3DTexture *)ext->d3d.texture, level, &lockedRect, NULL, flags);
    }
    *pixels = (RwUInt8 *)lockedRect.pBits;
    *pitch = lockedRect.Pitch;
}

/* the first pixel of a raster's part of the locked one */
#define PIXELADDRESS(raster, top, pixels, pitch) \
    ((pitch) / (top)->width * (raster)->nOffsetX + (raster)->nOffsetY * (pitch) + (pixels))

/*
 * `nIn`: the level << 8 | rwRASTERLOCK*. D3D keeps textures swizzled, so the application gets a copy in rows, unless it asks for the
 * raw pixels or the texture is compressed. A lock without rwRASTERLOCKREAD leaves the copy unfilled, and unlocking writes all of it back.
 */
// FUNCTION: 0x001DBDE0
RwBool _rwXbRasterLock(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pInOut;
    RwRaster *top = raster->parent;
    RwXbRasterExt *ext = RWXBRASTEREXT(top);
    RwUInt8 level = (RwUInt8)(nIn >> 8);
    DWORD flags = 0;
    RwUInt8 *pixels;
    RwInt32 pitch;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
        if (!(nIn & rwRASTERLOCKWRITE)) {
            flags |= D3DLOCK_READONLY | D3DLOCK_NOOVERWRITE;
        }
        lockLevel(ext, level, &pixels, &pitch, flags);
        ext->lockedPixels = pixels;
        raster->stride = pitch;
        raster->cpPixels = PIXELADDRESS(raster, top, ext->lockedPixels, pitch);
        ext->lockedLevel = level;
        if (nIn & rwRASTERLOCKREAD) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            top->privateFlags |= rwRASTERPIXELLOCKEDREAD;
        }
        if (nIn & rwRASTERLOCKWRITE) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            top->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
        }
        break;

    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE: {
        RwInt32 width;
        RwInt32 height;

        if (!(nIn & rwRASTERLOCKWRITE)) {
            flags |= D3DLOCK_READONLY;
            if ((raster->cType & rwRASTERTYPEMASK) != rwRASTERTYPECAMERATEXTURE) {
                flags |= D3DLOCK_NOOVERWRITE;
            }
        }
        lockLevel(ext, level, &pixels, &pitch, flags);

        width = top->width >> level;
        height = top->height >> level;
        if (width == 0) {
            width = 1;
        }
        if (height == 0) {
            height = 1;
        }

        if (!ext->compressed && !(nIn & rwRASTERLOCKRAW)) {
            ext->unswizzled = (RwUInt8 *)RwMalloc(pitch * height, rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
            if (!ext->unswizzled) {
                return FALSE;
            }
        }

        if (top == raster) {
            raster->originalWidth = raster->width;
            raster->originalHeight = raster->height;
            raster->width = width;
            raster->height = height;
            if (!ext->compressed && !(nIn & rwRASTERLOCKRAW)) {
                raster->cpPixels = ext->unswizzled;
            } else {
                raster->cpPixels = pixels;
            }
        } else {
            if (!ext->compressed && !(nIn & rwRASTERLOCKRAW)) {
                raster->cpPixels = PIXELADDRESS(raster, top, ext->unswizzled, pitch);
            } else {
                RWERROR((0x8000000E));
                return FALSE;
            }
        }
        ext->lockedPixels = pixels;
        raster->stride = pitch;
        ext->lockedLevel = level;

        if (nIn & rwRASTERLOCKREAD) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            top->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            if (!ext->compressed && !(nIn & rwRASTERLOCKRAW)) {
                XGUnswizzleRect(ext->lockedPixels, width, height, NULL, ext->unswizzled, 0, NULL, raster->depth / 8);
            }
        }
        if (nIn & rwRASTERLOCKWRITE) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            top->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
        }
        if (nIn & rwRASTERLOCKRAW) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDRAW;
            top->privateFlags |= rwRASTERPIXELLOCKEDRAW;
        }
        break;
    }

    case rwRASTERTYPEZBUFFER:
    case rwRASTERTYPECAMERA: {
        D3DLOCKED_RECT lockedRect;

        if (ext->d3d.surface == _RwXbDevice.depthStencil || ext->d3d.surface == _RwXbDevice.renderTarget) {
            flags = D3DLOCK_TILED;
        }
        if (nIn & rwRASTERLOCKREAD) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            top->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            if (!(nIn & rwRASTERLOCKWRITE)) {
                flags |= D3DLOCK_READONLY;
            }
        }
        if (nIn & rwRASTERLOCKWRITE) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            top->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
        }
        D3DSurface_LockRect(ext->d3d.surface, &lockedRect, NULL, flags);
        ext->lockedPixels = (RwUInt8 *)lockedRect.pBits;
        raster->cpPixels = PIXELADDRESS(raster, top, (RwUInt8 *)lockedRect.pBits, lockedRect.Pitch);
        raster->stride = lockedRect.Pitch;
        break;
    }

    default:
        RWERROR((0x8000000E));
        return FALSE;
    }

    *(RwUInt8 **)pOut = raster->cpPixels;
    return TRUE;
}

/* a texture's pixels that were written go back into it swizzled; after the first level the others are built if the format asks */
// FUNCTION: 0x001DC150
RwBool _rwXbRasterUnlock(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pInOut;
    RwRaster *top = raster->parent;
    RwXbRasterExt *ext = RWXBRASTEREXT(top);

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
        raster->stride = 0;
        raster->cpPixels = NULL;
        ext->lockedLevel = NOTLOCKED;
        raster->privateFlags &= ~rwRASTERPIXELLOCKED;
        top->privateFlags &= ~rwRASTERPIXELLOCKED;
        break;

    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        if (top == raster) {
            raster->width = raster->originalWidth;
            raster->height = raster->originalHeight;
        }
        if ((raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) && !ext->compressed &&
            !(raster->privateFlags & rwRASTERPIXELLOCKEDRAW)) {
            RwInt32 width = top->width >> ext->lockedLevel;
            RwInt32 height = top->height >> ext->lockedLevel;

            if (width == 0) {
                width = 1;
            }
            if (height == 0) {
                height = 1;
            }
            XGSwizzleRect(ext->unswizzled, 0, NULL, ext->lockedPixels, width, height, NULL, raster->depth / 8);
        }
        if (!ext->compressed && !(raster->privateFlags & rwRASTERPIXELLOCKEDRAW)) {
            RwFree(ext->unswizzled);
            ext->unswizzled = NULL;
        }
        raster->stride = 0;
        raster->cpPixels = NULL;

        if ((raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) && (raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8)) &&
            ext->lockedLevel == 0) {
            /* the new pixels of the first level go into the others */
            ext->lockedLevel = NOTLOCKED;
            raster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            top->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            RwTextureRasterGenerateMipmaps(raster, NULL);
        } else {
            ext->lockedLevel = NOTLOCKED;
            raster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            top->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
        }
        break;

    case rwRASTERTYPEZBUFFER:
    case rwRASTERTYPECAMERA:
        ext->lockedPixels = NULL;
        raster->stride = 0;
        raster->cpPixels = NULL;
        ext->lockedLevel = NOTLOCKED;
        raster->privateFlags &= ~rwRASTERPIXELLOCKED;
        top->privateFlags &= ~rwRASTERPIXELLOCKED;
        break;

    default:
        RWERROR((0x80000011));
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001DC2D0
RwBool _rwXbRasterLockPalette(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pInOut;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE: {
        DWORD flags = 0;

        if (nIn & rwRASTERLOCKREAD) {
            raster->privateFlags |= rwRASTERPALETTELOCKEDREAD;
            flags |= D3DLOCK_READONLY;
        }
        if (nIn & rwRASTERLOCKWRITE) {
            raster->privateFlags |= rwRASTERPALETTELOCKEDWRITE;
            flags &= ~D3DLOCK_READONLY;
        }
        IDirect3DPalette8_Lock(RWXBRASTEREXT(raster)->palette, (D3DCOLOR **)&raster->palette, flags);
        *(RwUInt8 **)pOut = raster->palette;
        return TRUE;
    }
    default:
        RWERROR((0x8000000E));
        return FALSE;
    }
}

// FUNCTION: 0x001DC360
RwBool _rwXbRasterUnlockPalette(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pInOut;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        raster->palette = NULL;
        raster->privateFlags &= ~rwRASTERPALETTELOCKED;
        return TRUE;
    default:
        RWERROR((0x80000011));
        return FALSE;
    }
}

/* The raster's type, format and depth from RwRasterCreate's flags. Without a format a camera's raster and a z buffer get the display's, a
   camera texture one as deep as the display's z buffer, and the others 8888. A camera's raster and a z buffer take no other format: one is
   reported as an error, but the result stays TRUE. */
// FUNCTION: 0x001DC3C0
RwBool _rwXbRasterSetFormat(RwRaster *raster, RwInt32 flags)
{
    RwUInt32 format = flags & rwRASTERFORMATMASK;

    raster->cType = (RwUInt8)(flags & rwRASTERTYPEMASK);
    raster->cFlags = (RwUInt8)(flags & ~rwRASTERTYPEMASK);

    switch (raster->cType) {
    case rwRASTERTYPENORMAL:
        if ((format & rwRASTERFORMATPIXELFORMATMASK) == 0) {
            format |= rwRASTERFORMAT8888;
            raster->depth = 32;
        } else {
            raster->depth = rasterFormats[1][RASTERFORMATINDEX(format)].depth;
        }
        break;

    case rwRASTERTYPETEXTURE:
        if ((format & rwRASTERFORMATPIXELFORMATMASK) == 0) {
            format |= rwRASTERFORMAT8888;
            raster->depth = 32;
        } else if (format & rwRASTERFORMATPAL4) {
            raster->depth = 8;          /* D3D has no smaller indices */
        } else if (format & rwRASTERFORMATPAL8) {
            raster->depth = 8;
        } else {
            raster->depth = rasterFormats[0][RASTERFORMATINDEX(format)].depth;
        }
        break;

    case rwRASTERTYPECAMERATEXTURE:
        /* drawn to together with the display's z buffer, so with as many bits as that */
        if ((format & rwRASTERFORMATPIXELFORMATMASK) == 0) {
            if (_RwXbDevice.zBufferDepth == 16) {
                format |= rwRASTERFORMAT565;
                raster->depth = _RwXbDevice.zBufferDepth;
            } else if (_RwXbDevice.zBufferDepth == 32) {
                format |= rwRASTERFORMAT888;
                raster->depth = _RwXbDevice.zBufferDepth;
            }
        } else {
            raster->depth = _RwXbDevice.zBufferDepth;
        }
        break;

    case rwRASTERTYPECAMERA:
        if ((format & rwRASTERFORMATPIXELFORMATMASK) == 0) {
            raster->depth = _RwXbDevice.depth;
            switch (_RwXbDevice.mode.format) {
            case D3DFMT_A8R8G8B8:
            case D3DFMT_LIN_A8R8G8B8:
                format = rwRASTERFORMAT8888;
                break;
            case D3DFMT_X8R8G8B8:
            case D3DFMT_LIN_X8R8G8B8:
                format = rwRASTERFORMAT888;
                break;
            case D3DFMT_R5G6B5:
            case D3DFMT_LIN_R5G6B5:
                format = rwRASTERFORMAT565;
                break;
            case D3DFMT_X1R5G5B5:
            case D3DFMT_LIN_X1R5G5B5:
                format = rwRASTERFORMAT555;
                break;
            case D3DFMT_A1R5G5B5:
            case D3DFMT_LIN_A1R5G5B5:
                format = rwRASTERFORMAT1555;
                break;
            default:
                RWERROR((0x8000000D));
                break;
            }
        } else {
            RWERROR((0x8000000D));
        }
        break;

    case rwRASTERTYPEZBUFFER:
        if ((format & rwRASTERFORMATPIXELFORMATMASK) == 0) {
            if (_RwXbDevice.zBufferDepth == 16) {
                format = rwRASTERFORMAT16;
                raster->depth = _RwXbDevice.zBufferDepth;
            } else if (_RwXbDevice.zBufferDepth == 32) {
                format = rwRASTERFORMAT32;
                raster->depth = _RwXbDevice.zBufferDepth;
            }
        } else {
            RWERROR((0x8000000D));
        }
        break;

    default:
        RWERROR((0x8000000D));
        return FALSE;
    }

    raster->cFormat = (RwUInt8)(format >> 8);
    return TRUE;
}

/* A texture's header is the driver's own unless D3D made the texture (cube maps); D3D must be through with it. */
// FUNCTION: 0x001DC700
static void releaseTexture(D3DBaseTexture *texture)
{
    if (texture->Common & D3DCOMMON_D3DCREATED) {
        D3DResource_Release((D3DResource *)texture);
    } else {
        if (texture->Common & D3DCOMMON_INTREFCOUNT_MASK) {
            RwUInt32 i;

            for (i = 0; i < D3DTSS_MAXSTAGES; i++) {
                g_rwXbStageTexture[i] = NULL;
                D3DDevice_SetTexture(i, NULL);
            }
        }
        D3DResource_BlockUntilNotBusy((D3DResource *)texture);
        _rwXbMemoryFree((void *)texture->Data);
        RwFreeListFree(textureFreeList, texture);
    }
}

/* a texture's header, and memory for the pixels of all its levels */
// FUNCTION: 0x001DC760
static D3DTexture *createTexture(RwRaster *raster, RwXbRasterExt *ext, D3DFORMAT format)
{
    D3DTexture *texture = (D3DTexture *)RwFreeListAlloc(textureFreeList, rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
    RwUInt32 size;
    void *pixels;

    XGSetTextureHeader(raster->width, raster->height, ext->numLevels, 0, format, 0, texture, 0, 0);

    size = 0;
    if (format != D3DFMT_DXT1 && format != D3DFMT_DXT3 && format != D3DFMT_DXT5) {
        RwUInt32 width = raster->width;
        RwUInt32 height = raster->height;
        RwInt32 pixelSize = raster->depth >> 3;
        RwUInt32 i;

        for (i = 0; i < ext->numLevels; i++) {
            size += pixelSize * height * width;
            width >>= 1;
            if (width == 0) {
                width = 1;
            }
            height >>= 1;
            if (height == 0) {
                height = 1;
            }
        }
    } else {
        /* blocks of 4 x 4 texels, 8 or 16 bytes each */
        RwInt32 blockShift;
        RwUInt32 i;

        if (format == D3DFMT_DXT1) {
            blockShift = 3;
        } else {
            blockShift = 4;
        }
        for (i = 0; i < ext->numLevels; i++) {
            RwUInt32 width;
            RwUInt32 height;

            width = raster->width >> i;
            if (width == 0) {
                width = 1;
            }
            height = raster->height >> i;
            if (height == 0) {
                height = 1;
            }
            width >>= 2;
            if (width == 0) {
                width = 1;
            }
            height >>= 2;
            if (height == 0) {
                height = 1;
            }
            size += (height * width) << blockShift;
        }
    }

    pixels = _rwXbMemoryAlloc((size + 3) & ~3, TEXTUREALIGNMENT);
    texture->Data = (DWORD)pixels;
    if (!pixels) {
        RwFreeListFree(textureFreeList, texture);
        return NULL;
    }
    return texture;
}

// FUNCTION: 0x001DC8B0
static void releasePalette(D3DPalette *palette)
{
    if (palette->Common & D3DCOMMON_D3DCREATED) {
        D3DResource_Release((D3DResource *)palette);
    } else {
        if (palette->Common & D3DCOMMON_INTREFCOUNT_MASK) {
            RwUInt32 i;

            for (i = 0; i < D3DTSS_MAXSTAGES; i++) {
                D3DDevice_SetPalette(i, NULL);
            }
        }
        D3DResource_BlockUntilNotBusy((D3DResource *)palette);
        _rwXbMemoryFree((void *)palette->Data);
        RwFreeListFree(paletteFreeList, palette);
    }
}

/* for a raster that is read from a stream, whose texture can have formats that RenderWare has no number for (the compressed ones) */
// FUNCTION: 0x001DC900
RwBool _rwXbRasterCreateTexture(RwRaster *raster, D3DFORMAT format, RwInt32 numLevels)
{
    RwXbRasterExt *ext = RWXBRASTEREXT(raster);

    if (raster->cFormat & (rwRASTERFORMATMIPMAP >> 8)) {
        ext->numLevels = (RwUInt8)numLevels;
    } else {
        ext->numLevels = 1;
    }
    ext->d3d.texture = (D3DBaseTexture *)createTexture(raster, ext, format);
    return ext->d3d.texture != NULL;
}

// FUNCTION: 0x001DC940
RwBool _rwXbRasterCreateCubeTexture(RwRaster *raster, D3DFORMAT format, RwInt32 numLevels)
{
    RwXbRasterExt *ext = RWXBRASTEREXT(raster);

    if (raster->cFormat & (rwRASTERFORMATMIPMAP >> 8)) {
        ext->numLevels = (RwUInt8)numLevels;
    } else {
        ext->numLevels = 1;
    }
    if (raster->width > raster->height) {
        raster->height = raster->width;
    } else if (raster->width < raster->height) {
        raster->width = raster->height;
    }
    IDirect3DDevice8_CreateCubeTexture(_RwXbDevice.device, raster->width, ext->numLevels, 0, format, 0,
                                       (D3DCubeTexture **)&ext->d3d.texture);
    if (!ext->d3d.texture) {
        return FALSE;
    }
    ext->cube = TRUE;
    ext->face = 0;
    return TRUE;
}

// FUNCTION: 0x001DC9B0
static RwBool createRasterTexture(RwRaster *raster, RwXbRasterExt *ext, RwBool isLinear)
{
    RwUInt32 format = RASTERFORMAT(raster);
    RwInt32 d3dFormat;

    if ((format & rwRASTERFORMATPAL4) || (format & rwRASTERFORMATPAL8)) {
        void *colors;

        ext->palette = (D3DPalette *)RwFreeListAlloc(paletteFreeList, rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
        XGSetPaletteHeader((format & rwRASTERFORMATPAL4) ? D3DPALETTE_32 : D3DPALETTE_256, ext->palette, 0);
        colors = _rwXbMemoryAlloc(((format & rwRASTERFORMATPAL4) ? 32 : 256) * sizeof(D3DCOLOR), PALETTEALIGNMENT);
        ext->palette->Data = (DWORD)colors;
        if (!colors) {
            RwFreeListFree(paletteFreeList, ext->palette);
            ext->palette = NULL;
            RWERROR((2, "Failed to create palette."));
            return FALSE;
        }
        d3dFormat = D3DFMT_P8;
    } else {
        d3dFormat = rasterFormats[isLinear][RASTERFORMATINDEX(format)].d3dFormat;
    }
    ext->alpha = rasterFormats[isLinear][RASTERFORMATINDEX(format)].alpha;

    ext->d3d.texture = (D3DBaseTexture *)createTexture(raster, ext, (D3DFORMAT)d3dFormat);
    if (!ext->d3d.texture) {
        if (d3dFormat == D3DFMT_P8) {
            releasePalette(ext->palette);
        }
        RWERROR((2, "Failed to create surface."));
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001DCB00
static RwBool createDepthSurface(RwRaster *raster, RwXbRasterExt *ext)
{
    IDirect3DDevice8_CreateDepthStencilSurface(_RwXbDevice.device, raster->width, raster->height,
                                               (D3DFORMAT)depthFormats[RASTERFORMATINDEX(RASTERFORMAT(raster))],
                                               D3DMULTISAMPLE_NONE, &ext->d3d.surface);
    if (!ext->d3d.surface) {
        RWERROR((2, "Failed to create depth stencil surface."));
        return FALSE;
    }
    return TRUE;
}

/* `nIn`: RwRasterCreate's flags; the raster has its size. A camera's raster is always the display's back buffer, and a z buffer as large as
   the display is the display's own */
// FUNCTION: 0x001DCB70
RwBool _rwXbRasterCreate(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pInOut;
    RwXbRasterExt *ext = RWXBRASTEREXT(raster);

    raster->stride = 0;
    ext->d3d.texture = NULL;
    ext->palette = NULL;
    ext->lockedLevel = NOTLOCKED;
    ext->compressed = 0;
    ext->alpha = FALSE;
    ext->cube = FALSE;
    ext->face = 0;

    if (nIn & rwRASTERFORMATMIPMAP) {
        RwInt32 widthLevels = _rwXbFindHighestBit(raster->width);
        RwInt32 heightLevels = _rwXbFindHighestBit(raster->height);

        ext->numLevels = (RwUInt8)(widthLevels > heightLevels ? widthLevels + 1 : heightLevels + 1);
    } else {
        ext->numLevels = 1;
    }

    if (!_rwXbRasterSetFormat(raster, nIn)) {
        return FALSE;
    }

    if (raster->width == 0 || raster->height == 0) {
        raster->cFlags = rwRASTERDONTALLOCATE;
        return TRUE;
    }

    switch (raster->cType) {
    case rwRASTERTYPENORMAL:
        if (!(raster->cFlags & rwRASTERDONTALLOCATE)) {
            if (!createRasterTexture(raster, ext, TRUE)) {
                return FALSE;
            }
        }
        break;

    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        if (!(raster->cFlags & rwRASTERDONTALLOCATE)) {
            if (raster->cType == rwRASTERTYPECAMERATEXTURE && (raster->depth >> 3) * raster->width < MINRENDERPITCH) {
                RWERROR((0x80000010));
                RWERROR((2, "The minimun pitch for a camera texture is 64."));
                return FALSE;
            }
            if (!createRasterTexture(raster, ext, FALSE)) {
                return FALSE;
            }
        }
        break;

    case rwRASTERTYPEZBUFFER:
        if (!(raster->cFlags & rwRASTERDONTALLOCATE)) {
            if ((raster->depth >> 3) * raster->width < MINRENDERPITCH) {
                RWERROR((0x80000010));
                RWERROR((2, "The minimun pitch for a ZBuffer is 64."));
                return FALSE;
            }
            if (raster->width == (RwInt32)_RwXbDevice.mode.width && raster->height == (RwInt32)_RwXbDevice.mode.height) {
                ext->d3d.surface = _RwXbDevice.depthStencil;
            } else {
                if (!createDepthSurface(raster, ext)) {
                    return FALSE;
                }
            }
        }
        break;

    case rwRASTERTYPECAMERA:
        raster->cFlags = rwRASTERDONTALLOCATE;
        ext->d3d.surface = _RwXbDevice.renderTarget;
        break;

    default:
        RWERROR((0x8000000D));
        return FALSE;
    }
    return TRUE;
}

/* releases what D3D has of the raster; a sub raster, a camera's raster and one without memory have nothing of their own */
// FUNCTION: 0x001DCDC0
RwBool _rwXbRasterDestroy(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pInOut;
    RwXbRasterExt *ext = RWXBRASTEREXT(raster);
    RwUInt32 format;

    if (raster->parent == raster && !(raster->cFlags & rwRASTERDONTALLOCATE)) {
        switch (raster->cType) {
        case rwRASTERTYPEZBUFFER:
            if (ext->d3d.surface != _RwXbDevice.depthStencil) {
                _rwXbReleaseRenderTarget();
                D3DResource_Release((D3DResource *)ext->d3d.surface);
            }
            ext->d3d.surface = NULL;
            break;

        case rwRASTERTYPECAMERA:
            break;

        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
                _rwXbReleaseRenderTarget();
            }
            _rwXbRenderStateRasterDestroyed(raster);
            format = RASTERFORMAT(raster);
            if ((format & rwRASTERFORMATPAL4) || (format & rwRASTERFORMATPAL8)) {
                releasePalette(ext->palette);
                ext->palette = NULL;
            }
            releaseTexture(ext->d3d.texture);
            ext->d3d.texture = NULL;
            break;

        default:
            RWERROR((0x8000000D));
            return FALSE;
        }
    }
    return TRUE;
}

// FUNCTION: 0x001DCEB0
RwBool _rwXbRasterGetMipLevels(void *pOut, void *pInOut, RwInt32 nIn)
{
    *(RwInt32 *)pOut = RWXBRASTEREXT(pInOut)->numLevels;
    return TRUE;
}

/* the bytes of one level */
// FUNCTION: 0x001DCED0
RwUInt32 _rwXbRasterGetLevelSize(RwRaster *raster, RwUInt8 level)
{
    /* the game loads raster before level, which only this form of reading the two gives */
    const RwInt32 *dimensions = &raster->width;     /* width and height */
    RwUInt32 width = dimensions[0] >> level;
    RwUInt32 height = dimensions[1] >> level;
    RwUInt32 blocks;
    RwUInt8 compressed;

    if (width == 0) {
        width = 1;
    }
    if (height == 0) {
        height = 1;
    }

    compressed = RWXBRASTEREXT(raster)->compressed;
    if (!compressed) {
        return (raster->depth >> 3) * height * width;
    } else {
        RwInt32 blockShift = (compressed == D3DFMT_DXT1) ? 3 : 4;

        width >>= 2;
        blocks = height >> 2;
        if (width == 0) {
            width = 1;
        }
        if (blocks == 0) {
            blocks = 1;
        }
        return (blocks * width) << blockShift;
    }
}

// FUNCTION: 0x001DCF40
RwBool _rwXbTextureSetRaster(void *pOut, void *pInOut, RwInt32 nIn)
{
    ((RwTexture *)pOut)->raster = (RwRaster *)pInOut;
    return TRUE;
}

// FUNCTION: 0x001DCF50
RwBool _rwXbRasterSubRaster(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *subRaster = (RwRaster *)pOut;
    const RwRaster *raster = (const RwRaster *)pInOut;

    subRaster->stride = raster->stride;
    subRaster->depth = raster->depth;
    subRaster->cType = raster->cType;
    subRaster->cFormat = raster->cFormat;
    return TRUE;
}
