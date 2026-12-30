/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/baimage.c: images in system memory: palettes, masks, gamma, and the search for
 * image files along a path.
 */
#include <math.h>
#include <string.h>

#include "renderware/rwmodule.h"

// GLOBAL: 0x0036C91C
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/baimage.c#1 $";

typedef RwImage *(*RwImageCallBackRead)(const RwChar *imageName);
typedef RwImage *(*RwImageCallBackWrite)(RwImage *image, const RwChar *imageName);

/* one kind of image file, known by its two extensions ("." included) */
typedef struct rwImageFormat rwImageFormat;
struct rwImageFormat {
    RwChar extension[20];                   /* +0x00 */
    RwChar extensionAlt[20];                /* +0x14 */
    RwImageCallBackRead  fpImageRead;       /* +0x28 */
    RwImageCallBackWrite fpImageWrite;      /* +0x2C */
    rwImageFormat *nextFormat;              /* +0x30 */
};                                          /* 0x34 */

typedef struct rwImageGlobals {
    RwFreeList    *imageFreeList;           /* +0x000 */
    RwChar        *imagePath;               /* +0x004, directories, each with its ending slash and a ';' between them */
    RwInt32        imagePathSize;           /* +0x008 */
    RwUInt8        gammaTable[256];         /* +0x00C */
    RwUInt8        invGammaTable[256];      /* +0x10C */
    RwReal         gammaVal;                /* +0x20C */
    void          *scratchMem;              /* +0x210, a file name while it is being tried */
    RwInt32        scratchMemSize;          /* +0x214 */
    RwFreeList    *imageFormatFreeList;     /* +0x218 */
    rwImageFormat *imageFormats;            /* +0x21C */
} rwImageGlobals;                           /* 0x220 */

#define rwIMAGEPATHSIZE    256
#define rwIMAGESCRATCHSIZE 256

// GLOBAL: 0x003C0B30
static RwPluginRegistry imageTKList = {sizeof(RwImage), sizeof(RwImage), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0B48
static RwInt32 imageFreeListBlockSize = 128;
// GLOBAL: 0x003C0B4C
static RwInt32 imageFreeListPreallocBlocks = 1;
/* not read by anything: _rwImageOpen takes the images' block size for the formats too */
// GLOBAL: 0x003C0B50
RwInt32 _rwImageFormatFreeListBlockSize = 3;
// GLOBAL: 0x003C0B54
static RwInt32 imageFormatFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041ABB4
static RwModuleInfo imageModule = {0};
// GLOBAL: 0x0041ABBC
static RwFreeList imageFreeListStorage = {0};
// GLOBAL: 0x0041ABE0
static RwFreeList imageFormatFreeListStorage = {0};

#define RWIMAGEGLOBAL(variable) (RWPLUGINOFFSET(rwImageGlobals, RwEngineInstance, imageModule.globalsOffset)->variable)

RwBool _rwpathisabsolute(const RwChar *path);

// FUNCTION: 0x001DF030
void *_rwImageClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWIMAGEGLOBAL(scratchMem)) {
        RwFree(RWIMAGEGLOBAL(scratchMem));
        RWIMAGEGLOBAL(scratchMem) = NULL;
        RWIMAGEGLOBAL(scratchMemSize) = 0;
    }
    if (RWIMAGEGLOBAL(imagePath)) {
        RwFree(RWIMAGEGLOBAL(imagePath));
        RWIMAGEGLOBAL(imagePath) = NULL;
        RWIMAGEGLOBAL(imagePathSize) = 0;
    }
    while (RWIMAGEGLOBAL(imageFormats)) {
        rwImageFormat *format = RWIMAGEGLOBAL(imageFormats);

        RWIMAGEGLOBAL(imageFormats) = format->nextFormat;
        RwFreeListFree(RWIMAGEGLOBAL(imageFormatFreeList), format);
    }
    if (RWIMAGEGLOBAL(imageFormatFreeList)) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
    }
    if (RWIMAGEGLOBAL(imageFreeList)) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
    }
    imageModule.numInstances--;
    return instance;
}

