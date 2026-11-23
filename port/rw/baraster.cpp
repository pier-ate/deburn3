// PC port: RenderWare src/baraster.c -- rasters: the raster module (context stack, free list), RwRasterCreate and
// raster plugins. The device's standard functions do the format-specific work.
#include "rwport.h"

// rasterTKList (RW 0x003C0B08, initial {0x34, 0x34}) is declared in rwport.h: Xbox-addressed, filled from the XBE.

struct RwRasterGlobals {                    // 0x64
    RwRasterFull *rasterStack[10];          // +0x00 RwRasterPushContext stack
    RwInt32 rasterSP;                       // +0x28
    RwRasterFull dummyRaster;               // +0x2C the bottom of the stack
    RwFreeList *rasterFreeList;             // +0x60
};
static_assert(sizeof(RwRasterGlobals) == 0x64, "RwRasterGlobals size");

extern RwModuleInfo rasterModule;          // RW 0x0041AB5C
extern RwFreeList s_rasterFreeListSpace;   // RW 0x0041AB64
// RwRasterSetFreeListCreateParams' values (.data): entries per block, blocks to preallocate
extern RwInt32 s_rasterFreeListBlockSize;  // RW 0x003C0B20
extern RwInt32 s_rasterFreeListPrealloc;   // RW 0x003C0B24

static RwRasterGlobals *Globals() { return RwEngineGlobal<RwRasterGlobals>(rasterModule.globalsOffset); }

// RW 0x001DE970 _rwRasterOpen
void *_rwRasterOpen(void *instance, RwInt32 offset, RwInt32)
{
    RwRasterGlobals *g = (RwRasterGlobals *)((RwUInt8 *)instance + offset);
    memset(&g->dummyRaster, 0, sizeof(g->dummyRaster));
    g->dummyRaster.cFlags = rwRASTERDONTALLOCATE;
    g->rasterSP = 0;
    rasterModule.globalsOffset = offset;
    g->rasterStack[0] = &g->dummyRaster;
    g->rasterFreeList = RwFreeListCreateAndPreallocateSpace(rasterTKList.sizeOfStruct, s_rasterFreeListBlockSize, 4,
                                                            s_rasterFreeListPrealloc,
                                                            &s_rasterFreeListSpace, rwMEMHINTDUR_GLOBAL | 0x407);
    if (!g->rasterFreeList)
        return 0;
    rasterModule.numInstances++;
    return instance;
}

// RW 0x001DE930 _rwRasterClose
void *_rwRasterClose(void *instance, RwInt32, RwInt32)
{
    RwRasterGlobals *g = Globals();
    if (g->rasterFreeList) {
        RwFreeListDestroy(g->rasterFreeList);
        g->rasterFreeList = 0;
    }
    rasterModule.numInstances--;
    return instance;
}

// RW 0x001DE750 RwRasterRegisterPlugin
extern "C" RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                          RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&rasterTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// RW 0x001DE710 RwRasterDestroy
extern "C" RwInt32 RwRasterDestroy(RwRaster *raster)
{
    _rwPluginRegistryDeInitObject(&rasterTKList, raster);
    RWSRCGLOBAL(stdFunc)[rwSTANDARDRASTERDESTROY](0, raster, 0);
    RwFreeListFree(Globals()->rasterFreeList, raster);
    return 1;
}

// RW 0x001DE810 RwRasterSubRaster: make subRaster (created with rwRASTERDONTALLOCATE) a window onto raster
extern "C" RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect)
{
    RwRasterFull *sub = (RwRasterFull *)subRaster, *r = (RwRasterFull *)raster;
    if (!(sub->cFlags & rwRASTERDONTALLOCATE))
        return 0;
    sub->width = rect->w;
    sub->height = rect->h;
    sub->nOffsetX = (RwInt16)(r->nOffsetX + rect->x);
    sub->nOffsetY = (RwInt16)(r->nOffsetY + rect->y);
    if (!RWSRCGLOBAL(stdFunc)[rwSTANDARDRASTERSUBRASTER](sub, r, 0))
        return 0;
    sub->parent = r->parent;
    return subRaster;
}

void _rwResourcesSwapLists();   // plcore/baresour.cpp

// RW 0x001DE7E0 RwRasterShowRaster: the end of a frame (the resources arena ages its entries first)
extern "C" RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags)
{
    RwStandardFuncPtr show = RWSRCGLOBAL(stdFunc)[rwSTANDARDRASTERSHOWRASTER];
    _rwResourcesSwapLists();
    return show(raster, dev, (RwInt32)flags) ? raster : 0;
}

// RW 0x001DE870 RwRasterCreate
extern "C" RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags)
{
    RwRasterGlobals *g = Globals();
    RwRasterFull *r = (RwRasterFull *)RwFreeListAlloc(g->rasterFreeList, rwMEMHINTDUR_EVENT | 0x407);
    if (!r)
        return 0;
    r->width = width;
    r->height = height;
    r->depth = depth;
    r->privateFlags = 0;
    r->cFlags = 0;
    r->nOffsetX = r->nOffsetY = 0;
    r->parent = r;
    r->cpPixels = 0;
    r->palette = 0;
    if (!RWSRCGLOBAL(stdFunc)[rwSTANDARDRASTERCREATE](0, r, flags)) {
        RwFreeListFree(g->rasterFreeList, r);
        return 0;
    }
    _rwPluginRegistryInitObject(&rasterTKList, r);
    return (RwRaster *)r;
}
