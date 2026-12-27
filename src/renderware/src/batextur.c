/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/batextur.c: textures and texture dictionaries: reading an image into a texture,
 * its smaller levels (mipmaps), palettes for paletted rasters, and the search by name.
 */
#include <string.h>

#include "renderware/palquant.h"
#include "renderware/rwmodule.h"
#include "renderware/rwrender.h"

// GLOBAL: 0x0036CC34
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/batextur.c#2 $";

typedef RwTexture *(*RwTextureCallBackRead)(const RwChar *name, const RwChar *maskName);
typedef RwTexture *(*RwTextureCallBackFind)(const RwChar *name);
typedef RwRaster *(*RwTextureCallBackMipmapGeneration)(RwRaster *raster, RwImage *image);
typedef RwBool (*RwTextureCallBackMipmapName)(RwChar *name, RwChar *maskName, RwUInt8 mipLevel, RwInt32 format);

typedef struct rwTextureGlobals {
    RwLinkList       texDictList;                           /* +0x00, all dictionaries */
    RwFreeList      *textureFreeList;                       /* +0x08 */
    RwFreeList      *texDictFreeList;                       /* +0x0C */
    RwTexDictionary *currentTexDict;                        /* +0x10 */
    RwTextureCallBackRead readCallBack;                     /* +0x14 */
    RwTextureCallBackFind findCallBack;                     /* +0x18 */
    RwBool           mipmapping;                            /* +0x1C */
    RwBool           autoMipmapping;                        /* +0x20 */
    void            *scratch;                               /* +0x24, (guess) only freed here */
    RwUInt16         scratchSize;                           /* +0x28, (guess) */
    RwTextureCallBackMipmapGeneration mipmapGenerationCallBack; /* +0x2C */
    RwTextureCallBackMipmapName mipmapNameCallBack;         /* +0x30 */
} rwTextureGlobals;                                         /* 0x34 */

#define rwTEXDICTIONARY 6                   /* RwObject.type */
#define rwMAXTEXTURENAME 256
#define rwMAXMIPLEVELS   16
#define rwPALETTESDIFFER 64                 /* more than there are levels */

#define rasterFormat(raster) ((raster)->cFormat << 8)

#define rwTextureSetFilterMode(tex, filter) \
    ((tex)->filterAddressing = ((tex)->filterAddressing & ~0x000000FF) | (filter))
#define rwTextureSetAddressing(tex, mode) \
    ((tex)->filterAddressing = ((tex)->filterAddressing & ~0x0000FF00) | (((mode) << 8) | ((mode) << 12)))

