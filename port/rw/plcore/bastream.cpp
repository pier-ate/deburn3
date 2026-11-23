// PC port: RenderWare src/plcore/bastream.c -- the stream module (the free list RwStreamOpen allocates from).
// RwStreamOpen / Read / Close are not ported yet.
#include "../rwport.h"

extern RwModuleInfo streamModule;          // RW 0x0041AB88
extern RwFreeList s_streamFreeListSpace;   // RW 0x0041AB90
// RwStreamSetFreeListCreateParams' values (.data): entries per block, blocks to preallocate
extern RwInt32 s_streamFreeListBlockSize;  // RW 0x003C0B28
extern RwInt32 s_streamFreeListPrealloc;   // RW 0x003C0B2C

// RW 0x001DEA10 _rwStreamModuleOpen
void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32)
{
    streamModule.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(0x24, s_streamFreeListBlockSize, 4,
                                                         s_streamFreeListPrealloc, &s_streamFreeListSpace,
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
