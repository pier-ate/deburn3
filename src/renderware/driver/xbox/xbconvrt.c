/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbconvrt.c: pixels as numbers and as colours, and whole images to rasters
 * and back.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include <string.h>

#include "renderware/xbdriver.h"
#include "renderware/palquant.h"

// GLOBAL: 0x0036CD88
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbconvrt.c#1 $";

/* the largest raster */
#define MAXRASTERSIZE 4096

#define rwRASTERFORMATPALETTE (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)
#define rwRasterFormatIsPalettized(raster) (((raster)->cFormat << 8) & rwRASTERFORMATPALETTE)

typedef RwUInt32 (*ColorToPixelFunction)(const RwRGBA *color);
typedef void (*PixelToColorFunction)(RwRGBA *color, RwUInt32 pixel);

/* the number of the highest bit, -1 for 0 */
// FUNCTION: 0x001E4770
RwInt32 _rwXbFindHighestBit(RwInt32 value)
{
    RwInt32 bit = -1;

    while (value) {
        value >>= 1;
        bit++;
    }
    return bit;
}

/* ---- colours to pixels -------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001E4790
static RwUInt32 colorToPixel555(const RwRGBA *color)
{
    return ((((color->red & 0xF8) << 5) | (color->green & 0xF8)) << 2) | (color->blue >> 3);
}

// FUNCTION: 0x001E47C0
static RwUInt32 colorToPixel565(const RwRGBA *color)
{
    return ((((color->red & 0xF8) << 5) | (color->green & 0xFC)) << 3) | (color->blue >> 3);
}

// FUNCTION: 0x001E47F0
static RwUInt32 colorToPixel1555(const RwRGBA *color)
{
    return ((((((color->alpha & 0x80) << 1) | (color->red & 0xF8)) << 5) | (color->green & 0xF8)) << 2) | (color->blue >> 3);
}

// FUNCTION: 0x001E4830
static RwUInt32 colorToPixel4444(const RwRGBA *color)
{
    RwUInt32 pixel = ((((color->alpha & 0xF0) << 4) | (color->red & 0xF0)) << 4) | (color->green & 0xF0);

    return pixel | (color->blue >> 4);
}

// FUNCTION: 0x001E4870
static RwUInt32 colorToPixel888(const RwRGBA *color)
{
    return ((((0xFFFFFF00 | color->red) << 8) | color->green) << 8) | color->blue;
}

// FUNCTION: 0x001E4890
static RwUInt32 colorToPixel8888(const RwRGBA *color)
{
    return ((((((RwUInt32)color->alpha << 8) | color->red) << 8) | color->green) << 8) | color->blue;
}

/* the brightness */
// FUNCTION: 0x001E48B0
static RwUInt32 colorToPixelLum8(const RwRGBA *color)
{
    return (color->red * 30 + color->green * 59 + color->blue * 11) / 100;
}

/* a colour in the format nIn */
// FUNCTION: 0x001E48E0
RwBool _rwXbRGBToPixel(void *pOut, void *pInOut, RwInt32 nIn)
{
    const RwRGBA *color = (const RwRGBA *)pInOut;
    RwUInt32      pixel;

    switch (nIn & rwRASTERFORMATPIXELFORMATMASK) {
        case rwRASTERFORMATDEFAULT:
            if (!_rwXbRGBToPixel(&pixel, pInOut, rwRASTERFORMAT8888)) {
                return FALSE;
            }
            break;
        case rwRASTERFORMAT1555:
            pixel = colorToPixel1555(color);
            break;
        case rwRASTERFORMAT565:
            pixel = colorToPixel565(color);
            break;
        case rwRASTERFORMAT4444:
            pixel = colorToPixel4444(color);
            break;
        case rwRASTERFORMATLUM8:
            pixel = colorToPixelLum8(color);
            break;
        case rwRASTERFORMAT555:
            pixel = colorToPixel555(color);
            break;
        case rwRASTERFORMAT888:
            pixel = colorToPixel888(color);
            break;
        case rwRASTERFORMAT8888:
            pixel = colorToPixel8888(color);
            break;
        default:
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
    }
    *(RwUInt32 *)pOut = pixel;
    return TRUE;
}