// GLOBAL: 0x003C0B74
RwPluginRegistry textureTKList = {sizeof(RwTexture), sizeof(RwTexture), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0B8C
RwPluginRegistry texDictTKList = {sizeof(RwTexDictionary), sizeof(RwTexDictionary), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0BA4
static RwInt32 textureFreeListBlockSize = 128;
// GLOBAL: 0x003C0BA8
static RwInt32 textureFreeListPreallocBlocks = 1;
// GLOBAL: 0x003C0BAC
static RwInt32 texDictFreeListBlockSize = 5;
// GLOBAL: 0x003C0BB0
static RwInt32 texDictFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041ACCC
static RwFreeList textureFreeListStorage = {0};
// GLOBAL: 0x0041ACF0
static RwModuleInfo textureModule = {0};
// GLOBAL: 0x0041ACF8
static RwFreeList texDictFreeListStorage = {0};
// GLOBAL: 0x0041AD1C
static RwTexDictionary *dummyTexDict = NULL;

#define RWTEXTUREGLOBAL(variable) (RWPLUGINOFFSET(rwTextureGlobals, RwEngineInstance, textureModule.globalsOffset)->variable)

/* a copy of a name that never overruns its array; a longer name is reported and cut */
#define NameCopy(dest, name, size)                                                                      \
    do {                                                                                                \
        RWSRCGLOBAL(stringFuncs).vecStrncpy((dest), (name), (size));                                    \
        if (RWSRCGLOBAL(stringFuncs).vecStrlen(name) >= (size)) {                                       \
            RWERROR((E_RW_STRINGTOOLONG, (name), (size), (size) - 1, (name)[(size) - 1]));              \
            (dest)[(size) - 1] = '\0';                                                                  \
        }                                                                                               \
    } while (0)

/* the letter of a level: none for the first one */
static __inline RwChar CalculateIndexCharacter(RwUInt8 mipLevel)
{
    // GLOBAL: 0x0036CC70
    static const RwChar mipmapDigits[] = "0123456789abcdef";

    return ((mipLevel > 0) && (mipLevel < rwMAXMIPLEVELS)) ? mipmapDigits[mipLevel] : (RwChar)0;
}

/* "wall" becomes "wallm1", "wallm2", ... for the smaller levels */
// FUNCTION: 0x001E2330
static RwBool TextureDefaultMipmapName(RwChar *name, RwChar *maskName, RwUInt8 mipLevel, RwInt32 format)
{
    RwChar postfix[3];

    postfix[0] = 'm';
    postfix[1] = CalculateIndexCharacter(mipLevel);
    postfix[2] = '\0';

    if (postfix[1]) {
        RWSRCGLOBAL(stringFuncs).vecStrcat(name, postfix);
        if (maskName && maskName[0]) {
            RWSRCGLOBAL(stringFuncs).vecStrcat(maskName, postfix);
        }
    }

    return TRUE;
}

/* replace the image by one with a palette of its own */
// FUNCTION: 0x001E2390
static RwBool PalettizeImage(RwImage **image, RwInt32 depth)
{
    RwRGBA palette[256];
    rwPalQuant pq;
    RwImage *palettized;

    if (!RwPalQuantInit(&pq)) {
        return FALSE;
    }

    RwPalQuantAddImage(&pq, *image, 1.0f);
    RwPalQuantResolvePalette(palette, 1 << depth, &pq);

    palettized = RwImageCreate((*image)->width, (*image)->height, depth);
    if (palettized) {
        RwImageAllocatePixels(palettized);
        RwPalQuantMatchImage(palettized->cpPixels, palettized->stride, palettized->depth, FALSE, &pq, *image);
        memcpy(palettized->palette, palette, (1 << depth) * sizeof(RwRGBA));
        RwImageDestroy(*image);
        *image = palettized;
    } else {
        return FALSE;
    }

    RwPalQuantTerm(&pq);
    return TRUE;
}

/*
 * All levels of a paletted raster share one palette. If the images have the same one already it is only copied; else one is found
 * for all of them. baseImage belongs to the caller and is not destroyed.
 */
// FUNCTION: 0x001E2480
static RwBool PalettizeMipmaps(RwRGBA *palette, RwImage *baseImage, RwImage **mipmaps, RwInt32 numMipLevels, RwInt32 depth)
{
    rwPalQuant pq;
    RwInt32 i;

    if (mipmaps[0]->palette) {
        for (i = 1; i < numMipLevels; i++) {
            const RwUInt32 *palette0 = (const RwUInt32 *)mipmaps[0]->palette;
            const RwUInt32 *paletteN = (const RwUInt32 *)mipmaps[i]->palette;
            RwInt32 j;

            if (!palette0 || !paletteN) {
                i = rwPALETTESDIFFER;
                break;
            }
            for (j = 0; j < (1 << depth); j++) {
                if (palette0[j] != paletteN[j]) {
                    i = rwPALETTESDIFFER;
                    break;
                }
            }
        }
        if (i == numMipLevels) {
            memcpy(palette, mipmaps[0]->palette, (1 << mipmaps[0]->depth) * sizeof(RwRGBA));
            return TRUE;
        }
    }

    if (!RwPalQuantInit(&pq)) {
        return FALSE;
    }

    for (i = 0; i < numMipLevels; i++) {
        RwPalQuantAddImage(&pq, mipmaps[i], 1.0f);
    }
    RwPalQuantResolvePalette(palette, 1 << depth, &pq);

    for (i = 0; i < numMipLevels; i++) {
        RwImage *original = mipmaps[i];
        RwImage *palettized = RwImageCreate(original->width, original->height, depth);

        if (palettized) {
            RwImageAllocatePixels(palettized);
            RwPalQuantMatchImage(palettized->cpPixels, palettized->stride, palettized->depth, FALSE, &pq, original);
            palettized->palette = palette;
            mipmaps[i] = palettized;
            if (original != baseImage) {
                RwImageDestroy(original);
            }
        } else {
            return FALSE;
        }
    }

    RwPalQuantTerm(&pq);
    return TRUE;
}

/*
 * Read an image and its mask and give it the size of a raster. With a width or height of 0 the size and format come from the image;
 * else they are those of the level to be filled.
 */
// FUNCTION: 0x001E2650
static RwImage *TextureImageReadAndSize(const RwChar *name, const RwChar *maskName, RwInt32 rasterFlags, RwInt32 *width,
                                        RwInt32 *height, RwInt32 *depth, RwInt32 *format)
{
    RwChar imageName[rwMAXTEXTURENAME];
    RwChar imageMaskName[rwMAXTEXTURENAME];
    const RwChar *extension;
    RwImage *image;

    NameCopy(imageName, name, sizeof(imageName));
    extension = RwImageFindFileType(name);
    if (extension) {
        RWSRCGLOBAL(stringFuncs).vecStrcat(imageName, extension);
    }

    imageMaskName[0] = '\0';
    if (maskName && maskName[0]) {
        NameCopy(imageMaskName, maskName, sizeof(imageMaskName));
        extension = RwImageFindFileType(maskName);
        if (extension) {
            RWSRCGLOBAL(stringFuncs).vecStrcat(imageMaskName, extension);
        }
    }

    image = RwImageReadMaskedImage(imageName, imageMaskName);
    if (!image) {
        return NULL;
    }

    if ((*width == 0) || (*height == 0)) {
        if (!RwImageFindRasterFormat(image, rasterFlags, width, height, depth, format)) {
            RwImageDestroy(image);
            RWERROR((E_RW_INVIMAGEDEPTH));
            return NULL;
        }
    }

    if ((image->width != *width) || (image->height != *height)) {
        RwInt32 imageDepth = image->depth;
        RwImage *resampled;

        if (imageDepth != 32) {
            RwImage *original = image;

            image = RwImageCreate(original->width, original->height, 32);
            if (!image) {
                RwImageDestroy(original);
                return NULL;
            }
            if (!RwImageAllocatePixels(image)) {
                RwImageDestroy(image);
                RwImageDestroy(original);
                return NULL;
            }
            RwImageCopy(image, original);
            RwImageDestroy(original);
        }

        resampled = RwImageCreate(*width, *height, 32);
        if (!resampled) {
            RwImageDestroy(image);
            return NULL;
        }
        if (!RwImageAllocatePixels(resampled)) {
            RwImageDestroy(resampled);
            RwImageDestroy(image);
            return NULL;
        }
        RwImageResample(resampled, image);
        RwImageDestroy(image);
        image = resampled;

        if (imageDepth == 4) {
            PalettizeImage(&image, imageDepth);
        } else if (imageDepth == 8) {
            PalettizeImage(&image, imageDepth);
        }
    }

    return image;
}

/* fill the smaller levels of a raster with averages of the largest one; image is that level, or NULL to read it from the raster */
// FUNCTION: 0x001E2930
static RwRaster *TextureRasterDefaultBuildMipmaps(RwRaster *raster, RwImage *image)
{
    RwRGBA palette[256];
    RwImage *mipmaps[rwMAXMIPLEVELS];
    RwInt32 width = raster->width;
    RwInt32 height = raster->height;
    RwInt32 autoMipmap;
    RwInt32 i;
    RwInt32 numMipLevels;

    if (!image) {
        mipmaps[0] = RwImageCreate(width, height, 32);
        if (mipmaps[0]) {
            if (!RwImageAllocatePixels(mipmaps[0])) {
                return NULL;
            }
            RwImageSetFromRaster(mipmaps[0], raster);
        }
    } else if (image->depth != 32) {
        mipmaps[0] = RwImageCreate(width, height, 32);
        if (mipmaps[0]) {
            if (!RwImageAllocatePixels(mipmaps[0])) {
                return NULL;
            }
            RwImageCopy(mipmaps[0], image);
        }
    } else {
        mipmaps[0] = image;
    }
    if (!mipmaps[0]) {
        return NULL;
    }

    /* locking a level of a raster with the flag would build the levels */
    autoMipmap = raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8);
    raster->cFormat &= ~autoMipmap;

    numMipLevels = RwRasterGetNumLevels(raster);
    for (i = 1; i < numMipLevels; i++) {
        mipmaps[i] = NULL;
        if (RwRasterLock(raster, (RwUInt8)i, rwRASTERLOCKREAD)) {
            mipmaps[i] = RwImageCreateResample(mipmaps[i - 1], raster->width, raster->height);
            RwRasterUnlock(raster);
        }
        if (!mipmaps[i]) {
            while (--i >= 0) {
                if (mipmaps[i] != image) {
                    RwImageDestroy(mipmaps[i]);
                }
            }
            raster->cFormat |= autoMipmap;
            return NULL;
        }
    }

    if (rasterFormat(raster) & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)) {
        /* (sic) after a failure only the first image is destroyed: the return stands inside the loop */
        if (rasterFormat(raster) & rwRASTERFORMATPAL4) {
            if (!PalettizeMipmaps(palette, image, mipmaps, numMipLevels, 4)) {
                for (i = 0; i < numMipLevels; i++) {
                    if (mipmaps[i] != image) {
                        RwImageDestroy(mipmaps[i]);
                    }
                    raster->cFormat |= autoMipmap;
                    return NULL;
                }
            }
        } else {
            if (!PalettizeMipmaps(palette, image, mipmaps, numMipLevels, 8)) {
                for (i = 0; i < numMipLevels; i++) {
                    if (mipmaps[i] != image) {
                        RwImageDestroy(mipmaps[i]);
                    }
                    raster->cFormat |= autoMipmap;
                    return NULL;
                }
            }
        }
        RwImageGammaCorrect(mipmaps[0]);
    } else {
        for (i = 0; i < numMipLevels; i++) {
            RwImageGammaCorrect(mipmaps[i]);
        }
    }

    for (i = 0; i < numMipLevels; i++) {
        if (RwRasterLock(raster, (RwUInt8)i, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH)) {
            RwRasterSetFromImage(raster, mipmaps[i]);
            RwRasterUnlock(raster);
        }
        if (mipmaps[i] != image) {
            RwImageDestroy(mipmaps[i]);
        }
    }

    raster->cFormat |= autoMipmap;
    return raster;
}

