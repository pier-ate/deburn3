// PC port: RenderWare src/plcore/bamemory.c -- the engine's memory functions and free lists.
//
// A free list hands out fixed-size entries from blocks of `entriesPerBlock`; each block starts with its link and a
// used-entry bitmap, then the (aligned) entries. RwEngineInit's flag bit 0 (the game passes 1) turns free lists
// off: RwFreeListAlloc / Free then become plain RwMalloc / RwFree of one entry (RW 0x001DAC00 / 0x001DAC10), and
// creating a list preallocates nothing.
#include "../rwport.h"

#include <stdlib.h>

// The game reads the engine's malloc/free slots directly under these names (src/render/render_007.cpp,
// src/cg1/audio/audioengine.cpp ..: RwMalloc / RwFree as macros). Kept equal to memoryFuncs.rwmalloc / rwfree.
extern void *(*g_onlineAlloc)(int size, int flags);   // 0x007593D4 = RwEngineInstance->memoryFuncs.rwmalloc
extern void (*g_onlineFree)(void *mem);                // 0x007593D8 = RwEngineInstance->memoryFuncs.rwfree
void *(*g_onlineAlloc)(int size, int flags);
void (*g_onlineFree)(void *mem);

static RwBool s_freeListsEnabled = 1;      // RW 0x003C0B60
static RwLinkList s_freeListList;          // RW 0x0041AC30: every free list
static RwFreeList *s_freeListFreeList;     // RW 0x0041AC60: the free list RwFreeList structs come from
static RwBool s_freeListOpen;              // RW 0x0041AC5C

// RW 0x001E0970 _rwFreeListEnable
void _rwFreeListEnable(RwBool enable) { s_freeListsEnabled = enable; }

static inline RwUInt8 *BlockEntries(RwFreeList *fl, RwLLLink *block)
{
    size_t p = (size_t)block + sizeof(RwLLLink) + fl->heapSize + fl->alignment - 1;
    return (RwUInt8 *)(p & ~(size_t)(fl->alignment - 1));
}
static inline RwUInt8 *BlockBitmap(RwLLLink *block) { return (RwUInt8 *)(block + 1); }

// RW 0x001E0980 (inlined into its callers as _rwFreeListFreeBlocks + struct release)
static void FreeListRelease(RwFreeList *fl)
{
    while (!rwLinkListEmpty(&fl->blockList)) {
        RwLLLink *block = fl->blockList.link.next;
        rwLLLinkRemove(block);
        RwFree(block);
    }
    if (!(fl->flags & rwFREELISTFLAG_STATIC)) {
        if (s_freeListFreeList != fl && s_freeListFreeList)
            RwFreeListFree(s_freeListFreeList, fl);
        else
            RwFree(fl);
    }
}

// RW 0x001E0E70 (the worker behind both create entry points; inPlaceSpace in EAX, alignment in ECX)
static RwFreeList *FreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                                  RwInt32 numBlocksToPreallocate, RwFreeList *fl, RwUInt32 hint)
{
    if (!s_freeListsEnabled)
        numBlocksToPreallocate = 0;
    if (alignment == 0)
        alignment = 4;
    if (!fl) {
        fl = s_freeListFreeList ? (RwFreeList *)RwFreeListAlloc(s_freeListFreeList, hint & 0xFF0000)
                                : (RwFreeList *)RwMalloc(sizeof(RwFreeList), hint & 0xFF0000);
        if (!fl)
            return 0;
        fl->flags = rwFREELISTFLAG_FREEBLOCKS;
    } else {
        fl->flags = rwFREELISTFLAG_FREEBLOCKS | rwFREELISTFLAG_STATIC;
    }
    fl->entrySize = (entrySize + alignment - 1) & ~(alignment - 1);
    fl->entriesPerBlock = entriesPerBlock;
    fl->alignment = alignment;
    fl->heapSize = (entriesPerBlock + 7) >> 3;
    rwLinkListInitialize(&fl->blockList);
    for (; numBlocksToPreallocate > 0; numBlocksToPreallocate--) {
        RwLLLink *block = (RwLLLink *)RwMalloc(fl->entrySize * entriesPerBlock + fl->heapSize + sizeof(RwLLLink) +
                                               alignment - 1, hint);
        if (!block) {
            FreeListRelease(fl);
            return 0;
        }
        rwLinkListAddLLLink(&fl->blockList, block);
        memset(BlockBitmap(block), 0, fl->heapSize);
    }
    rwLinkListAddLLLink(&s_freeListList, &fl->link);
    return fl;
}