/* ---- pixels to colours -------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001E4AA0
static void pixel555ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->alpha = 0xFF;
    color->red = (RwUInt8)((pixel >> 7) & 0xF8);
    color->green = (RwUInt8)((pixel >> 2) & 0xF8);
    color->blue = (RwUInt8)(pixel << 3);
}

// FUNCTION: 0x001E4AD0
static void pixel565ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->alpha = 0xFF;
    color->red = (RwUInt8)((pixel >> 8) & 0xF8);
    color->green = (RwUInt8)((pixel >> 3) & 0xFC);
    color->blue = (RwUInt8)(pixel << 3);
}

// FUNCTION: 0x001E4B00
static void pixel1555ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->alpha = (RwUInt8)((pixel & 0x8000) ? 0xFF : 0);
    color->red = (RwUInt8)((pixel >> 7) & 0xF8);
    color->green = (RwUInt8)((pixel >> 2) & 0xF8);
    color->blue = (RwUInt8)(pixel << 3);
}

// FUNCTION: 0x001E4B40
static void pixel4444ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->alpha = (RwUInt8)((pixel >> 8) & 0xF0);
    color->red = (RwUInt8)((pixel >> 4) & 0xF0);
    color->green = (RwUInt8)(pixel & 0xF0);
    color->blue = (RwUInt8)(pixel << 4);
}

// FUNCTION: 0x001E4B70
static void pixel888ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->red = (RwUInt8)(pixel >> 16);
    color->green = (RwUInt8)(pixel >> 8);
    color->blue = (RwUInt8)pixel;
    color->alpha = 0xFF;
}

// FUNCTION: 0x001E4B90
static void pixel8888ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->alpha = (RwUInt8)(pixel >> 24);
    color->red = (RwUInt8)(pixel >> 16);
    color->green = (RwUInt8)(pixel >> 8);
    color->blue = (RwUInt8)pixel;
}

// FUNCTION: 0x001E4BC0
static void pixelLum8ToColor(RwRGBA *color, RwUInt32 pixel)
{
    color->alpha = 0xFF;
    color->red = (RwUInt8)pixel;
    color->green = (RwUInt8)pixel;
    color->blue = (RwUInt8)pixel;
}

/* the colour of a pixel in the format nIn */
// FUNCTION: 0x001E4BE0
RwBool _rwXbPixelToRGB(void *pOut, void *pInOut, RwInt32 nIn)
{
    if (nIn & rwRASTERFORMATPAL8) {
        *(RwUInt32 *)pOut = *(const RwUInt32 *)pInOut;
        return TRUE;
    }

    switch (nIn & rwRASTERFORMATPIXELFORMATMASK) {
        case rwRASTERFORMATDEFAULT:
            if (!_rwXbPixelToRGB(pOut, pInOut, rwRASTERFORMAT8888)) {
                return FALSE;
            }
            break;
        case rwRASTERFORMAT1555:
            pixel1555ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        case rwRASTERFORMAT565:
            pixel565ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        case rwRASTERFORMAT4444:
            pixel4444ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        case rwRASTERFORMATLUM8:
            pixelLum8ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        case rwRASTERFORMAT555:
            pixel555ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        case rwRASTERFORMAT888:
            pixel888ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        case rwRASTERFORMAT8888:
            pixel8888ToColor((RwRGBA *)pOut, *(const RwUInt32 *)pInOut);
            break;
        default:
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
    }
    return TRUE;
}

