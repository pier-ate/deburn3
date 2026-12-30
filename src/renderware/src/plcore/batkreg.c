/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/batkreg.c: plugin registries.
 *
 * A registry describes one kind of object and lists the plugins that extend it; each plugin owns a part of every object.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036CB60
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/batkreg.c#2 $";

#define E_RW_PLUGINALREADYREGISTERED ((RwInt32)0x80000017)

// GLOBAL: 0x003C0B64
static RwInt32 _rwPluginRegEntryFreeListBlockSize = 64;
// GLOBAL: 0x003C0B68
static RwInt32 _rwPluginRegEntryFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041AC6C
static RwFreeList _rwPluginRegEntryFreeList = {0};
// GLOBAL: 0x0041AC90
static RwFreeList *regEntryFreeList = NULL;
/* while entries are allocated by something else than the free lists, as in the game: every registry with a plugin, for
   _rwPluginRegistryClose, which then finds no entry through regEntryFreeList */
// GLOBAL: 0x0041AC94
static RwPluginRegistry **registries = NULL;
// GLOBAL: 0x0041AC98
static RwUInt32 numRegistries = 0;

// FUNCTION: 0x001E1770
RwBool _rwPluginRegistryOpen(void)
{
    regEntryFreeList = RwFreeListCreateAndPreallocateSpace(sizeof(RwPluginRegEntry), _rwPluginRegEntryFreeListBlockSize, 4,
                                                           _rwPluginRegEntryFreeListPreallocBlocks,
                                                           &_rwPluginRegEntryFreeList, rwMEMHINTDUR_GLOBAL);
    if (!regEntryFreeList) {
        return FALSE;
    }
    numRegistries = 0;
    return TRUE;
}

// FUNCTION: 0x001E17B0
static void rwDestroyEntry(void *data, void *freeList)
{
    RwPluginRegEntry *entry = (RwPluginRegEntry *)data;

    if (entry->parentRegistry->firstRegEntry) {
        entry->parentRegistry->sizeOfStruct = entry->parentRegistry->origSizeOfStruct;
        entry->parentRegistry->firstRegEntry = NULL;
        entry->parentRegistry->lastRegEntry = NULL;
    }
    RwFreeListFree((RwFreeList *)freeList, entry);
}

// FUNCTION: 0x001E17F0
RwBool _rwPluginRegistryClose(void)
{
    if (regEntryFreeList) {
        RwFreeListForAllUsed(regEntryFreeList, rwDestroyEntry, regEntryFreeList);
        if (RWSRCGLOBAL(memoryAlloc) != _rwFreeListAllocReal) {
            RwUInt32 i;

            for (i = 0; i < numRegistries; i++) {
                RwPluginRegistry *reg = NULL;
                RwPluginRegEntry *entry = registries[i]->firstRegEntry;

                if (entry) {
                    reg = entry->parentRegistry;
                }
                while (entry) {
                    RwPluginRegEntry *next = entry->nextRegEntry;

                    RwFreeListFree(NULL, entry);
                    entry = next;
                }
                if (reg && reg->firstRegEntry) {
                    reg->sizeOfStruct = reg->origSizeOfStruct;
                    reg->firstRegEntry = NULL;
                    reg->lastRegEntry = NULL;
                }
            }
            if (registries) {
                RwFree(registries);
                registries = NULL;
            }
        }
        RwFreeListDestroy(regEntryFreeList);
        regEntryFreeList = NULL;
    }
    return TRUE;
}

/* Before the first plugin: limits the plugins' data to `size` bytes for each object. staticAlloc is only noted: nothing reads it, and
   the objects are allocated as before */
// FUNCTION: 0x001E18B0
RwBool _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry *reg, RwInt32 size)
{
    if (reg->sizeOfStruct == reg->origSizeOfStruct) {
        if (reg->maxSizeOfStruct > 0) {
            if (size < reg->maxSizeOfStruct) {
                reg->maxSizeOfStruct = reg->sizeOfStruct + size;
            }
        } else {
            reg->maxSizeOfStruct = reg->sizeOfStruct + size;
        }
        reg->staticAlloc = TRUE;
        return TRUE;
    }
    return FALSE;
}

