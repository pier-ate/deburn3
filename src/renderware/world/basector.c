/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/basector.c: the module of the world sectors.
 */
#include "renderware/rpworld.h"

// GLOBAL: 0x0036D43C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/basector.c#1 $";

// GLOBAL: 0x0041B2A0
static RwModuleInfo sectorModule;
// GLOBAL: 0x003C0E18
RwPluginRegistry sectorTKList = {sizeof(RpWorldSector), sizeof(RpWorldSector), 0, 0, NULL, NULL};

// FUNCTION: 0x001EDB80
void *_rpSectorOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    sectorModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001EDB90
void *_rpSectorClose(void *instance, RwInt32 offset, RwInt32 size)
{
    sectorModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001EDBA0
RwInt32 RpWorldSectorRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                    RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&sectorTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001EDBD0
RwInt32 RpWorldSectorRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                          RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    return _rwPluginRegistryAddPluginStream(&sectorTKList, pluginID, readCB, writeCB, getSizeCB);
}