/* ---- rasters to images -------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001E4D70
static PixelToColorFunction findPixelToColor(RwInt32 format)
{
    PixelToColorFunction function = NULL;

    switch (format & rwRASTERFORMATPIXELFORMATMASK) {
        case rwRASTERFORMAT1555:
            function = pixel1555ToColor;
            break;
        case rwRASTERFORMAT565:
            function = pixel565ToColor;
            break;
        case rwRASTERFORMAT4444:
            function = pixel4444ToColor;
            break;
        case rwRASTERFORMATLUM8:
            function = pixelLum8ToColor;
            break;
        case rwRASTERFORMAT555:
            function = pixel555ToColor;
            break;
        case rwRASTERFORMAT8888:
        case rwRASTERFORMAT32:
            function = pixel8888ToColor;
            break;
        case rwRASTERFORMAT888:
            function = pixel888ToColor;
            break;
        default:
            RWERROR((E_RW_INVRASTERFORMAT));
            break;
    }
    return function;
}

/* a locked raster to an image of 32 bits */
// FUNCTION: 0x001E4E30
static void rasterToImage32(RwImage *image, const RwRaster *raster)
{
    RwInt32 x, y;

    switch (raster->depth) {
        case 4:
        case 8: {
            RwInt32 format = raster->cFormat << 8;

            if (format & rwRASTERFORMATPALETTE) {
                const RwUInt32 *palette = (const RwUInt32 *)raster->palette;

                for (y = 0; y < raster->height; y++) {
                    const RwUInt8 *source = raster->cpPixels + raster->stride * y;
                    RwRGBA *dest = (RwRGBA *)(image->cpPixels + image->stride * y);

                    for (x = 0; x < raster->width; x++) {
                        pixel8888ToColor(dest, palette[*source]);
                        dest++;
                        source++;
                    }
                }
            } else if (format & rwRASTERFORMATLUM8) {
                for (y = 0; y < raster->height; y++) {
                    const RwUInt8 *source = raster->cpPixels + raster->stride * y;
                    RwRGBA *dest = (RwRGBA *)(image->cpPixels + image->stride * y);

                    for (x = 0; x < raster->width; x++) {
                        RwUInt8 brightness = *source;

                        dest->alpha = 0xFF;
                        dest->red = dest->green = dest->blue = brightness;
                        dest++;
                        source++;
                    }
                }
            }
            break;
        }

        case 16: {
            PixelToColorFunction convert = findPixelToColor(raster->cFormat << 8);

            for (y = 0; y < raster->height; y++) {
                const RwUInt16 *source = (const RwUInt16 *)(raster->cpPixels + raster->stride * y);
                RwRGBA *dest = (RwRGBA *)(image->cpPixels + image->stride * y);

                for (x = 0; x < raster->width; x++) {
                    convert(dest, *source);
                    dest++;
                    source++;
                }
            }
            break;
        }

        case 24:
        case 32: {
            PixelToColorFunction convert = findPixelToColor(raster->cFormat << 8);

            for (y = 0; y < raster->height; y++) {
                const RwUInt32 *source = (const RwUInt32 *)(raster->cpPixels + raster->stride * y);
                RwRGBA *dest = (RwRGBA *)(image->cpPixels + image->stride * y);

                for (x = 0; x < raster->width; x++) {
                    convert(dest, *source);
                    dest++;
                    source++;
                }
            }
            break;
        }

        default:
            RWERROR((E_RW_INVRASTERDEPTH));
            break;
    }
}

/* a locked raster of 8 bits to an image of 8 bits */
// FUNCTION: 0x001E5080
static void rasterToImage8(RwImage *image, const RwRaster *raster)
{
    RwInt32 i;

    switch (raster->depth) {
        case 8:
            if (image->stride == raster->stride && raster->width == raster->stride) {
                memcpy(image->cpPixels, raster->cpPixels, raster->height * raster->width);
            } else {
                RwInt32 y;

                for (y = 0; y < raster->height; y++) {
                    memcpy(image->cpPixels + image->stride * y, raster->cpPixels + raster->stride * y, raster->width);
                }
            }

            if (raster->palette != NULL) {
                for (i = 0; i < 256; i++) {
                    image->palette[i].red = ((const RwXbColor *)raster->palette)[i].red;
                    image->palette[i].green = ((const RwXbColor *)raster->palette)[i].green;
                    image->palette[i].blue = ((const RwXbColor *)raster->palette)[i].blue;
                    image->palette[i].alpha = ((const RwXbColor *)raster->palette)[i].alpha;
                }
            } else {
                for (i = 0; i < 256; i++) {
                    image->palette[i].red = (RwUInt8)i;
                    image->palette[i].green = (RwUInt8)i;
                    image->palette[i].blue = (RwUInt8)i;
                    image->palette[i].alpha = 0xFF;
                }
            }
            break;

        case 16:
        case 24:
        case 32:
            RWERROR((2, "Conversion from non palettised rasters to 8bit images is not supported"));
            break;

        default:
            RWERROR((E_RW_INVRASTERDEPTH));
            break;
    }
}