// RW 0x001E0FB0 RwFreeListCreate
extern "C" RwFreeList *RwFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                                        RwUInt32 hint)
{
    return FreeListCreate(entrySize, entriesPerBlock, alignment, 1, 0, hint);
}

// RW 0x001E0FD0 RwFreeListCreateAndPreallocateSpace
extern "C" RwFreeList *RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock,
                                                           RwInt32 alignment, RwInt32 numBlocksToPreallocate,
                                                           RwFreeList *inPlaceSpace, RwUInt32 hint)
{
    return FreeListCreate(entrySize, entriesPerBlock, alignment, numBlocksToPreallocate, inPlaceSpace, hint);
}

// RW 0x001E09E0 RwFreeListDestroy
extern "C" RwBool RwFreeListDestroy(RwFreeList *fl)
{
    rwLLLinkRemove(&fl->link);
    FreeListRelease(fl);
    return 1;
}

// RW 0x001E0A10 _rwFreeListAllocReal (RWSRCGLOBAL(memoryAlloc) with free lists on)
static void *FreeListAlloc(RwFreeList *fl, RwUInt32 hint)
{
    for (RwLLLink *block = fl->blockList.link.next; block != &fl->blockList.link; block = block->next) {
        RwUInt8 *bitmap = BlockBitmap(block);
        RwUInt32 left = fl->entriesPerBlock;
        for (RwUInt32 byte = 0; byte < fl->heapSize; byte++) {
            if (bitmap[byte] == 0xFF) {
                left -= 8;
                continue;
            }
            for (RwUInt32 bit = 0; bit < 8 && left; bit++, left--) {
                RwUInt8 mask = (RwUInt8)(0x80 >> bit);
                if (!(bitmap[byte] & mask)) {
                    bitmap[byte] |= mask;
                    return BlockEntries(fl, block) + (byte * 8 + bit) * fl->entrySize;
                }
            }
        }
    }
    RwLLLink *block = (RwLLLink *)RwMalloc(fl->entriesPerBlock * fl->entrySize + fl->alignment + 7 + fl->heapSize,
                                           hint);
    if (!block)
        return 0;
    memset(BlockBitmap(block), 0, fl->heapSize);
    rwLinkListAddLLLink(&fl->blockList, block);
    BlockBitmap(block)[0] = 0x80;
    return BlockEntries(fl, block);
}

// RW 0x001E0B40 _rwFreeListFreeReal
static RwFreeList *FreeListFree(RwFreeList *fl, void *mem)
{
    for (RwLLLink *block = fl->blockList.link.next; block != &fl->blockList.link; block = block->next) {
        RwUInt8 *first = BlockEntries(fl, block);
        if ((RwUInt8 *)mem < first || (RwUInt8 *)mem > first + fl->entriesPerBlock * fl->entrySize)
            continue;
        RwUInt32 index = (RwUInt32)((RwUInt8 *)mem - first) / fl->entrySize;
        BlockBitmap(block)[index >> 3] &= (RwUInt8)~(0x80 >> (index & 7));
        if (fl->flags & rwFREELISTFLAG_FREEBLOCKS) {
            RwUInt32 used = 0;
            for (RwUInt32 i = 0; i < fl->heapSize; i++)
                used += BlockBitmap(block)[i];
            if (used == 0) {
                rwLLLinkRemove(block);
                RwFree(block);
            }
        }
        return fl;
    }
    return 0;
}

// RW 0x001DAC00 / 0x001DAC10: free lists off, one RwMalloc / RwFree per entry
static void *NoFreeListAlloc(RwFreeList *fl, RwUInt32 hint) { return RwMalloc(fl->entrySize, hint); }
static RwFreeList *NoFreeListFree(RwFreeList *fl, void *mem)
{
    RwFree(mem);
    return fl;
}

