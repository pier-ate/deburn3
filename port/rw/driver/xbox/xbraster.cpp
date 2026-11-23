// PC port: RenderWare driver/xbox/xbraster.c -- the Xbox raster extension: the D3D texture / surface behind each
// RwRaster, its format choice and creation.
#include "xbdriver.h"

#include <port/xbedata.h>
#include <xtl.h>
#include <xgraphics.h>

extern "C" RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                          RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);

enum { D3DCOMMON_D3DCREATED = 0x01000000 };   // the header was made by D3D (D3DResource_Release frees it)

extern RwFreeList *s_textureHeaders;  // RW 0x0041AAD8: D3DTexture headers (0x14 bytes)
extern RwFreeList *s_paletteHeaders;   // RW 0x0041AADC: D3DPalette headers (0x0C bytes)

// RW 0x001DBCC0 _rwXbRasterPluginAttach: the extension every raster carries
RwBool _rwXbRasterPluginAttach()
{
    g_rasterExtOffset = RwRasterRegisterPlugin(sizeof(RwXboxRasterExt), 0x40C, 0, 0, 0);
    return g_rasterExtOffset >= 0;
}

// RW 0x001DBCF0 _rwXbRasterOpen
RwBool _rwXbRasterOpen()
{
    if (!s_textureHeaders)
        s_textureHeaders = RwFreeListCreate(0x14, 0xCC, 4, 0x40411);
    if (!s_paletteHeaders)
        s_paletteHeaders = RwFreeListCreate(0x0C, 0x155, 4, 0x40411);
    return s_textureHeaders && s_paletteHeaders;
}

// RW 0x001DBD50 _rwXbRasterClose
void _rwXbRasterClose()
{
    if (s_paletteHeaders) {
        RwFreeListDestroy(s_paletteHeaders);
        s_paletteHeaders = 0;
    }
    if (s_textureHeaders) {
        RwFreeListDestroy(s_textureHeaders);
        s_textureHeaders = 0;
    }
}

// The driver's format table (RW 0x003C0948, .data): per raster format (rwRASTERFORMAT* >> 8 & 0xF), swizzled
// (first 11 entries) then linear, the D3D format, its bits per pixel and whether it has alpha.
struct XbFormatEntry { RwInt32 d3dFormat; RwUInt8 depth; RwUInt8 hasAlpha; RwUInt16 pad; };
static const XbFormatEntry &FormatEntry(RwInt32 format, RwBool linear)
{
    const XbFormatEntry *table = (const XbFormatEntry *)PortXbeAddress(0x003C0948);
    return table[(format & 0xF) + (linear ? 11 : 0)];
}
// Depth-buffer D3D formats per raster format (RW 0x003C09F8, .data)
static RwInt32 DepthFormat(RwInt32 format) { return ((const RwInt32 *)PortXbeAddress(0x003C09F8))[format & 0xF]; }

// RW 0x001E4770: floor(log2(n)), -1 for 0
static RwInt32 Log2(RwInt32 n)
{
    RwInt32 r = -1;
    for (; n; n >>= 1)
        r++;
    return r;
}

enum {
    rwRASTERFORMATDEFAULT = 0, rwRASTERFORMAT1555 = 1, rwRASTERFORMAT565 = 2, rwRASTERFORMAT8888 = 5,
    rwRASTERFORMAT888 = 6, rwRASTERFORMAT16 = 7, rwRASTERFORMAT32 = 9, rwRASTERFORMAT555 = 10,
    rwRASTERFORMATPAL8 = 0x20, rwRASTERFORMATPAL4 = 0x40, rwRASTERFORMATMIPMAP = 0x80   // (format >> 8)
};