/* the pixels of the raster pInOut in the image pOut */
// FUNCTION: 0x001E52C0
RwBool _rwXbImageGetFromRaster(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwImage  *image = (RwImage *)pOut;
    RwRaster *raster = (RwRaster *)pInOut;
    RwBool    lockedHere = FALSE;
    RwBool    paletteLockedHere = FALSE;

    if (RWXBRASTEREXT(raster->parent)->compressed) {
        RWERROR((2, "Conversion from compressed rasters is not supported."));
        return FALSE;
    }

    if (!(raster->privateFlags & rwRASTERPIXELLOCKEDREAD)) {
        RwRasterLock(raster, 0, rwRASTERLOCKREAD);
        lockedHere = TRUE;
    }
    if (rwRasterFormatIsPalettized(raster) && !(raster->privateFlags & rwRASTERPALETTELOCKEDREAD)) {
        RwRasterLockPalette(raster, rwRASTERLOCKREAD);
        paletteLockedHere = TRUE;
    }

    if (image->depth == 32) {
        rasterToImage32(image, raster);
    } else if (image->depth == 8) {
        rasterToImage8(image, raster);
    } else {
        RWERROR((2, "Conversion from rasters to 4bit images is not supported"));
    }

    if (paletteLockedHere == TRUE) {
        RwRasterUnlockPalette(raster);
    }
    if (lockedHere == TRUE) {
        RwRasterUnlock(raster);
    }
    return TRUE;
}

/* ---- images to rasters -------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001E53C0
static ColorToPixelFunction findColorToPixel(RwInt32 format)
{
    ColorToPixelFunction function = NULL;

    switch (format & rwRASTERFORMATPIXELFORMATMASK) {
        case rwRASTERFORMAT4444:
            function = colorToPixel4444;
            break;
        case rwRASTERFORMAT565:
            function = colorToPixel565;
            break;
        case rwRASTERFORMAT1555:
            function = colorToPixel1555;
            break;
        case rwRASTERFORMATLUM8:
            function = colorToPixelLum8;
            break;
        case rwRASTERFORMAT555:
            function = colorToPixel555;
            break;
        case rwRASTERFORMAT888:
            function = colorToPixel888;
            break;
        case rwRASTERFORMAT8888:
            function = colorToPixel8888;
            break;
        default:
            RWERROR((E_RW_INVRASTERFORMAT));
            break;
    }
    return function;
}

/* an image of 4 or 8 bits with the best palette for this one */
// FUNCTION: 0x001E5470
RwImage *_rwXbImageQuantize(RwImage *image, RwInt32 depth)
{
    RwImage   *result = RwImageCreate(image->width, image->height, depth);
    rwPalQuant palQuant;

    if (result == NULL) {
        return NULL;
    }
    RwImageAllocatePixels(result);
    if (!RwPalQuantInit(&palQuant)) {
        return NULL;
    }
    RwPalQuantAddImage(&palQuant, image, 1.0f);
    RwPalQuantResolvePalette(result->palette, 1 << depth, &palQuant);
    RwPalQuantMatchImage(result->cpPixels, result->stride, result->depth, FALSE, &palQuant, image);
    RwPalQuantTerm(&palQuant);
    return result;
}

/* bytes as they are */
// FUNCTION: 0x001E5520
static void imageToRasterCopy(RwRaster *raster, const RwImage *image)
{
    RwInt32 x, y;

    for (y = 0; y < raster->height; y++) {
        const RwUInt8 *source = image->cpPixels + image->stride * y;
        RwUInt8 *dest = raster->cpPixels + raster->stride * y;

        for (x = 0; x < raster->width; x++) {
            *dest = *source;
            source++;
            dest++;
        }
    }
}

