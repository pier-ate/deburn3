/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/baresamp.c: images of 32 bits in another size: every pixel becomes the average of
 * the area it covers in the source. Coordinates are 16.16 fixed point numbers.
 */
#include "renderware/rwmath.h"
#include "renderware/rwmodule.h"

// GLOBAL: 0x0036D09C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/baresamp.c#1 $";

#define FIXED_ONE        65536
#define FixedToReal(x)   ((1.0f / 65536.0f) * (RwReal)(x))
#define FixedToInt(x)    ((x) >> 16)

#define RwRGBARealFromRwRGBAMacro(o, i)                 \
    do {                                                \
        (o)->red = (RwReal)(i)->red * (1.0f / 255.0f);  \
        (o)->green = (RwReal)(i)->green * (1.0f / 255.0f); \
        (o)->blue = (RwReal)(i)->blue * (1.0f / 255.0f); \
        (o)->alpha = (RwReal)(i)->alpha * (1.0f / 255.0f); \
    } while (0)

#define RwRGBARealScaleMacro(o, a, scale)               \
    do {                                                \
        (o)->red = (a)->red * (scale);                  \
        (o)->green = (a)->green * (scale);              \
        (o)->blue = (a)->blue * (scale);                \
        (o)->alpha = (a)->alpha * (scale);              \
    } while (0)

#define RwRGBARealAddMacro(o, a, b)                     \
    do {                                                \
        (o)->red = (a)->red + (b)->red;                 \
        (o)->green = (a)->green + (b)->green;           \
        (o)->blue = (a)->blue + (b)->blue;              \
        (o)->alpha = (a)->alpha + (b)->alpha;           \
    } while (0)

/* the average of row y from x0 to x1 */
// FUNCTION: 0x001E7B20
// NONMATCHING: 109 rows, 669 bytes for 648: the constant 1/255 is loaded in front of the branch (the game: once in each arm). Tried: 17,661
// variants, which gave only 12 different codes, 90 rows at best (tools/rwbatch.py, rw2a)
static void ImageResampleGetSpan(const RwImage *image, RwInt32 x0, RwInt32 x1, RwInt32 y, RwRGBAReal *average)
{
    RwReal         length = FixedToReal(x1 - x0);
    const RwRGBA  *pixel = (const RwRGBA *)(image->cpPixels + FixedToInt(y) * image->stride) + FixedToInt(x0);
    RwRGBAReal     color;
    RwReal         scale;

    if (FixedToInt(x0) == FixedToInt(x1)) {
        RwRGBARealFromRwRGBAMacro(average, pixel);
        RwRGBARealScaleMacro(average, average, length);
    } else {
        /* the first pixel from x0 on, whole pixels, the last one up to x1 */
        RwInt32 x = (FixedToInt(x0) + 1) << 16;

        RwRGBARealFromRwRGBAMacro(average, pixel);
        scale = FixedToReal(x - x0);
        RwRGBARealScaleMacro(average, average, scale);
        pixel++;

        while (FixedToInt(x) != FixedToInt(x1)) {
            RwRGBARealFromRwRGBAMacro(&color, pixel);
            RwRGBARealAddMacro(average, average, &color);
            x += FIXED_ONE;
            pixel++;
        }

        RwRGBARealFromRwRGBAMacro(&color, pixel);
        scale = FixedToReal(x1 - x);
        RwRGBARealScaleMacro(&color, &color, scale);
        RwRGBARealAddMacro(average, average, &color);
    }

    scale = 1.0f / length;
    RwRGBARealScaleMacro(average, average, scale);
}