// RW 0x001DC3C0: split the create flags into type / flags / format and fill in the default format and depth
static RwBool RasterSetFormat(RwRasterFull *r, RwUInt32 flags)
{
    RwUInt8 type = flags & rwRASTERTYPEMASK;
    RwUInt8 format = (RwUInt8)((flags & 0xFF00) >> 8);
    r->cFlags = flags & 0xF8;
    r->cType = type;
    RwInt32 zDepth = _RwXbDevice.zBufferDepth;
    switch (type) {
    case rwRASTERTYPENORMAL:
        if (flags & 0xF00) {
            r->depth = FormatEntry(format, 1).depth;
            r->cFormat = format;
            return 1;
        }
        r->depth = 32;
        r->cFormat = format | rwRASTERFORMAT8888;
        return 1;
    case 1:   // rwRASTERTYPEZBUFFER
        if (flags & 0xF00) {
            RWERROR(0x8000000D);   // E_RW_INVRASTERFORMAT
            break;
        }
        if (zDepth == 16) {
            r->depth = 16;
            r->cFormat = rwRASTERFORMAT16;
            return 1;
        }
        if (zDepth == 32) {
            r->depth = 32;
            r->cFormat = rwRASTERFORMAT32;
            return 1;
        }
        break;
    case 2:   // rwRASTERTYPECAMERA: the display's format
        if (flags & 0xF00) {
            RWERROR(0x8000000D);
            break;
        }
        r->depth = _RwXbDevice.depth;
        switch (_RwXbDevice.mode.format) {
        case D3DFMT_A1R5G5B5: case D3DFMT_LIN_A1R5G5B5: r->cFormat = rwRASTERFORMAT1555; return 1;
        case D3DFMT_X1R5G5B5: case D3DFMT_LIN_X1R5G5B5: r->cFormat = rwRASTERFORMAT555; return 1;
        case D3DFMT_R5G6B5: case D3DFMT_LIN_R5G6B5: r->cFormat = rwRASTERFORMAT565; return 1;
        case D3DFMT_A8R8G8B8: case D3DFMT_LIN_A8R8G8B8: r->cFormat = rwRASTERFORMAT8888; return 1;
        case D3DFMT_X8R8G8B8: case D3DFMT_LIN_X8R8G8B8: r->cFormat = rwRASTERFORMAT888; return 1;
        default: RWERROR(0x8000000D); break;
        }
        break;
    case rwRASTERTYPETEXTURE:
        if (flags & 0xF00) {
            r->depth = (format & (rwRASTERFORMATPAL8 | rwRASTERFORMATPAL4)) ? 8 : FormatEntry(format, 0).depth;
            r->cFormat = format;
            return 1;
        }
        r->depth = 32;
        r->cFormat = format | rwRASTERFORMAT8888;
        return 1;
    case rwRASTERTYPECAMERATEXTURE:
        if (flags & 0xF00) {
            r->depth = zDepth;   // (the Xbox code reads the z-buffer depth here too)
            r->cFormat = format;
            return 1;
        }
        if (zDepth == 16) {
            r->depth = 16;
            r->cFormat = format | rwRASTERFORMAT565;
            return 1;
        }
        if (zDepth == 32) {
            r->depth = 32;
            r->cFormat = format | rwRASTERFORMAT888;
            return 1;
        }
        break;
    default:
        RWERROR(0x8000000D);
        return 0;
    }
    r->cFormat = format;
    return 1;
}

// RW 0x001DCB00: a depth-stencil surface of the raster's size
static RwBool CreateZBuffer(RwRasterFull *r, RwXboxRasterExt *ext)
{
    ext->texture = D3DDevice_CreateSurface2(r->width, r->height, D3DUSAGE_DEPTHSTENCIL,
                                            (D3DFORMAT)DepthFormat(r->cFormat));
    if (!ext->texture) {
        RWERROR(2);   // "Failed to create depth stencil surface."
        return 0;
    }
    return 1;
}

// RW 0x001DC760: a texture header from the header free list, with video memory for every mip level
static D3DTexture *CreateTextureHeader(RwRasterFull *r, RwXboxRasterExt *ext, RwInt32 d3dFormat)
{
    D3DTexture *t = (D3DTexture *)RwFreeListAlloc(s_textureHeaders, rwMEMHINTDUR_EVENT | 0x411);
    XGSetTextureHeader(r->width, r->height, ext->maxLevels, 0, (D3DFORMAT)d3dFormat, 0, t, 0, 0);
    RwUInt32 bytes = 0;
    if (d3dFormat == D3DFMT_DXT1 || d3dFormat == D3DFMT_DXT3 || d3dFormat == D3DFMT_DXT5) {
        RwUInt32 shift = d3dFormat == D3DFMT_DXT1 ? 3 : 4;   // 8 / 16 bytes per 4x4 block
        for (RwUInt32 level = 0; level < ext->maxLevels; level++) {
            RwUInt32 bw = ((RwUInt32)r->width >> level) >> 2, bh = ((RwUInt32)r->height >> level) >> 2;
            bytes += (bw ? bw : 1) * (bh ? bh : 1) << shift;
        }
    } else {
        RwUInt32 w = r->width, h = r->height;
        for (RwUInt32 level = ext->maxLevels; level; level--) {
            bytes += (r->depth >> 3) * h * w;
            w = w >> 1 ? w >> 1 : 1;
            h = h >> 1 ? h >> 1 : 1;
        }
    }
    t->Data = _rwXbVideoMemoryAlloc((bytes + 3) & ~3u, 0x80);
    if (!t->Data) {
        RwFreeListFree(s_textureHeaders, t);
        return 0;
    }
    return t;
}

