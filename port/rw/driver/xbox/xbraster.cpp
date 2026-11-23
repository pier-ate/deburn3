// PC port: RenderWare driver/xbox/xbraster.c -- the Xbox raster extension: the D3D texture / surface behind each
// RwRaster, its format choice and creation.
#include "xbdriver.h"

#include <port/xbedata.h>
#include <xtl.h>

extern "C" RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                          RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);

static RwFreeList *s_textureHeaders;   // RW 0x0041AAD8: D3DTexture headers (0x14 bytes)
static RwFreeList *s_paletteHeaders;   // RW 0x0041AADC: D3DPalette headers (0x0C bytes)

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

// RW 0x001DC9B0: a D3D texture (and palette) for a normal / texture / camera-texture raster
static RwBool CreateTexture(RwRasterFull *r, RwXboxRasterExt *ext, RwBool linear)
{
    (void)r; (void)ext; (void)linear;
    return _rwPortStdTrap("_rwXbRasterCreateTexture (0x001DC9B0, 0x001DC760)");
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
    ext->alpha = 0xFF;
    ext->cube = 0;
    ext->face = 0;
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
