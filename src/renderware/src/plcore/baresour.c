/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/baresour.c: the resource arena.
 *
 * Instanced geometry lives in an arena of fixed size. Entries of the current frame are on the used list, older ones on the free
 * list; a new entry pushes out the oldest ones until there is room.
 */
#include "renderware/rwcore.h"
#include "renderware/rwresmem.h"

// GLOBAL: 0x0036CBA8
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/baresour.c#1 $";

#define E_RW_NOMEMRESOURCES ((RwInt32)0x0000000C)

#define rwID_RESOURCESMODULE 0x040B

typedef struct RwResourcesGlobals {
    RwUInt32   maxSize;             /* +0x00 */
    RwUInt32   currentSize;         /* +0x04 */
    RwUInt32   reusageSize;         /* +0x08, bytes thrown out in the frame that used them */
    RwResHeap *memHeap;             /* +0x0C */
    RwLinkList entriesA;            /* +0x10 */
    RwLinkList entriesB;            /* +0x18 */
    RwLinkList *freeEntries;        /* +0x20, one of the two lists; they change places every frame */
    RwLinkList *usedEntries;        /* +0x24 */
} RwResourcesGlobals;               /* 0x28 */

// GLOBAL: 0x007591D0
RwModuleInfo resourcesModule;

#define RWRESOURCESGLOBAL(var) \
    (RWPLUGINOFFSET(RwResourcesGlobals, RwEngineInstance, resourcesModule.globalsOffset)->var)

// FUNCTION: 0x001E1B80
static RwResourcesGlobals *ResourcesInit(RwResourcesGlobals *res, RwUInt32 size)
{
    if (size > 0) {
        res->memHeap = (RwResHeap *)RwMalloc(size, rwMEMHINTDUR_GLOBAL | rwID_RESOURCESMODULE);
        if (!res->memHeap) {
            RWERROR((E_RW_NOMEM, size));
            return NULL;
        }
        if (!_rwResHeapInit(res->memHeap, size)) {
            RwFree(res->memHeap);
            RWERROR((E_RW_NOMEMRESOURCES, 0));
            return NULL;
        }
    } else {
        res->memHeap = NULL;
    }
    rwLinkListInitialize(&res->entriesA);
    rwLinkListInitialize(&res->entriesB);
    res->usedEntries = &res->entriesA;
    res->freeEntries = &res->entriesB;
    res->maxSize = size;
    res->currentSize = 0;
    res->reusageSize = 0;
    return res;
}

// FUNCTION: 0x001E1C40
void *_rwResourcesOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    resourcesModule.globalsOffset = offset;
    if (!ResourcesInit(RWPLUGINOFFSET(RwResourcesGlobals, RwEngineInstance, resourcesModule.globalsOffset),
                       RWSRCGLOBAL(resArenaInitSize))) {
        return NULL;
    }
    resourcesModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001E1C70
RwBool RwResourcesFreeResEntry(RwResEntry *entry)
{
    if (entry->destroyNotify) {
        entry->destroyNotify(entry);
    }
    if (entry->ownerRef) {
        *entry->ownerRef = NULL;
    }
    if (rwLLLinkAttached(&entry->link)) {
        rwLinkListRemoveLLLink(&entry->link);
        RWRESOURCESGLOBAL(currentSize) -= entry->size;
        _rwResHeapFree(entry);
    } else {
        RwFree(entry);
    }
    return TRUE;
}