/* the scratch memory with room for size bytes */
// FUNCTION: 0x001DF110
static RwChar *ImageCheckScratch(RwInt32 size)
{
    if (size > RWIMAGEGLOBAL(scratchMemSize)) {
        void *newMem;

        if (RWIMAGEGLOBAL(scratchMem)) {
            newMem = RwRealloc(RWIMAGEGLOBAL(scratchMem), size, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
        } else {
            newMem = RwMalloc(size, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
        }
        if (!newMem) {
            RWERROR((E_RW_NOMEM, size));
            return NULL;
        }
        RWIMAGEGLOBAL(scratchMem) = newMem;
        RWIMAGEGLOBAL(scratchMemSize) = size;
    }
    return (RwChar *)RWIMAGEGLOBAL(scratchMem);
}

// FUNCTION: 0x001DF1A0
void _rwImageGammaCorrectArrayOfRGBA(RwRGBA *dest, const RwRGBA *source, RwInt32 numPixels)
{
    const RwUInt8 *table = RWIMAGEGLOBAL(gammaTable);

    while (numPixels--) {
        dest->red = table[source->red];
        dest->green = table[source->green];
        dest->blue = table[source->blue];
        dest->alpha = source->alpha;
        dest++;
        source++;
    }
}

// FUNCTION: 0x001DF200
RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth)
{
    RwImage *image = (RwImage *)RwFreeListAlloc(RWIMAGEGLOBAL(imageFreeList), rwMEMHINTDUR_EVENT | rwID_IMAGE);

    if (!image) {
        return NULL;
    }
    image->width = width;
    image->height = height;
    image->depth = depth;
    image->cpPixels = NULL;
    image->palette = NULL;
    image->flags = 0;
    _rwPluginRegistryInitObject(&imageTKList, image);
    return image;
}

/* pixels and palette in one block; an image of 4 bits also has one byte for each pixel */
// FUNCTION: 0x001DF260
RwImage *RwImageAllocatePixels(RwImage *image)
{
    RwInt32 pixelSize, paletteSize, totalSize;
    RwBool  paletted = (image->depth == 4 || image->depth == 8);

    if (paletted) {
        paletteSize = (1 << image->depth) * sizeof(RwRGBA);
    } else {
        paletteSize = 0;
    }
    image->stride = (((image->depth + 7) >> 3) * image->width + 3) & ~3;
    pixelSize = image->stride * image->height;
    totalSize = pixelSize + paletteSize;
    image->cpPixels = (RwUInt8 *)RwMalloc(totalSize, rwMEMHINTDUR_EVENT | rwID_IMAGE);
    if (!image->cpPixels) {
        RWERROR((E_RW_NOMEM, totalSize));
        return NULL;
    }
    image->palette = paletted ? (RwRGBA *)(image->cpPixels + pixelSize) : NULL;
    image->flags |= rwIMAGEALLOCATED;
    return image;
}

// FUNCTION: 0x001DF320
RwImage *RwImageFreePixels(RwImage *image)
{
    RwFree(image->cpPixels);
    image->cpPixels = NULL;
    image->palette = NULL;
    image->flags &= ~rwIMAGEALLOCATED;
    return image;
}

/* the brightest of red, green and blue becomes the alpha */
#define ImageMakePixelMask(pixel)                   \
    do {                                            \
        RwInt32 _maxVal = (pixel)->red;             \
                                                    \
        if ((pixel)->green > _maxVal) {             \
            _maxVal = (pixel)->green;               \
        }                                           \
        if ((pixel)->blue > _maxVal) {              \
            _maxVal = (pixel)->blue;                \
        }                                           \
        (pixel)->alpha = (RwUInt8)_maxVal;          \
    } while (0)

// FUNCTION: 0x001DF350
RwImage *RwImageMakeMask(RwImage *image)
{
    RwInt32 i, j;

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 numEntries = 1 << image->depth;
        RwRGBA *palette = image->palette;

        for (i = 0; i < numEntries; i++) {
            ImageMakePixelMask(&palette[i]);
        }
        break;
    }
    case 32: {
        RwUInt8 *line = image->cpPixels;

        for (i = 0; i < image->height; i++) {
            RwRGBA *pixels = (RwRGBA *)line;

            for (j = 0; j < image->width; j++) {
                ImageMakePixelMask(&pixels[j]);
            }
            line += image->stride;
        }
        break;
    }
    }
    return image;
}

