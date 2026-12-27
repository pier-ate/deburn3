/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbtexdic.c: textures in the form the hardware reads, in streams.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include "renderware/xbdriver.h"
#include "renderware/rwstream.h"

// GLOBAL: 0x0036CF58
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbtexdic.c#1 $";

/* the platform in the stream; the public header calls 5 rwID_XBOX? the name here is a guess */
#define rwID_NATIVEXBOX 5

#define NATIVETEXTUREVERSION       0x36003
#define NATIVETEXTUREOLDESTVERSION 0x34000
/* from here on the size of all levels is in the header instead of one in front of each level */
#define NATIVETEXTUREVERSIONSIZES  0x34001

#define rwRASTERFORMATPALETTE (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)

/* the D3D format of a cube texture for each pixel format, first with alpha (tiled), then without (rows) */
// GLOBAL: 0x0036CFA0
static const RwInt32 cubeTextureFormats[2][11] = {
    {-1, D3DFMT_A1R5G5B5, D3DFMT_R5G6B5, D3DFMT_A4R4G4B4, D3DFMT_L8, D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, -1, -1, -1, D3DFMT_X1R5G5B5},
    {-1, D3DFMT_LIN_A1R5G5B5, D3DFMT_LIN_R5G6B5, D3DFMT_LIN_A4R4G4B4, D3DFMT_LIN_L8, D3DFMT_LIN_A8R8G8B8, D3DFMT_LIN_X8R8G8B8,
     -1, -1, -1, D3DFMT_LIN_X1R5G5B5},
};

/* ---- the stream's structures -------------------------------------------------------------------------------------- */

typedef struct NativeTextureHeader {
    RwInt32  platform;                  /* +0x00 */
    RwInt32  filterAddressing;          /* +0x04, filter, then 4 bits each for the addressing of u and v */
    RwChar   name[32];                  /* +0x08 */
    RwChar   mask[32];                  /* +0x28 */
} NativeTextureHeader;                  /* 0x48 */

typedef struct NativeRasterHeader {
    RwInt32  format;                    /* +0x00, rwRASTERFORMAT* */
    RwUInt16 alpha;                     /* +0x04 */
    RwUInt16 cube;                      /* +0x06 */
    RwUInt16 width;                     /* +0x08 */
    RwUInt16 height;                    /* +0x0A */
    RwUInt8  depth;                     /* +0x0C */
    RwUInt8  numLevels;                 /* +0x0D */
    RwUInt8  type;                      /* +0x0E */
    RwUInt8  compressed;                /* +0x0F, 0 or a D3DFMT_DXT* */
    RwUInt32 size;                      /* +0x10, of all levels and faces, a multiple of 4 */
} NativeRasterHeader;                   /* 0x14 */

/* the same before NATIVETEXTUREVERSIONSIZES */
typedef struct NativeRasterHeaderOld {
    RwInt32  format;                    /* +0x00 */
    RwUInt16 alpha;                     /* +0x04 */
    RwUInt16 unused;                    /* +0x06 */
    RwUInt16 width;                     /* +0x08 */
    RwUInt16 height;                    /* +0x0A */
    RwUInt8  depth;                     /* +0x0C */
    RwUInt8  numLevels;                 /* +0x0D */
    RwUInt8  type;                      /* +0x0E */
    RwUInt8  compressed;                /* +0x0F */
} NativeRasterHeaderOld;                /* 0x10 */