/* a new frame: the entries of the last one may be thrown out from now on */
// FUNCTION: 0x001E1CD0
void _rwResourcesPurge(void)
{
    RwLinkList *used = RWRESOURCESGLOBAL(usedEntries);
    RwLinkList *free = RWRESOURCESGLOBAL(freeEntries);

    if (!rwLinkListEmpty(free)) {
        /* append the older entries */
        if (rwLinkListEmpty(used)) {
            used->link.next = free->link.next;
            used->link.next->prev = &used->link;
            used->link.prev = free->link.prev;
            used->link.prev->next = &used->link;
            rwLinkListInitialize(free);
        } else {
            RwLLLink *last = used->link.prev;
            RwLLLink *first = free->link.next;

            last->next = first;
            first->prev = last;
            last = free->link.prev;
            last->next = &used->link;
            used->link.prev = last;
            rwLinkListInitialize(free);
        }
    }
    RWRESOURCESGLOBAL(usedEntries) = free;
    RWRESOURCESGLOBAL(freeEntries) = used;
    RWRESOURCESGLOBAL(reusageSize) = 0;
}

// FUNCTION: 0x001E1D30
RwResEntry *RwResourcesAllocateResEntry(void *owner, RwResEntry **ownerRef, RwInt32 size, RwResEntryDestroyNotify destroyNotify)
{
    RwBool full = FALSE;

    while (!full) {
        RwResEntry *entry = (RwResEntry *)_rwResHeapAlloc(RWRESOURCESGLOBAL(memHeap), size + sizeof(RwResEntry));
        RwLLLink   *last;

        if (entry) {
            rwLinkListAddLLLink(RWRESOURCESGLOBAL(usedEntries), &entry->link);
            entry->owner = owner;
            entry->size = size;
            entry->ownerRef = ownerRef;
            entry->destroyNotify = destroyNotify;
            RWRESOURCESGLOBAL(currentSize) += size;
            if (ownerRef) {
                *ownerRef = entry;
            }
            return entry;
        }

        last = rwLinkListGetLastLLLink(RWRESOURCESGLOBAL(freeEntries));
        if (last != rwLinkListGetTerminator(RWRESOURCESGLOBAL(freeEntries))) {
            RwResourcesFreeResEntry(rwLLLinkGetData(last, RwResEntry, link));
        } else {
            last = rwLinkListGetLastLLLink(RWRESOURCESGLOBAL(usedEntries));
            if (last != rwLinkListGetTerminator(RWRESOURCESGLOBAL(usedEntries))) {
                RWRESOURCESGLOBAL(reusageSize) += rwLLLinkGetData(last, RwResEntry, link)->size;
                RwResourcesFreeResEntry(rwLLLinkGetData(last, RwResEntry, link));
            } else {
                full = TRUE;
            }
        }
    }
    if (ownerRef) {
        *ownerRef = NULL;
    }
    RWERROR((E_RW_NOMEMRESOURCES, size));
    return NULL;
}

// FUNCTION: 0x001E1EA0
RwBool RwResourcesEmptyArena(void)
{
    RwLLLink *cur, *end;

    /* chain both lists, then free everything */
    RWRESOURCESGLOBAL(entriesA).link.prev->next = rwLinkListGetFirstLLLink(&RWRESOURCESGLOBAL(entriesB));
    cur = rwLinkListGetFirstLLLink(&RWRESOURCESGLOBAL(entriesA));
    end = rwLinkListGetTerminator(&RWRESOURCESGLOBAL(entriesB));
    while (cur != end) {
        RwResEntry *entry = rwLLLinkGetData(cur, RwResEntry, link);

        cur = rwLLLinkGetNext(cur);
        RwResourcesFreeResEntry(entry);
    }
    rwLinkListInitialize(&RWRESOURCESGLOBAL(entriesA));
    rwLinkListInitialize(&RWRESOURCESGLOBAL(entriesB));
    RWRESOURCESGLOBAL(reusageSize) = 0;
    return TRUE;
}

// FUNCTION: 0x001E1F60
void *_rwResourcesClose(void *instance, RwInt32 offset, RwInt32 size)
{
    RwResourcesEmptyArena();
    _rwResHeapClose(RWRESOURCESGLOBAL(memHeap));
    RwFree(RWRESOURCESGLOBAL(memHeap));
    RWRESOURCESGLOBAL(memHeap) = NULL;
    resourcesModule.numInstances--;
    return instance;
}