typedef RwChar *(*rwImagePathCallBack)(RwChar *fullName, void *data);

/* calls back with the name behind each directory of the image path until the callback returns NULL; extraSize: room it needs
   behind the name */
// FUNCTION: 0x001DF410
static const RwChar *ImagePathForAllFullNames(const RwChar *name, RwInt32 extraSize, rwImagePathCallBack callBack, void *data)
{
    RwChar *path = RWIMAGEGLOBAL(imagePath);
    RwChar *fullName;
    RwInt32 size;

    if (_rwpathisabsolute(name) || !path || !*path) {
        size = RWSRCGLOBAL(stringFuncs).vecStrlen(name) + extraSize;
        fullName = ImageCheckScratch(size);
        if (!fullName) {
            return NULL;
        }
        RWSRCGLOBAL(stringFuncs).vecStrcpy(fullName, name);
        callBack(fullName, data);
    } else {
        while (path && *path) {
            RwChar *next, *end;
            RwInt32 length;

            RWSRCGLOBAL(stringFuncs).vecStrchr(path, ';');
            next = RWSRCGLOBAL(stringFuncs).vecStrchr(path, ';');
            if (next) {
                length = next - path;
                next++;
            } else {
                length = RWSRCGLOBAL(stringFuncs).vecStrlen(path);
            }
            size = length + RWSRCGLOBAL(stringFuncs).vecStrlen(name) + extraSize;
            fullName = ImageCheckScratch(size);
            if (!fullName) {
                return NULL;
            }
            memcpy(fullName, path, length);
            end = fullName + length;
            RWSRCGLOBAL(stringFuncs).vecStrcpy(end, name);
            if (!callBack(fullName, data)) {
                return name;
            }
            path = next;
        }
    }
    return name;
}

typedef struct rwImageReadParams {
    RwImageCallBackRead fpImageRead;
    RwImage            *image;
} rwImageReadParams;

// FUNCTION: 0x001DF540
static RwChar *ImageAttempRead(RwChar *fullName, void *data)
{
    rwImageReadParams *params = (rwImageReadParams *)data;

    if (RwFexist(fullName)) {
        params->image = params->fpImageRead(fullName);
        if (params->image) {
            return NULL;
        }
    }
    return fullName;
}

/* finds the format by the file's extension and reads the first file of that name on the image path that its reader accepts */
// FUNCTION: 0x001DF570
RwImage *RwImageRead(const RwChar *imageName)
{
    const RwChar *name = imageName, *part, *extension;
    rwImageFormat *format;

    part = RWSRCGLOBAL(stringFuncs).vecStrrchr(name, ':');
    if (part) {
        name = part;
    }
    part = RWSRCGLOBAL(stringFuncs).vecStrrchr(name, '/');
    if (part) {
        name = part;
    }
    part = RWSRCGLOBAL(stringFuncs).vecStrrchr(name, '\\');
    if (part) {
        name = part;
    }
    extension = RWSRCGLOBAL(stringFuncs).vecStrrchr(name, '.');
    if (extension) {
        for (format = RWIMAGEGLOBAL(imageFormats); format; format = format->nextFormat) {
            if (!RWSRCGLOBAL(stringFuncs).vecStrcmp(format->extension, extension) ||
                !RWSRCGLOBAL(stringFuncs).vecStrcmp(format->extensionAlt, extension)) {
                if (format->fpImageRead) {
                    rwImageReadParams params;

                    params.fpImageRead = format->fpImageRead;
                    params.image = NULL;
                    ImagePathForAllFullNames(imageName, 5, ImageAttempRead, &params);
                    return params.image;
                }
                return NULL;
            }
        }
    }
    return NULL;
}