/* the bytes of the texture pInOut in a stream, chunk header included */
// FUNCTION: 0x001E6710
RwBool _rwXbNativeTextureGetSize(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwUInt32       *size = (RwUInt32 *)pOut;
    RwRaster       *raster = ((const RwTexture *)pInOut)->raster;
    RwXbRasterExt  *ext;
    RwUInt32        header, pixels;
    RwInt32         format, level;

    if (raster == NULL) {
        *size = 12 + sizeof(NativeTextureHeader);
        return TRUE;
    }

    format = raster->cFormat << 8;
    header = 12 + sizeof(NativeTextureHeader) + sizeof(NativeRasterHeader);
    if (format & rwRASTERFORMATPAL4) {
        header += 32 * sizeof(D3DCOLOR);
    } else if (format & rwRASTERFORMATPAL8) {
        header += 256 * sizeof(D3DCOLOR);
    }

    ext = RWXBRASTEREXT(raster);
    pixels = 0;
    level = RwRasterGetNumLevels(raster);
    while (level) {
        level--;
        pixels += _rwXbRasterGetLevelSize(raster, (RwUInt8)level);
    }
    if (ext->cube) {
        pixels *= 6;
    }
    *size = ((pixels + 3) & ~3) + header;
    return TRUE;
}

/* the texture pInOut into the stream pOut */
// FUNCTION: 0x001E67B0
// NONMATCHING: one instruction: the game has `sub ebx, 12` where bytesLeft gets its first value, we have `add ebx, -12`. Tried: the
// subtraction in one or two statements, in the call's argument, with 12 from a variable, signed and unsigned (about 800 forms).
RwBool _rwXbNativeTextureWrite(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwStream      *stream = (RwStream *)pOut;
    RwTexture     *texture = (RwTexture *)pInOut;
    RwRaster      *raster;
    RwXbRasterExt *ext;
    RwUInt32       written;                 /* at first the size of the whole chunk */
    RwUInt32       bytesLeft, size;
    RwInt32        level;
    NativeTextureHeader textureHeader;
    NativeRasterHeader  rasterHeader;

    _rwXbNativeTextureGetSize(&written, texture, 0);
    bytesLeft = written;
    bytesLeft -= 12;
    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, bytesLeft, NATIVETEXTUREVERSION, 0xFFFF) == NULL) {
        return FALSE;
    }

    textureHeader.platform = rwID_NATIVEXBOX;
    textureHeader.filterAddressing = (texture->filterAddressing & 0xFF) |
                                     ((((texture->filterAddressing >> 12) & 0xF) << 4 | ((texture->filterAddressing >> 8) & 0xF)) << 8);
    memcpy(textureHeader.name, texture->name, sizeof(textureHeader.name));
    memcpy(textureHeader.mask, texture->mask, sizeof(textureHeader.mask));
    if (RwStreamWrite(stream, &textureHeader, sizeof(textureHeader)) == NULL) {
        return FALSE;
    }
    bytesLeft -= sizeof(textureHeader);

    raster = texture->raster;
    ext = RWXBRASTEREXT(raster);
    rasterHeader.width = (RwUInt16)raster->width;
    rasterHeader.height = (RwUInt16)raster->height;
    rasterHeader.format = raster->cFormat << 8;
    rasterHeader.depth = (RwUInt8)raster->depth;
    rasterHeader.numLevels = (RwUInt8)RwRasterGetNumLevels(raster);
    rasterHeader.type = raster->cType;
    rasterHeader.compressed = ext->compressed;
    rasterHeader.alpha = ext->alpha;
    rasterHeader.cube = ext->cube;
    size = 0;
    for (level = 0; level < rasterHeader.numLevels; level++) {
        size += _rwXbRasterGetLevelSize(raster, (RwUInt8)level);
    }
    if (ext->cube) {
        size *= 6;
    }
    rasterHeader.size = (size + 3) & ~3;
    if (RwStreamWrite(stream, &rasterHeader, sizeof(rasterHeader)) == NULL) {
        return FALSE;
    }
    bytesLeft -= sizeof(rasterHeader);

    if (rasterHeader.format & rwRASTERFORMATPAL4) {
        const void *palette = RwRasterLockPalette(raster, rwRASTERLOCKREAD);

        if (RwStreamWrite(stream, palette, 32 * sizeof(D3DCOLOR)) == NULL) {
            return FALSE;
        }
        RwRasterUnlockPalette(raster);
        bytesLeft -= 32 * sizeof(D3DCOLOR);
    } else if (rasterHeader.format & rwRASTERFORMATPAL8) {
        const void *palette = RwRasterLockPalette(raster, rwRASTERLOCKREAD);

        if (RwStreamWrite(stream, palette, 256 * sizeof(D3DCOLOR)) == NULL) {
            return FALSE;
        }
        RwRasterUnlockPalette(raster);
        bytesLeft -= 256 * sizeof(D3DCOLOR);
    }

    written = 0;
    ext->face = 0;
    do {
        for (level = 0; level < rasterHeader.numLevels; level++) {
            RwUInt32    levelSize = _rwXbRasterGetLevelSize(raster, (RwUInt8)level);
            const void *pixels = RwRasterLock(raster, (RwUInt8)level, rwRASTERLOCKREAD | rwRASTERLOCKRAW);

            if (RwStreamWrite(stream, pixels, levelSize) == NULL) {
                return FALSE;
            }
            RwRasterUnlock(raster);
            bytesLeft -= levelSize;
            written += levelSize;
        }
        ext->face++;
    } while (ext->cube && ext->face < 6);
    ext->face = 0;

    if (written < rasterHeader.size) {
        level = 0;
        RwStreamWrite(stream, &level, rasterHeader.size - written);
    }
    return TRUE;
}

