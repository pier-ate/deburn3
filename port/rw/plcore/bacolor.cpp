// PC port: engine plugin 0x412 (RW 0x001E22B0 / 0x001E2300): a module whose only globals are one free list of
// 0x21-byte entries (16 per block). Its owner is not identified yet (it sits between the resources and Im3D
// code; placed with src/plcore/bacolor.c by its id's neighbourhood only).
#include "../rwport.h"

extern RwModuleInfo module412;              // RW 0x0041ACC4
extern RwFreeList s_module412FreeListSpace; // RW 0x0041ACA0
// the module's free-list parameters (.data): entries per block, blocks to preallocate
extern RwInt32 s_module412FreeListBlockSize; // RW 0x003C0B6C
extern RwInt32 s_module412FreeListPrealloc;  // RW 0x003C0B70

void *_rwModule412Open(void *instance, RwInt32 offset, RwInt32)
{
    module412.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(0x21, s_module412FreeListBlockSize, 4,
                                                         s_module412FreeListPrealloc, &s_module412FreeListSpace,
                                                         rwMEMHINTDUR_GLOBAL | 0x412);
    *RwEngineGlobal<RwFreeList *>(offset) = fl;
    if (!fl)
        return 0;
    module412.numInstances++;
    return instance;
}

void *_rwModule412Close(void *instance, RwInt32, RwInt32)
{
    RwFreeList *fl = *RwEngineGlobal<RwFreeList *>(module412.globalsOffset);
    if (fl)
        RwFreeListDestroy(fl);
    module412.numInstances--;
    return instance;
}
