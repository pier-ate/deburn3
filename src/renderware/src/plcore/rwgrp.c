/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/rwgrp.c: named groups of chunks in streams; only the module is linked. The
 * object has no $Id string; file and names are those of 3.7.
 */
#include "renderware/rwcore.h"

#define rwID_CHUNKGROUPMODULE 0x0412
#define rwCHUNKGROUPNAMESIZE 33

// GLOBAL: 0x003C0B6C
static RwInt32 _rwChunkGroupFListBlockSize = 16;
// GLOBAL: 0x003C0B70
static RwInt32 _rwChunkGroupFListPreallocBlocks = 1;
// GLOBAL: 0x0041ACA0
static RwFreeList _rwChunkGroupFList;
// GLOBAL: 0x0041ACC4
static RwModuleInfo chunkGroupModule;

#define CHUNKGROUPFREELIST (*RWPLUGINOFFSET(RwFreeList *, RwEngineInstance, chunkGroupModule.globalsOffset))

// FUNCTION: 0x001E22B0
void *_rwChunkGroupOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    chunkGroupModule.globalsOffset = offset;
    CHUNKGROUPFREELIST = RwFreeListCreateAndPreallocateSpace(rwCHUNKGROUPNAMESIZE, _rwChunkGroupFListBlockSize, 4,
                                                             _rwChunkGroupFListPreallocBlocks, &_rwChunkGroupFList,
                                                             rwMEMHINTDUR_GLOBAL | rwID_CHUNKGROUPMODULE);
    if (!CHUNKGROUPFREELIST) {
        return NULL;
    }
    chunkGroupModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001E2300
void *_rwChunkGroupClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (CHUNKGROUPFREELIST) {
        RwFreeListDestroy(CHUNKGROUPFREELIST);
    }
    chunkGroupModule.numInstances--;
    return instance;
}