/* the average of the area from (x0, y0) to (x1, y1): the same over the rows */
// FUNCTION: 0x001E7DB0
// NONMATCHING: 48 rows, 579 bytes for 578: the game keeps two copies of length on the stack. The 5,000 variants tried had a stand-in for
// ImageResampleGetSpan and gave 3 different codes, all worse (rw2a)
static void ImageResampleGetAvgPixel(const RwImage *image, RwInt32 x0, RwInt32 x1, RwInt32 y0, RwInt32 y1, RwRGBAReal *average)
{
    RwRGBAReal color;
    RwReal     length = FixedToReal(y1 - y0);
    RwReal     scale;

    if (FixedToInt(y0) == FixedToInt(y1)) {
        ImageResampleGetSpan(image, x0, x1, y0, average);
        RwRGBARealScaleMacro(average, average, length);
    } else {
        RwInt32 y = (FixedToInt(y0) + 1) << 16;

        ImageResampleGetSpan(image, x0, x1, y0, average);
        scale = FixedToReal(y - y0);
        RwRGBARealScaleMacro(average, average, scale);

        while (FixedToInt(y) != FixedToInt(y1)) {
            ImageResampleGetSpan(image, x0, x1, y, &color);
            RwRGBARealAddMacro(average, average, &color);
            y += FIXED_ONE;
        }

        ImageResampleGetSpan(image, x0, x1, y, &color);
        scale = FixedToReal(y1 - y);
        RwRGBARealScaleMacro(&color, &color, scale);
        RwRGBARealAddMacro(average, average, &color);
    }

    scale = 1.0f / length;
    RwRGBARealScaleMacro(average, average, scale);
}

#define RwRGBAFromRwRGBARealMacro(o, i)                 \
    do {                                                \
        RwUInt32 _quantize; /* unsigned: that is _ftol2, not cvttss2si */ \
                                                        \
        _quantize = (RwUInt32)((i)->red * 255.0f + 0.5f); \
        (o)->red = (RwUInt8)_quantize;                  \
        _quantize = (RwUInt32)((i)->green * 255.0f + 0.5f); \
        (o)->green = (RwUInt8)_quantize;                \
        _quantize = (RwUInt32)((i)->blue * 255.0f + 0.5f); \
        (o)->blue = (RwUInt8)_quantize;                 \
        _quantize = (RwUInt32)((i)->alpha * 255.0f + 0.5f); \
        (o)->alpha = (RwUInt8)_quantize;                \
    } while (0)

// FUNCTION: 0x001E8000
// NONMATCHING: 46 rows, 354 bytes for 352: ECX and EDX exchanged and other stack slots. Tried: yEnd in a local and the steps at the end of
// the loops' bodies (63 rows) (rw2a)
RwImage *RwImageResample(RwImage *dstImage, const RwImage *srcImage)
{
    RwInt32 dstWidth = dstImage->width;
    RwInt32 dstHeight = dstImage->height;
    RwInt32 srcWidth = srcImage->width;
    RwInt32 srcHeight = srcImage->height;
    RwInt32 stepX, stepY;
    RwInt32 row, y;

    dstImage->flags |= srcImage->flags & rwIMAGEGAMMACORRECTED;

    stepX = (RwInt32)(((RwReal)srcWidth / (RwReal)dstWidth) * 65536.0f);
    stepY = (RwInt32)(((RwReal)srcHeight / (RwReal)dstHeight) * 65536.0f);

    for (row = 0, y = 0; row < dstHeight; row++, y += stepY) {
        RwRGBA *pixel = (RwRGBA *)(dstImage->cpPixels + dstImage->stride * row);
        RwInt32 column, x;

        for (column = 0, x = 0; column < dstWidth; column++, x += stepX) {
            RwRGBAReal average;

            ImageResampleGetAvgPixel(srcImage, x, x + stepX - 1, y, y + stepY - 1, &average);
            RwRGBAFromRwRGBARealMacro(pixel, &average);
            pixel++;
        }
    }

    return dstImage;
}

// FUNCTION: 0x001E8160
RwImage *RwImageCreateResample(const RwImage *srcImage, RwInt32 width, RwInt32 height)
{
    RwImage *dstImage = RwImageCreate(width, height, 32);

    if (!dstImage) {
        return NULL;
    }
    if (!RwImageAllocatePixels(dstImage)) {
        RwImageDestroy(dstImage);
        return NULL;
    }

    if (srcImage->depth != 32) {
        RwImage *image32 = RwImageCreate(srcImage->width, srcImage->height, 32);

        if (!image32) {
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
        if (!RwImageAllocatePixels(image32)) {
            RwImageDestroy(image32);
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
        RwImageCopy(image32, srcImage);
        if (!RwImageResample(dstImage, image32)) {
            RwImageFreePixels(image32);
            RwImageDestroy(image32);
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
        RwImageFreePixels(image32);
        RwImageDestroy(image32);
    } else {
        if (!RwImageResample(dstImage, srcImage)) {
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
    }

    return dstImage;
}