/* data: where to put the extension with which the file exists */
// FUNCTION: 0x001DF640
static RwChar *ImageDetermineExtender(RwChar *fullName, void *data)
{
    RwChar *end = fullName + RWSRCGLOBAL(stringFuncs).vecStrlen(fullName);
    rwImageFormat *format = RWIMAGEGLOBAL(imageFormats);

    while (format) {
        RWSRCGLOBAL(stringFuncs).vecStrcpy(end, format->extension);
        if (RwFexist(fullName)) {
            *(RwChar **)data = format->extension;
            return NULL;
        }
        RWSRCGLOBAL(stringFuncs).vecStrcpy(end, format->extensionAlt);
        if (RwFexist(fullName)) {
            *(RwChar **)data = format->extensionAlt;
            return NULL;
        }
        format = format->nextFormat;
    }
    return fullName;
}

// FUNCTION: 0x001DF6C0
const RwChar *RwImageFindFileType(const RwChar *imageName)
{
    RwChar *extension = NULL;

    ImagePathForAllFullNames(imageName, sizeof(((rwImageFormat *)NULL)->extension), ImageDetermineExtender, &extension);
    return extension;
}

// FUNCTION: 0x001DF6F0
static RwBool ImageStraightCopy(RwImage *destImage, const RwImage *sourceImage)
{
    RwInt32  y, lineSize;
    RwUInt8 *source, *dest;

    if (destImage->palette && sourceImage->palette && sourceImage->depth <= 8) {
        memcpy(destImage->palette, sourceImage->palette, (1 << sourceImage->depth) * sizeof(RwRGBA));
    }
    lineSize = ((destImage->depth + 7) >> 3) * destImage->width;
    source = sourceImage->cpPixels;
    dest = destImage->cpPixels;
    for (y = 0; y < destImage->height; y++) {
        memcpy(dest, source, lineSize);
        dest += destImage->stride;
        source += sourceImage->stride;
    }
    return TRUE;
}

#define rwIMAGECONVERSION(source, dest) ((RwUInt32)(((source) << 8) | (dest)))

/* copies the pixels into an image of more bits; fewer are not supported */
// FUNCTION: 0x001DF7A0
static RwBool ImageConvertDepth(RwImage *destImage, const RwImage *sourceImage)
{
    RwInt32  x, y;
    RwInt32  width = destImage->width;
    RwInt32  height = destImage->height;
    RwUInt8 *source = sourceImage->cpPixels;
    RwUInt8 *dest = destImage->cpPixels;
    const RwRGBA *palette = sourceImage->palette;

    switch (rwIMAGECONVERSION(sourceImage->depth, destImage->depth)) {
    case rwIMAGECONVERSION(4, 4):
    case rwIMAGECONVERSION(8, 8):
    case rwIMAGECONVERSION(32, 32):
        return TRUE;
    case rwIMAGECONVERSION(4, 8):
        for (y = 0; y < height; y++) {
            memcpy(dest, source, width);
            source += sourceImage->stride;
            dest += destImage->stride;
        }
        return TRUE;
    case rwIMAGECONVERSION(4, 32):
    case rwIMAGECONVERSION(8, 32):
        for (y = 0; y < height; y++) {
            RwRGBA *pixels = (RwRGBA *)dest;

            for (x = 0; x < width; x++) {
                pixels[x] = palette[source[x]];
            }
            source += sourceImage->stride;
            dest += destImage->stride;
        }
        return TRUE;
    default:
        RWERROR((E_RW_INVIMAGEDEPTH));
        break;
    }
    return FALSE;
}

