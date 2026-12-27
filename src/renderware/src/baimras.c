/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/baimras.c: conversion between images and rasters, done by the device.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036C8E0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/baimras.c#1 $";

#define rwRASTERGAMMACORRECTED 0x01     /* RwRaster.privateFlags */
#define rwIMAGEGAMMACORRECTED  0x02     /* RwImage.flags */

// FUNCTION: 0x001DEF70
RwImage *RwImageSetFromRaster(RwImage *image, RwRaster *raster)
{
    if (RWSRCGLOBAL(stdFunc[rwSTANDARDIMAGEGETRASTER])(image, raster, 0)) {
        if (raster->privateFlags & rwRASTERGAMMACORRECTED) {
            image->flags |= rwIMAGEGAMMACORRECTED;
        }
        return image;
    }
    return NULL;
}

// FUNCTION: 0x001DEFA0
RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image)
{
    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERSETIMAGE])(raster, image, 0)) {
        if (image->flags & rwIMAGEGAMMACORRECTED) {
            raster->privateFlags |= rwRASTERGAMMACORRECTED;
        }
        return raster;
    }
    return NULL;
}

// FUNCTION: 0x001DEFD0
RwImage *RwImageFindRasterFormat(RwImage *ipImage, RwInt32 nRasterType, RwInt32 *npWidth, RwInt32 *npHeight, RwInt32 *npDepth,
                                 RwInt32 *npFormat)
{
    RwRaster rasOut;

    if (!RWSRCGLOBAL(stdFunc[rwSTANDARDIMAGEFINDRASTERFORMAT])(&rasOut, ipImage, nRasterType)) {
        return NULL;
    }
    *npFormat = (rasOut.cFormat << 8) | rasOut.cType;
    *npWidth = rasOut.width;
    *npHeight = rasOut.height;
    *npDepth = rasOut.depth;
    return ipImage;
}
