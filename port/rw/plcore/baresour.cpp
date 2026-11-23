// PC port: RenderWare src/plcore/baresour.c + resmem.c -- the resources arena (instanced geometry the pipelines
// cache), engine plugin 0x40B. Its size is RwEngineInit's resArenaSize (the game: 16 KB).
#include "../rwport.h"

struct RwResHeap {                 // resmem.c: the arena's heap header
    void *arena;                   // +0x00 the arena block
    void *freeList;                // +0x04 first free chunk (header below)
    void *usedList;                // +0x08
};

struct RwResourcesGlobals {        // 0x28
    RwUInt32 maxSize;              // +0x00
    RwUInt32 currentSize;          // +0x04
    RwUInt32 reusageSize;          // +0x08
    RwResHeap *memHeap;            // +0x0C
    RwLinkList entriesA;           // +0x10 used entries
    RwLinkList entriesB;           // +0x18 free entries
    RwLinkList *freeEntries;       // +0x20 -> entriesB
    RwLinkList *usedEntries;       // +0x24 -> entriesA
};
static_assert(sizeof(RwResourcesGlobals) == 0x28, "RwResourcesGlobals size");

extern RwModuleInfo resModule;   // RW 0x007591D0 (offset), 0x007591D4 (instances)

// RW 0x001E8710 _rwResHeapInit: a heap header at the first 32-byte boundary, one free chunk for the rest
static RwBool ResHeapInit(RwResHeap *heap, RwUInt32 size)
{
    size_t first = ((size_t)heap + 0x27) & ~(size_t)0x1F;
    size_t end = ((size_t)heap + size) & ~(size_t)0x1F;
    RwInt32 freeSize = (RwInt32)(end - first) - 0x20;
    if (freeSize < 0x20)
        return 0;
    RwUInt32 *chunk = (RwUInt32 *)first;
    chunk[0] = (RwUInt32)(size_t)heap;   // owning heap
    chunk[1] = 0;                        // next
    chunk[2] = 0;                        // prev
    chunk[3] = freeSize;                 // size
    chunk[4] = 0;                        // not in use
    heap->arena = chunk;
    heap->freeList = chunk;
    return 1;
}

// RW 0x001E1B80 _rwResourcesInit
static RwBool ResourcesInit(RwResourcesGlobals *g, RwUInt32 size)
{
    if (size == 0) {
        g->memHeap = 0;
    } else {
        g->memHeap = (RwResHeap *)RwMalloc(size, rwMEMHINTDUR_GLOBAL | 0x40B);
        if (!g->memHeap) {
            RWERROR(0x80000013);   // E_RW_NOMEM
            return 0;
        }
        if (!ResHeapInit(g->memHeap, size)) {
            RwFree(g->memHeap);
            RWERROR(0xC);
            return 0;
        }
    }
    rwLinkListInitialize(&g->entriesA);
    rwLinkListInitialize(&g->entriesB);
    g->usedEntries = &g->entriesA;
    g->freeEntries = &g->entriesB;
    g->maxSize = size;
    g->currentSize = 0;
    g->reusageSize = 0;
    return 1;
}

// RW 0x001E1C40 _rwResourcesOpen
void *_rwResourcesOpen(void *instance, RwInt32 offset, RwInt32)
{
    resModule.globalsOffset = offset;
    if (!ResourcesInit((RwResourcesGlobals *)((RwUInt8 *)instance + offset), RWSRCGLOBAL(resArenaInitSize)))
        return 0;
    resModule.numInstances++;
    return instance;
}

// RW 0x001E1CD0: once per frame (RwRasterShowRaster) the entries used in the last frame join the end of the other
// list and the two lists swap roles; the frame's reuse count restarts.
void _rwResourcesSwapLists()
{
    RwResourcesGlobals *g = RwEngineGlobal<RwResourcesGlobals>(resModule.globalsOffset);
    RwLinkList *from = g->freeEntries, *to = g->usedEntries;
    if (!rwLinkListEmpty(from)) {
        RwLLLink *first = from->link.next, *last = from->link.prev, *tail = to->link.prev;
        tail->next = first;
        first->prev = tail;
        last->next = &to->link;
        to->link.prev = last;
        rwLinkListInitialize(from);
    }
    g->usedEntries = from;
    g->freeEntries = to;
    g->reusageSize = 0;
}

// RW 0x001E1F60 _rwResourcesClose (the 0x001E1EA0 entry purge is not ported: nothing instances resources yet)
void *_rwResourcesClose(void *instance, RwInt32, RwInt32)
{
    RwResourcesGlobals *g = RwEngineGlobal<RwResourcesGlobals>(resModule.globalsOffset);
    if (!rwLinkListEmpty(&g->entriesA) || !rwLinkListEmpty(&g->entriesB))
        _rwPortStdTrap("resources purge (0x001E1EA0)");
    if (g->memHeap)
        RwFree(g->memHeap);
    g->memHeap = 0;
    resModule.numInstances--;
    return instance;
}