/* to a locked raster with a palette; an image without one gets it first */
// FUNCTION: 0x001E5570
static void imageToRasterPalette(RwRaster *raster, RwImage *image)
{
    if (image->depth != 4 && image->depth != 8) {
        RwImage *quantized = _rwXbImageQuantize(image, raster->depth);

        if (quantized != NULL) {
            imageToRasterPalette(raster, quantized);
            RwImageDestroy(quantized);
        }
    } else {
        RwXbRasterExt *ext = RWXBRASTEREXT(raster->parent);
        RwInt32 x, y;

        for (y = 0; y < raster->height; y++) {
            const RwUInt8 *source = image->cpPixels + image->stride * y;
            RwUInt8 *dest = raster->cpPixels + raster->stride * y;

            for (x = 0; x < raster->width; x++) {
                *dest = *source;
                source++;
                dest++;
            }
        }
        if (ext->lockedLevel == 0) {
            RwUInt32     *dest = (RwUInt32 *)raster->palette;
            const RwRGBA *source = image->palette;
            RwInt32 i;

            for (i = 0; i < (1 << image->depth); i++) {
                *dest = colorToPixel8888(source);
                dest++;
                source++;
            }
        }
    }
}

// FUNCTION: 0x001E5670
static void imageToRaster16(RwRaster *raster, const RwImage *image)
{
    ColorToPixelFunction convert = findColorToPixel(raster->cFormat << 8);
    RwInt32 x, y;

    switch (image->depth) {
        case 32:
            for (y = 0; y < raster->height; y++) {
                const RwRGBA *source = (const RwRGBA *)(image->cpPixels + image->stride * y);
                RwUInt16 *dest = (RwUInt16 *)(raster->cpPixels + raster->stride * y);

                for (x = 0; x < raster->width; x++) {
                    *dest = (RwUInt16)convert(source);
                    dest++;
                    source++;
                }
            }
            break;

        case 4:
        case 8:
            for (y = 0; y < raster->height; y++) {
                const RwUInt8 *source = image->cpPixels + image->stride * y;
                RwUInt16 *dest = (RwUInt16 *)(raster->cpPixels + raster->stride * y);

                for (x = 0; x < raster->width; x++) {
                    *dest = (RwUInt16)convert(&image->palette[*source]);
                    dest++;
                    source++;
                }
            }
            break;
    }
}

// FUNCTION: 0x001E5770
static void imageToRaster32(RwRaster *raster, const RwImage *image)
{
    ColorToPixelFunction convert = findColorToPixel(raster->cFormat << 8);
    RwInt32 x, y;

    switch (image->depth) {
        case 32:
            for (y = 0; y < raster->height; y++) {
                const RwRGBA *source = (const RwRGBA *)(image->cpPixels + image->stride * y);
                RwUInt32 *dest = (RwUInt32 *)(raster->cpPixels + raster->stride * y);

                for (x = 0; x < raster->width; x++) {
                    *dest = convert(source);
                    source++;
                    dest++;
                }
            }
            break;

        case 4:
        case 8:
            for (y = 0; y < raster->height; y++) {
                const RwUInt8 *source = image->cpPixels + image->stride * y;
                RwUInt32 *dest = (RwUInt32 *)(raster->cpPixels + raster->stride * y);

                for (x = 0; x < raster->width; x++) {
                    *dest = convert(&image->palette[source[x]]);
                    dest++;
                }
            }
            break;
    }
}

/* the pixels of the image pInOut in the raster pOut */
// FUNCTION: 0x001E5870
RwBool _rwXbRasterSetFromImage(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pOut;
    RwImage  *image = (RwImage *)pInOut;
    RwBool    alreadyLocked = FALSE;
    RwBool    paletteAlreadyLocked = FALSE;
    RwInt32   format;

    if (RWXBRASTEREXT(raster->parent)->compressed) {
        RWERROR((2, "Conversion to compressed rasters is not supported."));
        return FALSE;
    }

    format = raster->cFormat << 8;
    if (raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) {
        alreadyLocked = TRUE;
    } else if (!RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH)) {
        return FALSE;
    }
    if (format & rwRASTERFORMATPALETTE) {
        if (raster->privateFlags & rwRASTERPALETTELOCKEDWRITE) {
            paletteAlreadyLocked = TRUE;
        } else if (!RwRasterLockPalette(raster, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH)) {
            return FALSE;
        }
    }

    switch (raster->depth) {
        case 4:
        case 8:
            if (format & rwRASTERFORMATPALETTE) {
                imageToRasterPalette(raster, image);
            } else if (format & rwRASTERFORMATLUM8) {
                imageToRasterCopy(raster, image);
            }
            break;
        case 16:
            imageToRaster16(raster, image);
            break;
        case 24:
        case 32:
            imageToRaster32(raster, image);
            break;
        default:
            RWERROR((E_RW_INVRASTERDEPTH));
            break;
    }

    if ((format & rwRASTERFORMATPALETTE) && !paletteAlreadyLocked) {
        RwRasterUnlockPalette(raster);
    }
    if (!alreadyLocked) {
        RwRasterUnlock(raster);
    }
    return TRUE;
}