// FUNCTION: 0x001E2BB0
static RwBool TextureAnnihilate(RwTexture *texture)
{
    /* the destructors of plugins may use the texture */
    texture->refCount++;
    _rwPluginRegistryDeInitObject(&textureTKList, texture);

    if (texture->dict) {
        rwLinkListRemoveLLLink(&texture->lInDictionary);
    }
    if (texture->raster) {
        RwRasterDestroy(texture->raster);
        texture->raster = NULL;
    }
    texture->refCount--;

    RwFreeListFree(RWTEXTUREGLOBAL(textureFreeList), texture);
    return TRUE;
}

/* TRUE if two names are equal but for the case of their letters */
// FUNCTION: 0x001E2C20
static RwBool StringCompare(const RwChar *string1, const RwChar *string2)
{
    while (*string1 && *string2) {
        RwChar char1 = *string1;
        RwChar char2 = *string2;

        if ((char1 >= 'a') && (char1 <= 'z')) {
            char1 -= 'a' - 'A';
        }
        if ((char2 >= 'a') && (char2 <= 'z')) {
            char2 -= 'a' - 'A';
        }
        if (char1 != char2) {
            return FALSE;
        }
        string1++;
        string2++;
    }

    return (*string1 == *string2);
}

// FUNCTION: 0x001E2C70
RwTexDictionary *RwTexDictionaryCreate(void)
{
    RwTexDictionary *dict = (RwTexDictionary *)RwFreeListAlloc(RWTEXTUREGLOBAL(texDictFreeList), rwMEMHINTDUR_EVENT | 0x16);

    if (!dict) {
        return NULL;
    }

    rwObjectInitialize(dict, rwTEXDICTIONARY, 0);
    rwLinkListAddLLLink(&RWTEXTUREGLOBAL(texDictList), &dict->lInInstance);
    rwLinkListInitialize(&dict->texturesInDict);

    _rwPluginRegistryInitObject(&texDictTKList, dict);
    return dict;
}