// RW 0x001DC8B0: release a raster's palette (headers D3D made itself are D3D-released)
static void DestroyPalette(D3DPalette *p)
{
    if (p->Common & D3DCOMMON_D3DCREATED) {
        D3DResource_Release(p);
        return;
    }
    if (p->Common & 0x780000)   // still referenced by the device (D3DCOMMON_INTREFCOUNT)
        for (DWORD stage = 0; stage < 4; stage++)
            D3DDevice_SetPalette(stage, 0);
    p->BlockUntilNotBusy();
    _rwXbVideoMemoryFree(p->Data);
    RwFreeListFree(s_paletteHeaders, p);
}

// RW 0x001DC700: release a raster's texture
static void DestroyTexture(D3DBaseTexture *t)
{
    if (t->Common & D3DCOMMON_D3DCREATED) {
        D3DResource_Release(t);
        return;
    }
    if (t->Common & 0x780000)
        for (DWORD stage = 0; stage < 4; stage++) {
            g_rwXbStageTexture[stage] = 0;
            D3DDevice_SetTexture(stage, 0);
        }
    t->BlockUntilNotBusy();
    _rwXbVideoMemoryFree(t->Data);
    RwFreeListFree(s_textureHeaders, t);
}

// RW 0x001DC9B0: a D3D texture (and palette) for a normal / texture / camera-texture raster
static RwBool CreateTexture(RwRasterFull *r, RwXboxRasterExt *ext, RwBool linear)
{
    RwUInt32 format = r->cFormat;
    RwBool pal4 = (format & rwRASTERFORMATPAL4) != 0;
    RwInt32 d3dFormat;
    if (!pal4 && !(format & rwRASTERFORMATPAL8)) {
        d3dFormat = FormatEntry(format, linear).d3dFormat;
    } else {
        D3DPalette *p = (D3DPalette *)RwFreeListAlloc(s_paletteHeaders, rwMEMHINTDUR_EVENT | 0x411);
        ext->palette = p;
        XGSetPaletteHeader(pal4 ? 3 : 0, p, 0);   // D3DPALETTE_32 / D3DPALETTE_256
        p->Data = _rwXbVideoMemoryAlloc((pal4 ? 32 : 256) * 4, 0x40);
        if (!p->Data) {
            RwFreeListFree(s_paletteHeaders, p);
            ext->palette = 0;
            RWERROR(2);   // "Failed to create palette."
            return 0;
        }
        d3dFormat = D3DFMT_P8;
    }
    ext->alpha = FormatEntry(format, linear).hasAlpha;
    ext->texture = CreateTextureHeader(r, ext, d3dFormat);
    if (!ext->texture) {
        if (d3dFormat == D3DFMT_P8)
            DestroyPalette(ext->palette);
        RWERROR(2);   // "Failed to create surface."
        return 0;
    }
    return 1;
}

// RW 0x001DCDC0 _rwXbRasterDestroy (rwSTANDARDRASTERDESTROY: pInOut = the raster). Sub-rasters own nothing.
RWXB_STD(_rwXbRasterDestroy)
{
    (void)pOut; (void)nIn;
    RwRasterFull *r = (RwRasterFull *)pInOut;
    RwXboxRasterExt *ext = RASTEREXTFROMRASTER(r);
    if (r->parent != r || (r->cFlags & rwRASTERDONTALLOCATE))
        return 1;
    switch (r->cType) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        if (r->cType == rwRASTERTYPECAMERATEXTURE)
            _rwXbRestoreRenderTarget();   // it may be the current render target
        _rwXbRenderStateRasterDestroyed(r);
        if (r->cFormat & (rwRASTERFORMATPAL8 | rwRASTERFORMATPAL4)) {
            DestroyPalette(ext->palette);
            ext->palette = 0;
        }
        DestroyTexture((D3DBaseTexture *)ext->texture);
        ext->texture = 0;
        return 1;
    case 1:   // z buffer: unless it is the device's own
        if (ext->texture != _RwXbDevice.depthStencil) {
            _rwXbRestoreRenderTarget();
            D3DResource_Release((D3DResource *)ext->texture);
        }
        ext->texture = 0;
        return 1;
    case 2:   // camera: the back buffer belongs to the device
        return 1;
    default:
        RWERROR(0x8000000D);
        return 0;
    }
}

