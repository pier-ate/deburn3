/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/batkbin.c: the stream functions of plugins. The linker put this file
 * behind RenderWare Audio, and only one function is left of it.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x00374CE0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/batkbin.c#1 $";

/* Returns the offset of the plugin's data in the registry's objects, -1 if it is not registered. The functions that would call the
   three callbacks for an object in a stream are not in the game */
// FUNCTION: 0x0024D5A0
RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry *reg, RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                         RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    RwPluginRegEntry *entry;

    for (entry = reg->firstRegEntry; entry; entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            entry->readCB = readCB;
            entry->writeCB = writeCB;
            entry->getSizeCB = getSizeCB;
            return entry->offset;
        }
    }
    return -1;
}