/* a texture from the stream pOut, into the pointer at pInOut; nIn is the length of the chunk around it */
// FUNCTION: 0x001E6A60
RwBool _rwXbNativeTextureRead(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwStream      *stream = (RwStream *)pOut;
    RwTexture     *texture;
    RwRaster      *raster;
    RwXbRasterExt *ext;
    RwUInt32       length, version;
    RwInt32        level;
    NativeTextureHeader textureHeader;
    NativeRasterHeader  rasterHeader;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return FALSE;
    }
    if (version < NATIVETEXTUREOLDESTVERSION || version > NATIVETEXTUREVERSION) {
        return FALSE;
    }
    if (RwStreamRead(stream, &textureHeader, sizeof(textureHeader)) != sizeof(textureHeader)) {
        return FALSE;
    }
    if (textureHeader.platform != rwID_NATIVEXBOX) {
        return FALSE;
    }

    if (version < NATIVETEXTUREVERSIONSIZES) {
        NativeRasterHeaderOld old;

        if (RwStreamRead(stream, &old, sizeof(old)) != sizeof(old)) {
            return FALSE;
        }
        rasterHeader.format = old.format;
        rasterHeader.alpha = old.alpha;
        rasterHeader.cube = 0;
        rasterHeader.width = old.width;
        rasterHeader.height = old.height;
        rasterHeader.depth = old.depth;
        rasterHeader.numLevels = old.numLevels;
        rasterHeader.type = old.type;
        rasterHeader.compressed = old.compressed;
        rasterHeader.size = 0;
    } else {
        if (RwStreamRead(stream, &rasterHeader, sizeof(rasterHeader)) != sizeof(rasterHeader)) {
            return FALSE;
        }
    }

    if (rasterHeader.cube) {
        raster = RwRasterCreate(rasterHeader.width, rasterHeader.height, rasterHeader.depth,
                                rasterHeader.type | rwRASTERDONTALLOCATE | rasterHeader.format);
        if (raster == NULL) {
            return FALSE;
        }
        if (rasterHeader.compressed) {
            if (!_rwXbRasterCreateCubeTexture(raster, (D3DFORMAT)rasterHeader.compressed, rasterHeader.numLevels)) {
                RwRasterDestroy(raster);
                return FALSE;
            }
        } else {
            RwInt32 format;

            if (rasterHeader.format & rwRASTERFORMATPALETTE) {
                format = D3DFMT_P8;
            } else {
                format = cubeTextureFormats[rasterHeader.type == 0][(rasterHeader.format >> 8) & 0xF];
            }
            if (!_rwXbRasterCreateCubeTexture(raster, (D3DFORMAT)format, rasterHeader.numLevels)) {
                RwRasterDestroy(raster);
                return FALSE;
            }
        }
        raster->cFlags &= ~rwRASTERDONTALLOCATE;
    } else if (rasterHeader.compressed) {
        raster = RwRasterCreate(rasterHeader.width, rasterHeader.height, rasterHeader.depth,
                                rasterHeader.type | rwRASTERDONTALLOCATE | rasterHeader.format);
        if (raster == NULL) {
            return FALSE;
        }
        if (!_rwXbRasterCreateTexture(raster, (D3DFORMAT)rasterHeader.compressed, rasterHeader.numLevels)) {
            RwRasterDestroy(raster);
            return FALSE;
        }
        raster->cFlags &= ~rwRASTERDONTALLOCATE;
    } else {
        raster = RwRasterCreate(rasterHeader.width, rasterHeader.height, rasterHeader.depth, rasterHeader.type | rasterHeader.format);
        if (raster == NULL) {
            return FALSE;
        }
    }

    ext = RWXBRASTEREXT(raster);
    ext->compressed = rasterHeader.compressed;
    ext->alpha = (RwUInt8)rasterHeader.alpha;

    if (rasterHeader.format & rwRASTERFORMATPAL4) {
        void *palette = RwRasterLockPalette(raster, rwRASTERLOCKWRITE);

        if (RwStreamRead(stream, palette, 32 * sizeof(D3DCOLOR)) != 32 * sizeof(D3DCOLOR)) {
            return FALSE;
        }
        RwRasterUnlockPalette(raster);
    } else if (rasterHeader.format & rwRASTERFORMATPAL8) {
        void *palette = RwRasterLockPalette(raster, rwRASTERLOCKWRITE);

        if (RwStreamRead(stream, palette, 256 * sizeof(D3DCOLOR)) != 256 * sizeof(D3DCOLOR)) {
            return FALSE;
        }
        RwRasterUnlockPalette(raster);
    }

    if (ext->cube) {
        for (ext->face = 0; ext->face < 6; ext->face++) {
            for (level = 0; level < rasterHeader.numLevels; level++) {
                RwUInt32 levelSize = _rwXbRasterGetLevelSize(raster, (RwUInt8)level);
                void    *pixels = RwRasterLock(raster, (RwUInt8)level, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

                if (!RwStreamRead(stream, pixels, levelSize)) {
                    return FALSE;
                }
                RwRasterUnlock(raster);
            }
        }
        ext->face = 0;
    } else if (version < NATIVETEXTUREVERSIONSIZES) {
        /* the levels follow one another in the texture's memory, which this address does not cache */
        D3DBaseTexture *d3dTexture = ext->d3d.texture;
        RwUInt8        *pixels = (RwUInt8 *)(d3dTexture->Data | 0x80000000);
        RwUInt32        i;

        for (i = 0; i < rasterHeader.numLevels; i++) {
            RwUInt32 levelSize;

            if (RwStreamRead(stream, &levelSize, sizeof(levelSize)) != sizeof(levelSize)) {
                return FALSE;
            }
            if (RwStreamRead(stream, pixels, levelSize) != levelSize) {
                return FALSE;
            }
            pixels += levelSize;
        }
    } else {
        RwUInt32 numRead = RwStreamRead(stream, (void *)(ext->d3d.texture->Data | 0x80000000), rasterHeader.size);

        if (numRead != rasterHeader.size) {
            return FALSE;
        }
    }

    texture = RwTextureCreate(raster);
    if (texture == NULL) {
        RwRasterDestroy(raster);
        return FALSE;
    }
    texture->filterAddressing = (texture->filterAddressing & ~0xFF) | ((RwUInt32)textureHeader.filterAddressing & 0xFF);
    texture->filterAddressing = (texture->filterAddressing & ~0xF00) |
                                (((RwUInt32)(textureHeader.filterAddressing >> 8) << 8) & 0xF00);
    texture->filterAddressing = (texture->filterAddressing & ~0xF000) |
                                (((RwUInt32)(textureHeader.filterAddressing >> 12) << 12) & 0xF000);
    RwTextureSetName(texture, textureHeader.name);
    RwTextureSetMaskName(texture, textureHeader.mask);
    *(RwTexture **)pInOut = texture;
    return TRUE;
}
