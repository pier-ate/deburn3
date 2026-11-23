// PC port: engine plugin 0x412 (RW 0x001E22B0 / 0x001E2300): a module whose only globals are one free list of
// 0x21-byte entries (16 per block). Its owner is not identified yet (it sits between the resources and Im3D
// code; placed with src/plcore/bacolor.c by its id's neighbourhood only).
#include "../rwport.h"

static RwModuleInfo module412;              // RW 0x0041ACC4
static RwFreeList s_module412FreeListSpace; // RW 0x0041ACA0

void *_rwModule412Open(void *instance, RwInt32 offset, RwInt32)
{
    module412.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(0x21, 16, 4, 1, &s_module412FreeListSpace,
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