// FUNCTION: 0x001E2CE0
const RwTexDictionary *RwTexDictionaryForAllTextures(const RwTexDictionary *dict, RwTextureCallBack fpCallBack, void *pData)
{
    const RwLLLink *cur = rwLinkListGetFirstLLLink(&dict->texturesInDict);
    const RwLLLink *end = rwLinkListGetTerminator(&dict->texturesInDict);

    while (cur != end) {
        const RwLLLink *next = rwLLLinkGetNext(cur);

        if (!fpCallBack(rwLLLinkGetData(cur, RwTexture, lInDictionary), pData)) {
            break;
        }
        cur = next;
    }

    return dict;
}

// FUNCTION: 0x001E2D30
RwTexture *RwTextureCreate(RwRaster *raster)
{
    RwTexture *texture = (RwTexture *)RwFreeListAlloc(RWTEXTUREGLOBAL(textureFreeList), rwMEMHINTDUR_EVENT | 0x06);

    if (texture) {
        texture->dict = NULL;
        texture->name[0] = '\0';
        texture->mask[0] = '\0';
        texture->raster = raster;
        texture->refCount = 1;
        texture->filterAddressing = 0;
        rwTextureSetAddressing(texture, rwTEXTUREADDRESSWRAP);
        rwTextureSetFilterMode(texture, rwFILTERNEAREST);

        _rwPluginRegistryInitObject(&textureTKList, texture);
    }

    return texture;
}

