/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/balight.c: lights.
 */
#include "renderware/rpworld.h"
#include "renderware/rwmath.h"

// GLOBAL: 0x0036D64C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/balight.c#1 $";

// GLOBAL: 0x003C0E5C
RwPluginRegistry lightTKList = {sizeof(RpLight), sizeof(RpLight), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0E74
static RwInt32 lightFreeListBlockSize = 32;
// GLOBAL: 0x003C0E78
static RwInt32 lightFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041B324
static RwModuleInfo lightModule = {0, 0};
// GLOBAL: 0x0041B32C
static RwFreeList lightFreeListStorage = {0};

#define LIGHTFREELIST (*RWPLUGINOFFSET(RwFreeList *, RwEngineInstance, lightModule.globalsOffset))

// FUNCTION: 0x001F0AB0
RwReal RpLightGetConeAngle(const RpLight *light)
{
    RwReal result;

    RwACosMacro(&result, -light->minusCosAngle);
    return result;
}

// FUNCTION: 0x001F0DE0
RwInt32 RpLightRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&lightTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001F0E10
RwBool RpLightDestroy(RpLight *light)
{
    _rwPluginRegistryDeInitObject(&lightTKList, light);
    _rwObjectHasFrameReleaseFrame(light);
    RwFreeListFree(LIGHTFREELIST, light);
    return TRUE;
}

// FUNCTION: 0x001F0E50
void *_rpLightOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    lightModule.globalsOffset = offset;
    LIGHTFREELIST = RwFreeListCreateAndPreallocateSpace(lightTKList.sizeOfStruct, lightFreeListBlockSize, 16,
                                                        lightFreeListPreallocBlocks, &lightFreeListStorage,
                                                        rwMEMHINTDUR_GLOBAL | rwID_LIGHTMODULE);
    if (LIGHTFREELIST) {
        lightModule.numInstances++;
        return instance;
    }
    return NULL;
}

/* RwFreeListForAllUsed's callback; RpLightDestroy is inlined into it */
// FUNCTION: 0x001F0EA0
void LightTidyDestroyLight(void *light, void *data)
{
    RpLightDestroy((RpLight *)light);
}

// FUNCTION: 0x001F0ED0
void *_rpLightClose(void *instance, RwInt32 offset, RwInt32 size)
{
    RwFreeListForAllUsed(LIGHTFREELIST, LightTidyDestroyLight, NULL);
    RwFreeListDestroy(LIGHTFREELIST);
    LIGHTFREELIST = NULL;
    lightModule.numInstances--;
    return instance;
}