/* a conversion that is not supported crashes: destImage is NULL by the time its flags are changed */
// FUNCTION: 0x001DF8C0
RwImage *RwImageCopy(RwImage *destImage, const RwImage *sourceImage)
{
    RwBool copied;

    if (destImage->depth == sourceImage->depth) {
        copied = ImageStraightCopy(destImage, sourceImage);
    } else {
        copied = ImageConvertDepth(destImage, sourceImage);
    }
    if (!copied) {
        destImage = NULL;
    }
    destImage->flags &= ~rwIMAGEGAMMACORRECTED;
    destImage->flags |= sourceImage->flags & rwIMAGEGAMMACORRECTED;
    return destImage;
}

// FUNCTION: 0x001DF910
RwImage *RwImageGammaCorrect(RwImage *image)
{
    switch (image->depth) {
    case 4:
    case 8: {
        RwRGBA *palette = image->palette;
        RwInt32 numEntries = 1 << image->depth;

        if (!palette) {
            RWERROR((E_RW_NULLP));
            return NULL;
        }
        _rwImageGammaCorrectArrayOfRGBA(palette, palette, numEntries);
        break;
    }
    case 32: {
        RwUInt8 *line = image->cpPixels;
        RwInt32  width = image->width;
        RwInt32  height = image->height;
        RwInt32  y;

        if (!line) {
            RWERROR((E_RW_NULLP));
            return NULL;
        }
        for (y = 0; y < height; y++) {
            _rwImageGammaCorrectArrayOfRGBA((RwRGBA *)line, (RwRGBA *)line, width);
            line += image->stride;
        }
        break;
    }
    default:
        RWERROR((E_RW_STREAMACCESSDENIED));
        return NULL;
    }
    image->flags |= rwIMAGEGAMMACORRECTED;
    return image;
}

// FUNCTION: 0x001DFA20
RwBool RwImageSetGamma(RwReal gammaValue)
{
    RwInt32 i;
    RwReal  invGamma = 1.0f / gammaValue;

    RWIMAGEGLOBAL(gammaVal) = gammaValue;
    RWIMAGEGLOBAL(gammaTable)[0] = 0;
    RWIMAGEGLOBAL(invGammaTable)[0] = 0;
    for (i = 1; i < 256; i++) {
        RwReal value = (RwReal)i * (1.0f / 255.0f);

        RWIMAGEGLOBAL(gammaTable)[i] = (RwUInt8)((RwReal)pow(value, invGamma) * 255.0f + 0.5f);
        RWIMAGEGLOBAL(invGammaTable)[i] = (RwUInt8)((RwReal)pow(value, gammaValue) * 255.0f + 0.5f);
    }
    return TRUE;
}

// FUNCTION: 0x001DFAD0
void *_rwImageOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    imageModule.globalsOffset = offset;
    RWIMAGEGLOBAL(imageFreeList) = RwFreeListCreateAndPreallocateSpace(imageTKList.sizeOfStruct, imageFreeListBlockSize, 4,
                                                                       imageFreeListPreallocBlocks, &imageFreeListStorage,
                                                                       rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
    if (!RWIMAGEGLOBAL(imageFreeList)) {
        return NULL;
    }
    RWIMAGEGLOBAL(imageFormatFreeList) = RwFreeListCreateAndPreallocateSpace(sizeof(rwImageFormat), imageFreeListBlockSize, 4,
                                                                             imageFormatFreeListPreallocBlocks,
                                                                             &imageFormatFreeListStorage,
                                                                             rwMEMHINTDUR_GLOBAL | rwID_IMAGEMODULE);
    if (!RWIMAGEGLOBAL(imageFormatFreeList)) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }
    RWIMAGEGLOBAL(imagePathSize) = rwIMAGEPATHSIZE;
    RWIMAGEGLOBAL(imagePath) = (RwChar *)RwMalloc(RWIMAGEGLOBAL(imagePathSize),
                                                  rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGEMODULE);
    if (!RWIMAGEGLOBAL(imagePath)) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }
    RWIMAGEGLOBAL(imagePath)[0] = '\0';
    imageModule.numInstances++;
    RwImageSetGamma(1.0f);
    RWIMAGEGLOBAL(imageFormats) = NULL;
    RWIMAGEGLOBAL(scratchMemSize) = rwIMAGESCRATCHSIZE;
    RWIMAGEGLOBAL(scratchMem) = RwMalloc(RWIMAGEGLOBAL(scratchMemSize),
                                         rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
    if (!RWIMAGEGLOBAL(scratchMem)) {
        RwFree(RWIMAGEGLOBAL(imagePath));
        RWIMAGEGLOBAL(imagePath) = NULL;
        RWIMAGEGLOBAL(imagePathSize) = 0;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }
    return instance;
}