/* ---- which raster for an image ------------------------------------------------------------------------------------ */

/* with alpha only if a pixel is not opaque */
// FUNCTION: 0x001E59F0
static RwUInt32 findImageFormat(const RwImage *image)
{
    RwInt32 depth = image->depth;
    RwInt32 x, y;

    if (depth != 4 && depth != 8) {
        RwInt32 width = image->width;
        RwInt32 height = image->height;
        const RwUInt8 *row = image->cpPixels;

        for (y = 0; y < height; y++) {
            const RwRGBA *pixel = (const RwRGBA *)row;

            for (x = 0; x < width; x++) {
                if (pixel->alpha != 0xFF) {
                    return rwRASTERFORMAT8888;
                }
                pixel++;
            }
            row += image->stride;
        }
        return rwRASTERFORMAT888;
    } else {
        RwInt32 width = image->width;
        const RwUInt8 *row = image->cpPixels;
        const RwRGBA  *palette = image->palette;

        for (y = 0; y < image->height; y++) {
            const RwUInt8 *pixel = row;
            RwInt32 stride;
            RwInt32 x;                      /* one of its own: the outer x would become a part of the address */

            for (x = 0; x < width; x++) {
                RwInt32 index = *pixel;

                if (palette[index].alpha != 0xFF) {
                    return (depth == 4) ? rwRASTERFORMATPAL4 | rwRASTERFORMAT8888 : rwRASTERFORMATPAL8 | rwRASTERFORMAT8888;
                }
                pixel++;
            }
            stride = image->stride;
            row += stride;
        }
        return (depth == 4) ? rwRASTERFORMATPAL4 | rwRASTERFORMAT888 : rwRASTERFORMATPAL8 | rwRASTERFORMAT888;
    }
}

/* Size and format of a raster of the type in nIn for the image pInOut, in the raster pOut. A texture gets the image's pixel format and
   the two mipmap flags of nIn (0x90 of rwRASTERFORMAT* >> 8). A normal raster gets the image's format joined by OR with everything
   but the mipmap flags of nIn (0x6F), so a format asked for in nIn mixes with the image's. */
// FUNCTION: 0x001E5AE0
RwBool _rwXbImageFindRasterFormat(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwRaster *raster = (RwRaster *)pOut;
    const RwImage *image = (const RwImage *)pInOut;

    raster->width = image->width;
    raster->height = image->height;
    raster->depth = 0;
    if (!_rwXbRasterSetFormat(raster, nIn)) {
        return FALSE;
    }

    switch (raster->cType) {
        case rwRASTERTYPENORMAL:
            raster->width = (raster->width > MAXRASTERSIZE) ? MAXRASTERSIZE : raster->width;
            raster->height = (raster->height > MAXRASTERSIZE) ? MAXRASTERSIZE : raster->height;
            raster->cFormat = (RwUInt8)((findImageFormat(image) >> 8) | (((RwUInt32)nIn >> 8) & 0x6F));
            return TRUE;

        case rwRASTERTYPEZBUFFER:
        case rwRASTERTYPECAMERA:
            return TRUE;

        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            /* powers of two */
            raster->width = (raster->width > MAXRASTERSIZE) ? MAXRASTERSIZE : raster->width;
            raster->height = (raster->height > MAXRASTERSIZE) ? MAXRASTERSIZE : raster->height;
            raster->width = 1 << _rwXbFindHighestBit(raster->width);
            raster->height = 1 << _rwXbFindHighestBit(raster->height);
            raster->cFormat = (RwUInt8)((findImageFormat(image) >> 8) | (((RwUInt32)nIn >> 8) & 0x90));
            return TRUE;

        default:
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
    }
}