// RW 0x001DCF50 _rwXbRasterSubRaster (pOut = the sub-raster, pInOut = its parent)
RWXB_STD(_rwXbRasterSubRaster)
{
    (void)nIn;
    RwRasterFull *sub = (RwRasterFull *)pOut, *r = (RwRasterFull *)pInOut;
    sub->stride = r->stride;
    sub->depth = r->depth;
    sub->cType = r->cType;
    sub->cFormat = r->cFormat;
    return 1;
}

// RW 0x001DCF40 _rwXbTextureSetRaster (pOut = the texture, pInOut = the raster): texture->raster
RWXB_STD(_rwXbTextureSetRaster)
{
    (void)nIn;
    *(void **)pOut = pInOut;
    return 1;
}

// RW 0x001DCEB0 _rwXbRasterGetMipLevels
RWXB_STD(_rwXbRasterGetMipLevels)
{
    (void)nIn;
    *(RwInt32 *)pOut = RASTEREXTFROMRASTER(pInOut)->maxLevels;
    return 1;
}

// RW 0x001DCB70 _rwXbRasterCreate (rwSTANDARDRASTERCREATE: pInOut = the raster, nIn = the create flags)
RWXB_STD(_rwXbRasterCreate)
{
    (void)pOut;
    RwRasterFull *r = (RwRasterFull *)pInOut;
    RwUInt32 flags = (RwUInt32)nIn;
    RwXboxRasterExt *ext = RASTEREXTFROMRASTER(r);
    r->stride = 0;
    ext->texture = 0;
    ext->palette = 0;
    ext->lockedMipLevel = 0xFF;
    ext->cube = 0;
    ext->alpha = 0;
    ext->dxtFormat = 0;
    ext->lockFlags = 0;
    if (flags & 0x8000) {   // rwRASTERFORMATMIPMAP: a full chain
        RwInt32 w = Log2(r->width), h = Log2(r->height);
        ext->maxLevels = (RwUInt8)((w > h ? w : h) + 1);
    } else {
        ext->maxLevels = 1;
    }
    if (!RasterSetFormat(r, flags))
        return 0;
    if (r->width == 0 || r->height == 0) {
        r->cFlags = rwRASTERDONTALLOCATE;
        return 1;
    }
    switch (r->cType) {
    case rwRASTERTYPENORMAL:
        if (r->cFlags & rwRASTERDONTALLOCATE)
            return 1;
        return CreateTexture(r, ext, 1);
    case 1:   // z buffer: the device's own when it has the display's size
        if (r->cFlags & rwRASTERDONTALLOCATE)
            return 1;
        if ((r->depth >> 3) * r->width < 64) {
            RWERROR(0x80000010);
            RWERROR(2);   // "The minimun pitch for a ZBuffer is 64."
            return 0;
        }
        if (r->width == _RwXbDevice.mode.width && r->height == _RwXbDevice.mode.height) {
            ext->texture = _RwXbDevice.depthStencil;
            return 1;
        }
        return CreateZBuffer(r, ext);
    case 2:   // camera: the back buffer
        r->cFlags = rwRASTERDONTALLOCATE;
        ext->texture = _RwXbDevice.renderTarget;
        return 1;
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        if (r->cFlags & rwRASTERDONTALLOCATE)
            return 1;
        if (r->cType == rwRASTERTYPECAMERATEXTURE && (r->depth >> 3) * r->width < 64) {
            RWERROR(0x80000010);
            RWERROR(2);   // "The minimun pitch for a camera texture is 64."
            return 0;
        }
        return CreateTexture(r, ext, 0);
    default:
        RWERROR(0x8000000D);
        return 0;
    }
}
