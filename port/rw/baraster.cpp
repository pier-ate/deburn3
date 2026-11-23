// PC port: RenderWare src/baraster.c -- rasters: the raster module (context stack, free list), RwRasterCreate and
// raster plugins. The device's standard functions do the format-specific work.
#include "rwport.h"

RwPluginRegistry rasterTKList = {0x34, 0x34, 0, 0, 0, 0};   // RW 0x003C0B08

struct RwRasterGlobals {                    // 0x64
    RwRasterFull *rasterStack[10];          // +0x00 RwRasterPushContext stack
    RwInt32 rasterSP;                       // +0x28
    RwRasterFull dummyRaster;               // +0x2C the bottom of the stack
    RwFreeList *rasterFreeList;             // +0x60
};
static_assert(sizeof(RwRasterGlobals) == 0x64, "RwRasterGlobals size");

static RwModuleInfo rasterModule;          // RW 0x0041AB5C
static RwFreeList s_rasterFreeListSpace;   // RW 0x0041AB64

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
    g->rasterFreeList = RwFreeListCreateAndPreallocateSpace(rasterTKList.sizeOfStruct, 128, 4, 1,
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