// FUNCTION: 0x001E2D90
RwBool RwTextureDestroy(RwTexture *texture)
{
    RwBool result = TRUE;

    texture->refCount--;
    if (texture->refCount <= 0) {
        result = TextureAnnihilate(texture);
    }

    return result;
}

// FUNCTION: 0x001E2DB0
RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name)
{
    NameCopy(texture->name, name, sizeof(texture->name));
    return texture;
}

// FUNCTION: 0x001E2E20
RwTexture *RwTextureSetMaskName(RwTexture *texture, const RwChar *maskName)
{
    NameCopy(texture->mask, maskName, sizeof(texture->mask));
    return texture;
}

// FUNCTION: 0x001E2E90
RwTexture *RwTexDictionaryFindNamedTexture(RwTexDictionary *dict, const RwChar *name)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&dict->texturesInDict);
    RwLLLink *end = rwLinkListGetTerminator(&dict->texturesInDict);

    while (cur != end) {
        RwTexture *texture = rwLLLinkGetData(cur, RwTexture, lInDictionary);

        if (texture->name && StringCompare(texture->name, name)) {
            return texture;
        }
        cur = rwLLLinkGetNext(cur);
    }

    return NULL;
}

/* RwTextureGenerateMipmapName, which nothing calls out of line */
static __inline RwBool TextureGenerateMipmapName(RwChar *name, RwChar *maskName, RwUInt8 mipLevel, RwInt32 format)
{
    if (RWTEXTUREGLOBAL(mipmapNameCallBack)) {
        return RWTEXTUREGLOBAL(mipmapNameCallBack)(name, maskName, mipLevel, format);
    }
    return FALSE;
}

// FUNCTION: 0x001E2ED0
RwBool RwTextureRasterGenerateMipmaps(RwRaster *raster, RwImage *image)
{
    if (RWTEXTUREGLOBAL(mipmapGenerationCallBack)(raster, image)) {
        return TRUE;
    }
    return FALSE;
}

