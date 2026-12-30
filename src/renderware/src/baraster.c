/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/baraster.c: rasters. The device does the work through its standard functions.
 */
#include "renderware/rwcore.h"
#include <string.h>

// GLOBAL: 0x0036C818
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/baraster.c#1 $";

#define rwRASTERPALETTELOCKED 0x18              /* privateFlags: palette locked for reading, for writing */
#define rwRASTERFORMATMIPMAP  0x8000
#define RASTERFORMAT(raster)  ((raster)->cFormat << 8)

#define RASTERSTACKSIZE 10

typedef struct rwRasterGlobals {
    RwRaster   *rsStack[RASTERSTACKSIZE];       /* +0x00, the context stack: its bottom is the default raster. The game never pushes one */
    RwInt32     rsStackDepth;                   /* +0x28 */
    RwRaster    dOpenRaster;                    /* +0x2C, the default raster */
    RwFreeList *rasterFreeList;                 /* +0x60 */
} rwRasterGlobals;                              /* 0x64 */

// GLOBAL: 0x003C0B08
RwPluginRegistry rasterTKList = {sizeof(RwRaster), sizeof(RwRaster), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0B20
static RwInt32 rasterFreeListBlockSize = 128;
// GLOBAL: 0x003C0B24
static RwInt32 rasterFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041AB5C
static RwModuleInfo rasterModule;
// GLOBAL: 0x0041AB64
static RwFreeList rasterFreeListStorage;

#define RWRASTERGLOBAL(variable) (RWPLUGINOFFSET(rwRasterGlobals, RwEngineInstance, rasterModule.globalsOffset)->variable)

// FUNCTION: 0x001DE6D0
RwRaster *RwRasterUnlock(RwRaster *raster)
{
    RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERUNLOCK])(NULL, raster, 0);
    return raster;
}

// FUNCTION: 0x001DE6F0
RwRaster *RwRasterUnlockPalette(RwRaster *raster)
{
    RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERUNLOCKPALETTE])(NULL, raster, 0);
    raster->privateFlags &= ~rwRASTERPALETTELOCKED;
    return raster;
}

// FUNCTION: 0x001DE710
RwBool RwRasterDestroy(RwRaster *raster)
{
    _rwPluginRegistryDeInitObject(&rasterTKList, raster);
    RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERDESTROY])(NULL, raster, 0);
    RwFreeListFree(RWRASTERGLOBAL(rasterFreeList), raster);
    return TRUE;
}

// FUNCTION: 0x001DE750
RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&rasterTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001DE780
RwUInt8 *RwRasterLockPalette(RwRaster *raster, RwInt32 lockMode)
{
    RwUInt8 *palette;

    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERLOCKPALETTE])(&palette, raster, lockMode)) {
        return palette;
    }
    return NULL;
}

// FUNCTION: 0x001DE7B0
RwInt32 RwRasterGetNumLevels(RwRaster *raster)
{
    RwStandardFunc fpRasterGetMipLevels;
    RwInt32 numLevels;

    if (!(RASTERFORMAT(raster) & rwRASTERFORMATMIPMAP)) {
        return 1;
    }
    fpRasterGetMipLevels = RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERGETMIPLEVELS]);
    if (fpRasterGetMipLevels(&numLevels, raster, 0)) {
        return numLevels;
    }
    return -1;
}

// FUNCTION: 0x001DE7E0
RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags)
{
    RwStandardFunc fpShowRaster = RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERSHOWRASTER]);

    _rwResourcesPurge();                        /* a frame ends here: the arena's entries grow older */
    if (fpShowRaster(raster, dev, flags)) {
        return raster;
    }
    return NULL;
}

// FUNCTION: 0x001DE810
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect)
{
    if (!(subRaster->cFlags & rwRASTERDONTALLOCATE)) {
        return NULL;                            /* it has pixels of its own */
    }
    subRaster->width = rect->w;
    subRaster->height = rect->h;
    subRaster->nOffsetX = (RwInt16)(raster->nOffsetX + rect->x);
    subRaster->nOffsetY = (RwInt16)(raster->nOffsetY + rect->y);
    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERSUBRASTER])(subRaster, raster, 0)) {
        subRaster->parent = raster->parent;
        return subRaster;
    }
    return NULL;
}

// FUNCTION: 0x001DE870
RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags)
{
    RwRaster *raster = (RwRaster *)RwFreeListAlloc(RWRASTERGLOBAL(rasterFreeList), rwMEMHINTDUR_EVENT | rwID_RASTERMODULE);

    if (raster) {
        RwStandardFunc fpRasterCreate = RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERCREATE]);

        raster->privateFlags = 0;
        raster->cFlags = 0;
        raster->width = width;
        raster->height = height;
        raster->nOffsetX = 0;
        raster->nOffsetY = 0;
        raster->depth = depth;
        raster->parent = raster;
        raster->cpPixels = NULL;
        raster->palette = NULL;
        if (!fpRasterCreate(NULL, raster, flags)) {
            RwFreeListFree(RWRASTERGLOBAL(rasterFreeList), raster);
            return NULL;
        }
        _rwPluginRegistryInitObject(&rasterTKList, raster);
        return raster;
    }
    return NULL;
}

// FUNCTION: 0x001DE900
RwUInt8 *RwRasterLock(RwRaster *raster, RwUInt8 level, RwInt32 lockMode)
{
    RwUInt8 *pixels;

    if (RWSRCGLOBAL(stdFunc[rwSTANDARDRASTERLOCK])(&pixels, raster, lockMode + (level << 8))) {
        return pixels;
    }
    return NULL;
}

// FUNCTION: 0x001DE930
void *_rwRasterClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWRASTERGLOBAL(rasterFreeList)) {
        RwFreeListDestroy(RWRASTERGLOBAL(rasterFreeList));
        RWRASTERGLOBAL(rasterFreeList) = NULL;
    }
    rasterModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001DE970
void *_rwRasterOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    rasterModule.globalsOffset = offset;

    memset(&RWRASTERGLOBAL(dOpenRaster), 0, sizeof(RwRaster));
    RWRASTERGLOBAL(dOpenRaster).width = 0;
    RWRASTERGLOBAL(dOpenRaster).height = 0;
    RWRASTERGLOBAL(dOpenRaster).depth = 0;
    RWRASTERGLOBAL(dOpenRaster).cFlags = rwRASTERDONTALLOCATE;
    RWRASTERGLOBAL(dOpenRaster).cpPixels = NULL;
    RWRASTERGLOBAL(dOpenRaster).palette = NULL;
    RWRASTERGLOBAL(dOpenRaster).cType = rwRASTERTYPENORMAL;
    RWRASTERGLOBAL(rsStackDepth) = 0;
    RWRASTERGLOBAL(rsStack[0]) = &RWRASTERGLOBAL(dOpenRaster);

    RWRASTERGLOBAL(rasterFreeList) =
        RwFreeListCreateAndPreallocateSpace(rasterTKList.sizeOfStruct, rasterFreeListBlockSize, 4, rasterFreeListPreallocBlocks,
                                            &rasterFreeListStorage, rwMEMHINTDUR_GLOBAL | rwID_RASTERMODULE);
    if (!RWRASTERGLOBAL(rasterFreeList)) {
        return NULL;
    }
    rasterModule.numInstances++;
    return instance;
}
