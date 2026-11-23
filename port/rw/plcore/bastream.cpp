// PC port: RenderWare src/plcore/bastream.c -- the stream module (the free list RwStreamOpen allocates from).
// RwStreamOpen / Read / Close are not ported yet.
#include "../rwport.h"

static RwModuleInfo streamModule;          // RW 0x0041AB88
static RwFreeList s_streamFreeListSpace;   // RW 0x0041AB90

// RW 0x001DEA10 _rwStreamModuleOpen
void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32)
{
    streamModule.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(0x24, 16, 4, 1, &s_streamFreeListSpace,
                                                         rwMEMHINTDUR_GLOBAL | 0x404);
    *RwEngineGlobal<RwFreeList *>(offset) = fl;
    if (!fl)
        return 0;
    streamModule.numInstances++;
    return instance;
}

// RW 0x001DEA60 _rwStreamModuleClose
void *_rwStreamModuleClose(void *instance, RwInt32, RwInt32)
{
    RwFreeList *fl = *RwEngineGlobal<RwFreeList *>(streamModule.globalsOffset);
    if (fl)
        RwFreeListDestroy(fl);
    streamModule.numInstances--;
    return instance;
}