/* a texture of one level */
// FUNCTION: 0x001E2EF0
static RwTexture *TextureDefaultNormalRead(const RwChar *name, const RwChar *maskName)
{
    RwChar imageName[rwMAXTEXTURENAME];
    RwChar imageMaskName[rwMAXTEXTURENAME];
    RwRGBA palette[256];
    RwImage *image;
    RwTexture *texture;
    RwRaster *raster;
    RwInt32 width, height, depth, format;

    NameCopy(imageName, name, sizeof(imageName));
    imageMaskName[0] = '\0';
    if (maskName && maskName[0]) {
        NameCopy(imageMaskName, maskName, sizeof(imageMaskName));
    }

    TextureGenerateMipmapName(imageName, imageMaskName, 0, rwRASTERTYPETEXTURE);

    width = 0;
    height = 0;
    image = TextureImageReadAndSize(imageName, imageMaskName, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);
    if (!image) {
        return NULL;
    }

    raster = RwRasterCreate(width, height, depth, format);
    if (!raster) {
        RwImageDestroy(image);
        return NULL;
    }

    if (rasterFormat(raster) & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)) {
        if (rasterFormat(raster) & rwRASTERFORMATPAL4) {
            PalettizeMipmaps(palette, NULL, &image, 1, 4);
        } else {
            PalettizeMipmaps(palette, NULL, &image, 1, 8);
        }
        image->palette = palette;
    }

    RwImageGammaCorrect(image);
    if (!RwRasterSetFromImage(raster, image)) {
        RwRasterDestroy(raster);
        RwImageDestroy(image);
        return NULL;
    }
    RwImageDestroy(image);

    texture = RwTextureCreate(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return NULL;
    }

    RwTextureSetName(texture, name);
    if (maskName) {
        RwTextureSetMaskName(texture, maskName);
    } else {
        RwTextureSetMaskName(texture, "");
    }

    return texture;
}

/* a texture with mipmaps: one image file for each level, unless the driver is to make the smaller ones */
// FUNCTION: 0x001E3140
// NONMATCHING: 159 rows, 1360 bytes for 1270, all because RwTextureCreate is inlined here and called in the game: with
// `#pragma auto_inline(off)` around RwTextureCreate the whole file matches. The pragma is left out: tools/gate.py does not allow it, and
// nothing shows that the original had it. Masks around the filter and addressing values did not stop the inlining (rw2a)
static RwTexture *TextureDefaultMipmapRead(const RwChar *name, const RwChar *maskName)
{
    RwChar imageName[rwMAXTEXTURENAME];
    RwChar imageMaskName[rwMAXTEXTURENAME];
    RwRGBA palette[256];
    RwImage *mipmaps[rwMAXMIPLEVELS];
    RwRaster *raster;
    RwTexture *texture;
    RwInt32 width, height, depth, format;
    RwInt32 rasterFlags;
    RwInt32 i;
    RwInt32 numMipLevels;

    NameCopy(imageName, name, sizeof(imageName));
    imageMaskName[0] = '\0';
    if (maskName && maskName[0]) {
        NameCopy(imageMaskName, maskName, sizeof(imageMaskName));
    }

    rasterFlags = rwRASTERTYPETEXTURE;
    if (RWTEXTUREGLOBAL(mipmapping)) {
        rasterFlags |= rwRASTERFORMATMIPMAP;
        if (RWTEXTUREGLOBAL(autoMipmapping)) {
            rasterFlags |= rwRASTERFORMATAUTOMIPMAP;
        }
    }

    TextureGenerateMipmapName(imageName, imageMaskName, 0, rasterFlags);

    width = 0;
    height = 0;
    mipmaps[0] = TextureImageReadAndSize(imageName, imageMaskName, rasterFlags, &width, &height, &depth, &format);
    if (!mipmaps[0]) {
        return NULL;
    }

    raster = RwRasterCreate(width, height, depth, format);
    if (!raster) {
        RwImageDestroy(mipmaps[0]);
        return NULL;
    }

    if (format & rwRASTERFORMATMIPMAP) {
        if (format & rwRASTERFORMATAUTOMIPMAP) {
            if (!RwRasterSetFromImage(raster, mipmaps[0])) {
                RwRasterDestroy(raster);
                RwImageDestroy(mipmaps[0]);
                return NULL;
            }
            RwImageDestroy(mipmaps[0]);
        } else {
            numMipLevels = RwRasterGetNumLevels(raster);
            for (i = 1; i < numMipLevels; i++) {
                NameCopy(imageName, name, sizeof(imageName));
                imageMaskName[0] = '\0';
                if (maskName && maskName[0]) {
                    NameCopy(imageMaskName, maskName, sizeof(imageMaskName));
                }

                TextureGenerateMipmapName(imageName, imageMaskName, (RwUInt8)i, rasterFlags);

                /* while a level is locked the raster has that level's size */
                RwRasterLock(raster, (RwUInt8)i, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
                width = raster->width;
                height = raster->height;
                depth = raster->depth;
                format = rasterFormat(raster) | raster->cType;
                RwRasterUnlock(raster);

                mipmaps[i] = TextureImageReadAndSize(imageName, imageMaskName, rasterFlags, &width, &height, &depth, &format);
                if (!mipmaps[i]) {
                    while (--i >= 0) {
                        RwImageDestroy(mipmaps[i]);
                    }
                    RwRasterDestroy(raster);
                    return NULL;
                }
            }

            if (rasterFormat(raster) & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)) {
                if (rasterFormat(raster) & rwRASTERFORMATPAL4) {
                    PalettizeMipmaps(palette, NULL, mipmaps, numMipLevels, 4);
                } else {
                    PalettizeMipmaps(palette, NULL, mipmaps, numMipLevels, 8);
                }
                RwImageGammaCorrect(mipmaps[0]);
            } else {
                for (i = 0; i < numMipLevels; i++) {
                    RwImageGammaCorrect(mipmaps[i]);
                }
            }

            for (i = 0; i < numMipLevels; i++) {
                if (RwRasterLock(raster, (RwUInt8)i, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH)) {
                    if (!RwRasterSetFromImage(raster, mipmaps[i])) {
                        while (i < numMipLevels) {
                            RwImageDestroy(mipmaps[i]);
                            i++;
                        }
                        RwRasterDestroy(raster);
                        return NULL;
                    }
                    RwRasterUnlock(raster);
                }
                RwImageDestroy(mipmaps[i]);
            }
        }
    } else {
        RwImageGammaCorrect(mipmaps[0]);
        if (!RwRasterSetFromImage(raster, mipmaps[0])) {
            RwRasterDestroy(raster);
            RwImageDestroy(mipmaps[0]);
            return NULL;
        }
        RwImageDestroy(mipmaps[0]);
    }

    texture = RwTextureCreate(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return NULL;
    }

    RwTextureSetName(texture, name);
    if (maskName) {
        RwTextureSetMaskName(texture, maskName);
    } else {
        RwTextureSetMaskName(texture, "");
    }

    return texture;
}

