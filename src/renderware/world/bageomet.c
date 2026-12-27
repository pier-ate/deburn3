/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/bageomet.c: geometry. The game links the module, the plugins and the end of a
 * geometry; its models come from its own files.
 */
#include "renderware/rpworld.h"

// GLOBAL: 0x0036D6C0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/bageomet.c#1 $";

// GLOBAL: 0x0041B350
static RwModuleInfo geometryModule;
// GLOBAL: 0x003C0E7C
RwPluginRegistry geometryTKList = {sizeof(RpGeometry), sizeof(RpGeometry), 0, 0, NULL, NULL};

// FUNCTION: 0x001F0F20
void *_rpGeometryOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    geometryModule.globalsOffset = offset;
    geometryModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001F0F40
void *_rpGeometryClose(void *instance, RwInt32 offset, RwInt32 size)
{
    geometryModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001F0F50
RwInt32 RpGeometryRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&geometryTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001F0F80
RwInt32 RpGeometryRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    return _rwPluginRegistryAddPluginStream(&geometryTKList, pluginID, readCB, writeCB, getSizeCB);
}

/* the count goes up while the parts are destroyed: a plugin may take and give back a reference */
// FUNCTION: 0x001F0FB0
static RwBool GeometryAnnihilate(RpGeometry *geometry)
{
    geometry->refCount++;
    geometry->lockedSinceLastInst |= rpGEOMETRYLOCKALL;

    if (geometry->mesh) {
        _rpMeshDestroy(geometry->mesh);
        geometry->mesh = NULL;
    }
    _rwPluginRegistryDeInitObject(&geometryTKList, geometry);
    if (geometry->morphTarget) {
        RwFree(geometry->morphTarget);
        geometry->morphTarget = NULL;
    }
    _rpMaterialListDeinitialize(&geometry->matList);

    geometry->refCount--;
    RwFree(geometry);
    return TRUE;
}

// FUNCTION: 0x001F1020
RwBool RpGeometryDestroy(RpGeometry *geometry)
{
    RwBool result = TRUE;

    if (geometry->refCount - 1 <= 0) {
        if (geometry->repEntry) {
            RwResourcesFreeResEntry(geometry->repEntry);
        }
        geometry->refCount--;
        result = GeometryAnnihilate(geometry);
    } else {
        geometry->refCount--;
    }
    return result;
}