// Chosen by RwEngineInit (src/badevice.cpp).
void _rwMemorySelectFreeListFunctions(RwBool useFreeLists)
{
    RWSRCGLOBAL(memoryAlloc) = useFreeLists ? FreeListAlloc : NoFreeListAlloc;
    RWSRCGLOBAL(memoryFree) = useFreeLists ? FreeListFree : NoFreeListFree;
}
RwBool _rwMemoryFreeListsInUse() { return RWSRCGLOBAL(memoryAlloc) == FreeListAlloc; }

// RW 0x001E0C80 RwFreeListForAllUsed
extern "C" RwFreeList *RwFreeListForAllUsed(RwFreeList *fl, RwFreeListCallBack fpCallBack, void *data)
{
    for (RwLLLink *block = fl->blockList.link.next; block != &fl->blockList.link;) {
        RwLLLink *next = block->next;   // the callback may free the block
        RwUInt8 *bitmap = (RwUInt8 *)RwMalloc(fl->heapSize, rwMEMHINTDUR_FUNCTION);
        if (!bitmap)
            return 0;
        memcpy(bitmap, BlockBitmap(block), fl->heapSize);
        for (RwUInt32 byte = 0; byte < fl->heapSize; byte++)
            for (RwUInt32 bit = 0; bit < 8; bit++)
                if (bitmap[byte] & (0x80 >> bit))
                    fpCallBack(BlockEntries(fl, block) + (byte * 8 + bit) * fl->entrySize, data);
        RwFree(bitmap);
        block = next;
    }
    return fl;
}

// RW 0x001E1010 _rwFreeListOpen (the free list of free lists)
static RwBool FreeListOpen()
{
    rwLinkListInitialize(&s_freeListList);
    s_freeListOpen = 1;
    s_freeListFreeList = 0;
    static RwFreeList space;     // RW 0x0041AC38: in place, nothing preallocated (no allocator is set yet)
    RwFreeList *fl = FreeListCreate(sizeof(RwFreeList), 16, 4, 0, &space, rwMEMHINTDUR_GLOBAL);
    if (!fl) {
        s_freeListOpen = 0;
        return 0;
    }
    rwLLLinkRemove(&fl->link);   // not listed among the lists it serves
    s_freeListFreeList = fl;
    return 1;
}

// RW 0x001E0E10 _rwMemoryClose (destroys every free list, then the free list of free lists)
void _rwMemoryClose()
{
    while (!rwLinkListEmpty(&s_freeListList)) {
        RwFreeList *fl = (RwFreeList *)((RwUInt8 *)s_freeListList.link.next - offsetof(RwFreeList, link));
        rwLLLinkRemove(&fl->link);
        FreeListRelease(fl);
    }
    RwFreeList *self = s_freeListFreeList;
    s_freeListFreeList = 0;
    FreeListRelease(self);
    s_freeListOpen = 0;
}

static void *DefaultMalloc(size_t size, RwUInt32) { return malloc(size); }                       // RW 0x001FEDE0
static void DefaultFree(void *mem) { free(mem); }
static void *DefaultRealloc(void *mem, size_t size, RwUInt32) { return realloc(mem, size); }      // RW 0x001E0DC0
static void *DefaultCalloc(size_t n, size_t size, RwUInt32) { return calloc(n, size); }          // RW 0x001E0DE0

// RW 0x001E1070 _rwMemoryOpen
RwBool _rwMemoryOpen(const RwMemoryFunctions *memFuncs)
{
    if (!FreeListOpen())
        return 0;
    if (memFuncs) {
        RWSRCGLOBAL(memoryFuncs) = *memFuncs;
    } else {
        RWSRCGLOBAL(memoryFuncs).rwmalloc = DefaultMalloc;
        RWSRCGLOBAL(memoryFuncs).rwfree = DefaultFree;
        RWSRCGLOBAL(memoryFuncs).rwrealloc = DefaultRealloc;
        RWSRCGLOBAL(memoryFuncs).rwcalloc = DefaultCalloc;
    }
    // port: the game's direct readers of the two slots
    g_onlineAlloc = (void *(*)(int, int))RWSRCGLOBAL(memoryFuncs).rwmalloc;
    g_onlineFree = RWSRCGLOBAL(memoryFuncs).rwfree;
    return 1;
}