// FUNCTION: 0x001E3640
static RwTexture *TextureDefaultRead(const RwChar *name, const RwChar *maskName)
{
    RwTexture *texture;

    if (RWTEXTUREGLOBAL(mipmapping)) {
        texture = TextureDefaultMipmapRead(name, maskName);
    } else {
        texture = TextureDefaultNormalRead(name, maskName);
    }

    return texture;
}

/* look in the current dictionary, or in all of them if there is none */
// FUNCTION: 0x001E3670
static RwTexture *TextureDefaultFind(const RwChar *name)
{
    RwTexDictionary *dict = RWTEXTUREGLOBAL(currentTexDict);
    RwTexture *texture;
    RwLLLink *cur, *end;

    if (dict) {
        texture = RwTexDictionaryFindNamedTexture(dict, name);
        return texture;
    }

    cur = rwLinkListGetFirstLLLink(&RWTEXTUREGLOBAL(texDictList));
    end = rwLinkListGetTerminator(&RWTEXTUREGLOBAL(texDictList));
    while (cur != end) {
        dict = rwLLLinkGetData(cur, RwTexDictionary, lInInstance);
        texture = RwTexDictionaryFindNamedTexture(dict, name);
        if (texture) {
            return texture;
        }
        cur = rwLLLinkGetNext(cur);
    }

    return NULL;
}

// FUNCTION: 0x001E36F0
RwBool RwTexDictionaryDestroy(RwTexDictionary *dict)
{
    if (RWTEXTUREGLOBAL(currentTexDict) == dict) {
        RWTEXTUREGLOBAL(currentTexDict) = NULL;
    }

    /* the function has one parameter less than a callback; its result, TRUE, goes on with the next texture */
    RwTexDictionaryForAllTextures(dict, (RwTextureCallBack)RwTextureDestroy, NULL);

    _rwPluginRegistryDeInitObject(&texDictTKList, dict);
    rwLinkListRemoveLLLink(&dict->lInInstance);
    RwFreeListFree(RWTEXTUREGLOBAL(texDictFreeList), dict);
    return TRUE;
}

