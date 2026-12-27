/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/bamateri.c: materials.
 */
#include "renderware/rpworld.h"
#include "renderware/rprights.h"

// GLOBAL: 0x0036D700
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/bamateri.c#1 $";

// GLOBAL: 0x003C0E94
RwPluginRegistry materialTKList = {sizeof(RpMaterial), sizeof(RpMaterial), 0, 0, NULL, NULL};
/* a new material's; read by RpMaterialCreate, which the game does not link (the name is a guess) */
// GLOBAL: 0x003C0EAC
RwSurfaceProperties materialDefaultSurfaceProperties = {1.0f, 1.0f, 1.0f};
// GLOBAL: 0x003C0EB8
static RwInt32 materialFreeListBlockSize = 256;
// GLOBAL: 0x003C0EBC
static RwInt32 materialFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041B358
static RwFreeList materialFreeListStorage = {0};
// GLOBAL: 0x0041B37C
static RwUInt32 lastSeenRightsPluginId = 0;
// GLOBAL: 0x0041B380
static RwModuleInfo materialModule = {0, 0};
// GLOBAL: 0x0041B388
static RwUInt32 lastSeenExtraData = 0;

#define MATERIALFREELIST (*RWPLUGINOFFSET(RwFreeList *, RwEngineInstance, materialModule.globalsOffset))

// FUNCTION: 0x001F1060
RwStream *_rpReadMaterialRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    RpRightsRead(stream, binaryLength, lastSeenRightsPluginId, lastSeenExtraData);
}

// FUNCTION: 0x001F10A0
RwStream *_rpWriteMaterialRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    const RpMaterial *material = (const RpMaterial *)object;

    RpRightsWrite(stream, material->pipeline);
}

// FUNCTION: 0x001F10E0
RwInt32 _rpSizeMaterialRights(const void *object, RwInt32 offset, RwInt32 size)
{
    const RxPipeline *pipe = ((const RpMaterial *)object)->pipeline;

    RpRightsSize(pipe);
}

// FUNCTION: 0x001F1100
void *_rpMaterialOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    materialModule.globalsOffset = offset;
    MATERIALFREELIST = RwFreeListCreateAndPreallocateSpace(materialTKList.sizeOfStruct, materialFreeListBlockSize, 4,
                                                           materialFreeListPreallocBlocks, &materialFreeListStorage,
                                                           rwMEMHINTDUR_GLOBAL | rwID_MATERIALMODULE);
    if (!MATERIALFREELIST) {
        return NULL;
    }
    materialModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001F1150
void *_rpMaterialClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (MATERIALFREELIST) {
        RwFreeListDestroy(MATERIALFREELIST);
        MATERIALFREELIST = NULL;
    }
    materialModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001F1190
RwInt32 RpMaterialRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&materialTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001F11C0
RwInt32 RpMaterialRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    return _rwPluginRegistryAddPluginStream(&materialTKList, pluginID, readCB, writeCB, getSizeCB);
}

// FUNCTION: 0x001F11F0
RwBool RpMaterialDestroy(RpMaterial *material)
{
    if (material->refCount == 1) {
        _rwPluginRegistryDeInitObject(&materialTKList, material);
        if (material->texture) {
            RwTextureDestroy(material->texture);
        }
        material->texture = NULL;
        RwFreeListFree(MATERIALFREELIST, material);
    } else {
        material->refCount--;
    }
    return TRUE;
}