/* the linker folded these three with RenderWare's other empty functions */
// EXTERN: 0x002087B0
static void *PluginDefaultConstructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return object;
}

// EXTERN: 0x002087B0
static void *PluginDefaultDestructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return object;
}

// EXTERN: 0x002087B0
static void *PluginDefaultCopy(void *dstObject, const void *srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return dstObject;
}

/* the offset of the plugin's data in the registry's objects, also for a plugin that is registered already; -1 if there is no room
   or no memory, an engine is open, or the registries are not */
// FUNCTION: 0x001E18F0
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry *reg, RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                   RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    RwPluginRegEntry *entry;
    RwInt32 newSize;

    if (!regEntryFreeList) {
        return -1;
    }
    if (_rwGetNumEngineInstances()) {
        RWERROR((E_RW_PLUGINALREADYREGISTERED));
        return -1;
    }

    if (RWSRCGLOBAL(memoryAlloc) != _rwFreeListAllocReal) {
        RwUInt32 i;

        for (i = 0; i < numRegistries; i++) {
            if (reg == registries[i]) {
                break;
            }
        }
        if (numRegistries == i) {
            RwPluginRegistry **list = (RwPluginRegistry **)RwMalloc((numRegistries + 1) * sizeof(*list), rwMEMHINTDUR_GLOBAL);
            RwUInt32 j = 0;

            if (registries) {
                for (; j < numRegistries; j++) {
                    list[j] = registries[j];
                }
                RwFree(registries);
            }
            list[j] = reg;
            numRegistries++;
            registries = list;
        }
    }

    for (entry = reg->firstRegEntry; entry; entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            RWERROR((E_RW_PLUGINALREADYREGISTERED));
            return entry->offset;
        }
    }

    newSize = reg->sizeOfStruct + ((size + 3) & ~3);
    if (reg->maxSizeOfStruct && newSize > reg->maxSizeOfStruct) {
        return -1;
    }
    entry = (RwPluginRegEntry *)RwFreeListAlloc(regEntryFreeList, rwMEMHINTDUR_GLOBAL);
    if (entry) {
        entry->offset = reg->sizeOfStruct;
        reg->sizeOfStruct = newSize;
        entry->size = size;
        entry->pluginID = pluginID;
        entry->readCB = NULL;
        entry->writeCB = NULL;
        entry->getSizeCB = NULL;
        entry->alwaysCB = NULL;
        entry->rightsCB = NULL;
        entry->constructCB = constructCB ? constructCB : PluginDefaultConstructor;
        entry->destructCB = destructCB ? destructCB : PluginDefaultDestructor;
        entry->copyCB = copyCB ? copyCB : PluginDefaultCopy;
        entry->errStrCB = NULL;
        entry->nextRegEntry = NULL;
        entry->prevRegEntry = NULL;
        entry->parentRegistry = reg;
        if (!reg->firstRegEntry) {
            reg->firstRegEntry = entry;
            reg->lastRegEntry = entry;
        } else {
            reg->lastRegEntry->nextRegEntry = entry;
            entry->prevRegEntry = reg->lastRegEntry;
            reg->lastRegEntry = entry;
        }
        return entry->offset;
    }
    return -1;
}

// FUNCTION: 0x001E1AF0
const RwPluginRegistry *_rwPluginRegistryInitObject(const RwPluginRegistry *reg, void *object)
{
    RwPluginRegEntry *entry;

    for (entry = reg->firstRegEntry; entry; entry = entry->nextRegEntry) {
        if (!entry->constructCB(object, entry->offset, entry->size)) {
            /* undo the ones that worked */
            for (entry = entry->prevRegEntry; entry; entry = entry->prevRegEntry) {
                entry->destructCB(object, entry->offset, entry->size);
            }
            return NULL;
        }
    }
    return reg;
}

// FUNCTION: 0x001E1B50
const RwPluginRegistry *_rwPluginRegistryDeInitObject(const RwPluginRegistry *reg, void *object)
{
    RwPluginRegEntry *entry;

    for (entry = reg->lastRegEntry; entry; entry = entry->prevRegEntry) {
        entry->destructCB(object, entry->offset, entry->size);
    }
    return reg;
}