// FUNCTION: 0x001E3760
void *_rwTextureClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWTEXTUREGLOBAL(scratch)) {
        RwFree(RWTEXTUREGLOBAL(scratch));
        RWTEXTUREGLOBAL(scratch) = NULL;
        RWTEXTUREGLOBAL(scratchSize) = 0;
    }

    /* the application may have destroyed the first dictionary itself: look whether it is still there */
    if (RWTEXTUREGLOBAL(textureFreeList) && RWTEXTUREGLOBAL(texDictFreeList)) {
        RwLLLink *cur = rwLinkListGetFirstLLLink(&RWTEXTUREGLOBAL(texDictList));
        RwLLLink *end = rwLinkListGetTerminator(&RWTEXTUREGLOBAL(texDictList));

        while (cur != end) {
            RwTexDictionary *dict = rwLLLinkGetData(cur, RwTexDictionary, lInInstance);

            if (dict == dummyTexDict) {
                RwTexDictionaryDestroy(dummyTexDict);
                dummyTexDict = NULL;
                break;
            }
            cur = rwLLLinkGetNext(cur);
        }
    }

    if (RWTEXTUREGLOBAL(textureFreeList)) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(textureFreeList));
        RWTEXTUREGLOBAL(textureFreeList) = NULL;
    }
    if (RWTEXTUREGLOBAL(texDictFreeList)) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(texDictFreeList));
        RWTEXTUREGLOBAL(texDictFreeList) = NULL;
    }

    textureModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001E3830
void *_rwTextureOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    textureModule.globalsOffset = offset;

    RWTEXTUREGLOBAL(textureFreeList) =
        RwFreeListCreateAndPreallocateSpace(textureTKList.sizeOfStruct, textureFreeListBlockSize, sizeof(RwUInt32),
                                            textureFreeListPreallocBlocks, &textureFreeListStorage,
                                            rwMEMHINTDUR_GLOBAL | 0x06);
    if (!RWTEXTUREGLOBAL(textureFreeList)) {
        return NULL;
    }

    RWTEXTUREGLOBAL(texDictFreeList) =
        RwFreeListCreateAndPreallocateSpace(texDictTKList.sizeOfStruct, texDictFreeListBlockSize, sizeof(RwUInt32),
                                            texDictFreeListPreallocBlocks, &texDictFreeListStorage,
                                            rwMEMHINTDUR_GLOBAL | 0x0408);
    if (!RWTEXTUREGLOBAL(texDictFreeList)) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(textureFreeList));
        RWTEXTUREGLOBAL(textureFreeList) = NULL;
        return NULL;
    }

    rwLinkListInitialize(&RWTEXTUREGLOBAL(texDictList));
    textureModule.numInstances++;

    dummyTexDict = RwTexDictionaryCreate();
    RWTEXTUREGLOBAL(currentTexDict) = dummyTexDict;
    if (!RWTEXTUREGLOBAL(currentTexDict)) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(texDictFreeList));
        RWTEXTUREGLOBAL(texDictFreeList) = NULL;
        RwFreeListDestroy(RWTEXTUREGLOBAL(textureFreeList));
        RWTEXTUREGLOBAL(textureFreeList) = NULL;
        return NULL;
    }

    RWTEXTUREGLOBAL(mipmapping) = FALSE;
    RWTEXTUREGLOBAL(autoMipmapping) = FALSE;
    RWTEXTUREGLOBAL(findCallBack) = TextureDefaultFind;
    RWTEXTUREGLOBAL(readCallBack) = TextureDefaultRead;
    RWTEXTUREGLOBAL(mipmapGenerationCallBack) = TextureRasterDefaultBuildMipmaps;
    RWTEXTUREGLOBAL(mipmapNameCallBack) = TextureDefaultMipmapName;
    RWTEXTUREGLOBAL(scratch) = NULL;
    RWTEXTUREGLOBAL(scratchSize) = 0;

    return instance;
}