// FUNCTION: 0x001DFC80
RwBool RwImageDestroy(RwImage *image)
{
    if (image->flags & rwIMAGEALLOCATED) {
        RwImageFreePixels(image);
    }
    _rwPluginRegistryDeInitObject(&imageTKList, image);
    RwFreeListFree(RWIMAGEGLOBAL(imageFreeList), image);
    return TRUE;
}

/* gives the image the alpha of the mask; an image with a palette becomes one of 32 bits first */
// FUNCTION: 0x001DFCD0
RwImage *RwImageApplyMask(RwImage *image, const RwImage *mask)
{
    if (image->width != mask->width || image->height != mask->height) {
        RWERROR((E_RW_IMAGESIZE));
        return NULL;
    }
    switch (image->depth) {
    case 4:
    case 8: {
        RwImage *tempImage = RwImageCreate(image->width, image->height, image->depth);

        if (!tempImage) {
            return NULL;
        }
        if (!RwImageAllocatePixels(tempImage)) {
            RwImageDestroy(tempImage);
            return NULL;
        }
        RwImageCopy(tempImage, image);
        if (image->flags & rwIMAGEALLOCATED) {
            RwImageFreePixels(image);
        }
        image->depth = 32;
        RwImageAllocatePixels(image);
        RwImageCopy(image, tempImage);
        RwImageFreePixels(tempImage);
        RwImageDestroy(tempImage);
    }
        /* fall through */
    case 32: {
        RwInt32        x, y;
        const RwUInt8 *maskLine = mask->cpPixels;
        const RwRGBA  *palette = mask->palette;
        RwUInt8       *line = image->cpPixels;

        for (y = 0; y < image->height; y++) {
            RwRGBA *pixel = (RwRGBA *)line;

            switch (mask->depth) {
            case 4:
            case 8: {
                const RwUInt8 *maskPixel = maskLine;

                for (x = 0; x < image->width; x++) {
                    pixel->alpha = palette[*maskPixel].alpha;
                    maskPixel++;
                    pixel++;
                }
                break;
            }
            case 32: {
                const RwRGBA *maskPixel = (const RwRGBA *)maskLine;

                for (x = 0; x < image->width; x++) {
                    pixel->alpha = maskPixel->alpha;
                    maskPixel++;
                    pixel++;
                }
                break;
            }
            }
            line += image->stride;
            maskLine += mask->stride;
        }
        break;
    }
    default:
        RWERROR((E_RW_INVIMAGEDEPTH));
        return NULL;
    }
    return image;
}

// FUNCTION: 0x001DFE90
RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskname)
{
    RwImage *image = RwImageRead(imageName);

    if (image) {
        if (maskname && *maskname) {
            RwImage *mask = RwImageRead(maskname);

            if (!mask) {
                RwImageDestroy(image);
                return NULL;
            }
            if (!RwImageMakeMask(mask)) {
                RwImageDestroy(image);
                RwImageDestroy(mask);
                return NULL;
            }
            if (!RwImageApplyMask(image, mask)) {
                RwImageDestroy(image);
                RwImageDestroy(mask);
                return NULL;
            }
            RwImageDestroy(mask);
        }
        return image;
    }
    return NULL;
}
