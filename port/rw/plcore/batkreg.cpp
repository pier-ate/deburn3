// PC port: RenderWare src/plcore/batkreg.c -- plugin registries ("toolkit registries").
//
// Every extensible object type (the engine itself, frames, cameras, rasters ..) has a registry. Attaching a plugin
// reserves `size` bytes at the end of the object (the returned offset) and adds constructor / destructor / copy
// callbacks that run whenever an object of that type is created, destroyed or copied. The engine registry's
// plugins are RenderWare's own modules: their "constructor" is the module's open function, run by RwEngineStart.
#include "../rwport.h"

RwPluginRegistry engineTKList = {sizeof(RwGlobals), sizeof(RwGlobals), 0x4000, 0, 0, 0};   // RW 0x003C0830

static RwFreeList *s_regEntryFreeList;   // RW 0x0041AC90
static RwFreeList s_regEntryFreeListSpace;   // RW 0x0041AC6C
// Without free lists the entries are separate allocations, so the registries that own some are remembered
// (RW 0x0041AC94 / 0x0041AC98) and their entries released on close.
static RwPluginRegistry **s_registries;
static RwUInt32 s_numRegistries;

static void *DefaultPluginCB(void *object, RwInt32, RwInt32) { return object; }   // RW 0x002087B0 (identity)
static void *DefaultCopyCB(void *dst, const void *, RwInt32, RwInt32) { return dst; }

extern RwBool _rwMemoryFreeListsInUse();

// RW 0x001E1770 _rwPluginRegistryOpen
RwBool _rwPluginRegistryOpen()
{
    s_regEntryFreeList = RwFreeListCreateAndPreallocateSpace(sizeof(RwPluginRegEntry), 64, 4, 1,
                                                             &s_regEntryFreeListSpace, rwMEMHINTDUR_GLOBAL);
    if (!s_regEntryFreeList)
        return 0;
    s_numRegistries = 0;
    return 1;
}

// RW 0x001E17B0 (RwFreeListForAllUsed callback: give an entry back to its free list)
static void ReleaseEntry(void *entry, void *fl) { RwFreeListFree((RwFreeList *)fl, entry); }

// RW 0x001E17F0 _rwPluginRegistryClose
RwBool _rwPluginRegistryClose()
{
    if (!s_regEntryFreeList)
        return 1;
    RwFreeListForAllUsed(s_regEntryFreeList, ReleaseEntry, s_regEntryFreeList);
    if (!_rwMemoryFreeListsInUse()) {
        for (RwUInt32 i = 0; i < s_numRegistries; i++) {
            RwPluginRegistry *reg = s_registries[i];
            RwPluginRegEntry *e = reg->firstRegEntry;
            if (!e)
                continue;
            while (e) {
                RwPluginRegEntry *next = e->nextRegEntry;
                RwFreeListFree(s_regEntryFreeList, e);
                e = next;
            }
            reg->sizeOfStruct = reg->origSizeOfStruct;
            reg->firstRegEntry = reg->lastRegEntry = 0;
        }
        if (s_registries) {
            RwFree(s_registries);
            s_registries = 0;
        }
    }
    RwFreeListDestroy(s_regEntryFreeList);
    s_regEntryFreeList = 0;
    return 1;
}

// RW 0x001E18B0 _rwPluginRegistrySetStaticPluginsSize
RwBool _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry *reg, RwInt32 size)
{
    if (reg->sizeOfStruct != reg->origSizeOfStruct)
        return 0;   // plugins already attached
    if (reg->maxSizeOfStruct < 1 || size < reg->maxSizeOfStruct)
        reg->maxSizeOfStruct = reg->sizeOfStruct + size;
    reg->staticAlloc = 1;
    return 1;
}

// RW 0x001E18F0 _rwPluginRegistryAddPlugin
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry *reg, RwInt32 size, RwUInt32 pluginID,
                                   RwPluginObjectConstructor constructCB, RwPluginObjectDestructor destructCB,
                                   RwPluginObjectCopy copyCB)
{
    if (!s_regEntryFreeList)
        return -1;
    if (_rwDeviceOpenCount() != 0) {
        RWERROR(0x80000017);   // E_RW_PLUGININIT: no plugins once the engine is open
        return -1;
    }
    if (!_rwMemoryFreeListsInUse()) {
        RwUInt32 i = 0;
        while (i < s_numRegistries && s_registries[i] != reg)
            i++;
        if (i == s_numRegistries) {
            RwPluginRegistry **grown =
                (RwPluginRegistry **)RwMalloc((s_numRegistries + 1) * sizeof(*grown), rwMEMHINTDUR_GLOBAL);
            if (s_registries) {
                memcpy(grown, s_registries, s_numRegistries * sizeof(*grown));
                RwFree(s_registries);
            }
            grown[s_numRegistries++] = reg;
            s_registries = grown;
        }
    }
    for (RwPluginRegEntry *e = reg->firstRegEntry; e; e = e->nextRegEntry) {
        if (e->pluginID == pluginID) {
            RWERROR(0x80000017);   // already attached: hand back its offset
            return e->offset;
        }
    }
    RwInt32 newSize = ((size + 3) & ~3) + reg->sizeOfStruct;
    if (reg->maxSizeOfStruct != 0 && newSize > reg->maxSizeOfStruct)
        return -1;
    RwPluginRegEntry *e = (RwPluginRegEntry *)RwFreeListAlloc(s_regEntryFreeList, rwMEMHINTDUR_GLOBAL);
    if (!e)
        return -1;
    e->offset = reg->sizeOfStruct;
    reg->sizeOfStruct = newSize;
    e->pluginID = pluginID;
    e->size = size;
    e->readCB = e->writeCB = e->getSizeCB = e->alwaysCB = e->rightsCB = 0;
    e->constructCB = constructCB ? constructCB : DefaultPluginCB;
    e->destructCB = destructCB ? destructCB : DefaultPluginCB;
    e->copyCB = copyCB ? copyCB : DefaultCopyCB;
    e->errStrCB = 0;
    e->nextRegEntry = 0;
    e->prevRegEntry = 0;
    e->parentRegistry = reg;
    if (!reg->firstRegEntry) {
        reg->firstRegEntry = reg->lastRegEntry = e;
    } else {
        reg->lastRegEntry->nextRegEntry = e;
        e->prevRegEntry = reg->lastRegEntry;
        reg->lastRegEntry = e;
    }
    return e->offset;
}

// RW 0x001E1AF0 _rwPluginRegistryInitObject: run every constructor in attach order; on a failure undo the ones
// that ran, newest first.
const RwPluginRegistry *_rwPluginRegistryInitObject(const RwPluginRegistry *reg, void *object)
{
    for (RwPluginRegEntry *e = reg->firstRegEntry; e; e = e->nextRegEntry) {
        if (!e->constructCB(object, e->offset, e->size)) {
            for (RwPluginRegEntry *u = e->prevRegEntry; u; u = u->prevRegEntry)
                u->destructCB(object, u->offset, u->size);
            return 0;
        }
    }
    return reg;
}

// RW 0x001E1B50 _rwPluginRegistryDeInitObject: destructors, newest first.
const RwPluginRegistry *_rwPluginRegistryDeInitObject(const RwPluginRegistry *reg, void *object)
{
    for (RwPluginRegEntry *e = reg->lastRegEntry; e; e = e->prevRegEntry)
        e->destructCB(object, e->offset, e->size);
    return reg;
}
