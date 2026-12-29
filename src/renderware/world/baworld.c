/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/baworld.c: worlds, and the world plugin's modules.
 */
#include "renderware/rpworld.h"

// GLOBAL: 0x0036D3C4
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/baworld.c#2 $";

#define rwID_WORLDMODULE 0x000B

/* the engine plugins of the world plugin */
#define rwID_ENGINE_MATERIAL    0x501
#define rwID_ENGINE_MESH        0x502
#define rwID_ENGINE_GEOMETRY    0x503
#define rwID_ENGINE_CLUMP       0x504
#define rwID_ENGINE_LIGHT       0x505
#define rwID_ENGINE_WORLD       0x507
#define rwID_ENGINE_SECTOR      0x50A
#define rwID_ENGINE_BINARYWORLD 0x50B

#define rpWORLDSINGLEMALLOC 0x01        /* private flag: the world and all its sectors are one block of memory */
#define rpWORLDMAXBSPDEPTH  64

/* an entry of the list of all worlds (names are ours) */
typedef struct RpWorldListEntry {
    RpWorld *world;
    RwUInt32 size;                      /* of the block, for a world with rpWORLDSINGLEMALLOC */
    RwLLLink inWorldList;
} RpWorldListEntry;

typedef struct RpWorldGlobals {
    RwFreeList *worldListFreeList;
    RwLinkList  worldList;
} RpWorldGlobals;

typedef struct RpWorldFindSectorData {
    RpWorldSector *sector;
    RwBool         found;
} RpWorldFindSectorData;

void  *_rpMeshOpen(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpMeshClose(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpGeometryOpen(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpGeometryClose(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpClumpOpen(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpClumpClose(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpLightOpen(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpLightClose(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpSectorOpen(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpSectorClose(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpBinaryWorldOpen(void *instance, RwInt32 offset, RwInt32 size);
void  *_rpBinaryWorldClose(void *instance, RwInt32 offset, RwInt32 size);
RwBool _rpWorldObjRegisterExtensions(void);
RwBool _rpClumpRegisterExtensions(void);

// GLOBAL: 0x0041B214
static RwFreeList worldListFreeListStorage = {0};
// GLOBAL: 0x0041B238
static RwModuleInfo worldModule = {0, 0};
// GLOBAL: 0x003C0DC0
RwPluginRegistry worldTKList = {sizeof(RpWorld), sizeof(RpWorld), 0, 0, NULL, NULL};

#define RWWORLDGLOBAL(var) (RWPLUGINOFFSET(RpWorldGlobals, RwEngineInstance, worldModule.globalsOffset)->var)

// FUNCTION: 0x001ED080
static RpWorldSector *WorldFindSector(RpWorldSector *sector, void *data)
{
    RpWorldFindSectorData *find = (RpWorldFindSectorData *)data;

    if (find->sector == sector) {
        find->found = TRUE;
        return NULL;
    }
    return sector;
}

// FUNCTION: 0x001ED0A0
static void *WorldClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWWORLDGLOBAL(worldListFreeList)) {
        RwFreeListDestroy(RWWORLDGLOBAL(worldListFreeList));
        RWWORLDGLOBAL(worldListFreeList) = NULL;
    }
    _rpWorldPipelineClose();
    worldModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001ED0E0
static void *WorldOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    worldModule.globalsOffset = offset;
    if (!_rpWorldPipelineOpen()) {
        return NULL;
    }
    RWWORLDGLOBAL(worldListFreeList) = RwFreeListCreateAndPreallocateSpace(sizeof(RpWorldListEntry), 8, 4, 1, &worldListFreeListStorage,
                                                                           rwMEMHINTDUR_GLOBAL | rwID_WORLDMODULE);
    if (!RWWORLDGLOBAL(worldListFreeList)) {
        return NULL;
    }
    rwLinkListInitialize(&RWWORLDGLOBAL(worldList));
    worldModule.numInstances++;
    return instance;
}

/* until the callback returns NULL. stack[0] is never filled: the leaf that takes it makes sp -1, and with that the loop ends */
// FUNCTION: 0x001ED140
RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData)
{
    RpSector *stack[rpWORLDMAXBSPDEPTH];
    RwInt32 sp = 0;
    RpSector *sector = world->rootSector;

    do {
        if (sector->type < 0) {
            if (!fpCallBack((RpWorldSector *)sector, pData)) {
                return world;
            }
            sector = stack[sp--];
        } else {
            RpPlaneSector *plane = (RpPlaneSector *)sector;

            sector = plane->leftSubTree;
            stack[++sp] = plane->rightSubTree;
        }
    } while (sp >= 0);
    return world;
}

// FUNCTION: 0x001ED1A0
RwInt32 RpWorldRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&worldTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001ED1D0
RwInt32 RpWorldRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                    RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    return _rwPluginRegistryAddPluginStream(&worldTKList, pluginID, readCB, writeCB, getSizeCB);
}

// FUNCTION: 0x001ED200
RwBool RpWorldPluginAttach(void)
{
    RwInt32 result;

    result = RwEngineRegisterPlugin(sizeof(RwFreeList *), rwID_ENGINE_MATERIAL, _rpMaterialOpen, _rpMaterialClose);
    result |= RwEngineRegisterPlugin(0x30, rwID_ENGINE_MESH, _rpMeshOpen, _rpMeshClose);
    result |= RwEngineRegisterPlugin(sizeof(RwInt32), rwID_ENGINE_GEOMETRY, _rpGeometryOpen, _rpGeometryClose);
    result |= RwEngineRegisterPlugin(sizeof(RwFreeList *) * 2, rwID_ENGINE_CLUMP, _rpClumpOpen, _rpClumpClose);
    result |= RwEngineRegisterPlugin(sizeof(RwFreeList *), rwID_ENGINE_LIGHT, _rpLightOpen, _rpLightClose);
    result |= RwEngineRegisterPlugin(0, rwID_ENGINE_SECTOR, _rpSectorOpen, _rpSectorClose);
    result |= RwEngineRegisterPlugin(sizeof(RpWorldGlobals), rwID_ENGINE_WORLD, WorldOpen, WorldClose);
    result |= RwEngineRegisterPlugin(0, rwID_ENGINE_BINARYWORLD, _rpBinaryWorldOpen, _rpBinaryWorldClose);
    if (result < 0) {
        return FALSE;
    }
    if (!_rpWorldObjRegisterExtensions()) {
        return FALSE;
    }
    if (!_rpClumpRegisterExtensions()) {
        return FALSE;
    }
    if (!_rpWorldDevicePluginAttach()) {
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001ED2F0
RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&RWWORLDGLOBAL(worldList));
    RwLLLink *end = rwLinkListGetTerminator(&RWWORLDGLOBAL(worldList));

    while (cur != end) {
        RpWorldListEntry *entry = rwLLLinkGetData(cur, RpWorldListEntry, inWorldList);

        if (rwObjectTestPrivateFlags(entry->world, rpWORLDSINGLEMALLOC)) {
            if ((RwUInt32)sector >= (RwUInt32)entry->world && (RwUInt32)sector < (RwUInt32)entry->world + entry->size) {
                return entry->world;
            }
        } else {
            RpWorldFindSectorData find;

            find.sector = (RpWorldSector *)sector;
            find.found = FALSE;
            RpWorldForAllWorldSectors(entry->world, WorldFindSector, &find);
            if (find.found) {
                return entry->world;
            }
        }
        cur = rwLLLinkGetNext(cur);
    }
    return NULL;
}
