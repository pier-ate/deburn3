/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/bamemory.c: the memory functions and the free lists.
 *
 * A free list hands out entries of one size from blocks. A block is a link, a bitmap of its used entries (first entry = top
 * bit of the first byte), and the entries behind it at the list's alignment.
 *
 * The game starts the engine with rwENGINEINITNOFREELISTS (graphicsmgr.cpp): RwFreeListAlloc and RwFreeListFree are then badevice.c's
 * wrappers around RwMalloc and RwFree, and the lists are created but never get a block.
 */
#include "renderware/rwcore.h"
#include <stdlib.h>
#include <string.h>

// GLOBAL: 0x0036C9D8
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/bamemory.c#2 $";

#define rwFREELISTDEFAULTALIGNMENT 4

/* the first entry of a block: behind the link and the bitmap, aligned */
#define rwFREELISTFIRSTENTRY(fl, block, bitmapSize)                                                     \
    (((RwUInt32)(block) + (bitmapSize) + (fl)->alignment + sizeof(RwLLLink) - 1) & ~((fl)->alignment - 1))

// GLOBAL: 0x003C0B60
static RwBool freeListsEnabled = TRUE;
// GLOBAL: 0x0041AC30
static RwLinkList allFreeLists = {{NULL, NULL}};     /* (= 0: the compiler keeps the order of initialised variables only) */
// GLOBAL: 0x0041AC38
static RwFreeList freeListFreeListStorage = {0};
// GLOBAL: 0x0041AC5C
static RwBool freeListsOpen = FALSE;
// GLOBAL: 0x0041AC60
static RwFreeList *freeListFreeList = NULL;           /* the list heads of the other free lists come from here */

/* FALSE: new free lists get no blocks in advance */
// FUNCTION: 0x001E0970
void _rwFreeListEnable(RwBool enable)
{
    freeListsEnabled = enable;
}

// FUNCTION: 0x001E0980
static void FreeListFree(RwFreeList *fl)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&fl->blockList);

    while (cur != rwLinkListGetTerminator(&fl->blockList)) {
        rwLinkListRemoveLLLink(cur);
        RwFree(cur);
        cur = rwLinkListGetFirstLLLink(&fl->blockList);
    }
    if (!(fl->flags & rwFREELISTFLAGSTATIC)) {
        if (freeListFreeList != fl && freeListFreeList) {
            RwFreeListFree(freeListFreeList, fl);
        } else {
            RwFree(fl);
        }
    }
}

// FUNCTION: 0x001E09E0
RwBool RwFreeListDestroy(RwFreeList *fl)
{
    rwLinkListRemoveLLLink(&fl->link);
    FreeListFree(fl);
    return TRUE;
}

// FUNCTION: 0x001E0A10
void *_rwFreeListAllocReal(RwFreeList *fl, RwUInt32 hint)
{
    RwUInt32  bitmapSize = fl->heapSize;
    RwLLLink *cur = rwLinkListGetFirstLLLink(&fl->blockList);
    RwLLLink *end = rwLinkListGetTerminator(&fl->blockList);
    void     *entry = NULL;

    while (cur != end && !entry) {
        RwUInt32 entriesLeft = fl->entriesPerBlock;
        RwUInt8 *bitmap = (RwUInt8 *)(cur + 1);
        RwUInt32 i, j;

        for (i = 0; i < bitmapSize; i++) {
            RwUInt8 bits = bitmap[i];

            if (bits != 0xFF) {
                for (j = 0; j < 8 && entriesLeft > 0; j++, entriesLeft--) {
                    RwUInt8 mask = (RwUInt8)(0x80 >> j);

                    if (!(bits & mask)) {
                        bitmap[i] |= mask;
                        entry = (void *)(rwFREELISTFIRSTENTRY(fl, cur, bitmapSize) + (i * 8 + j) * fl->entrySize);
                        break;
                    }
                }
            } else {
                entriesLeft -= 8;
            }
            if (entry) {
                break;
            }
        }
        cur = rwLLLinkGetNext(cur);
    }

    if (!entry) {
        /* every block is full */
        RwLLLink *block = (RwLLLink *)RwMalloc(
            bitmapSize + sizeof(RwLLLink) + fl->entriesPerBlock * fl->entrySize + fl->alignment - 1, hint);
        RwUInt8 *bitmap;

        if (!block) {
            return NULL;
        }
        bitmap = (RwUInt8 *)(block + 1);
        memset(bitmap, 0, bitmapSize);
        rwLinkListAddLLLink(&fl->blockList, block);
        bitmap[0] = 0x80;
        entry = (void *)rwFREELISTFIRSTENTRY(fl, block, bitmapSize);
    }
    return entry;
}

static __inline RwUInt32 SumBitmap(const RwUInt8 *bitmap, RwUInt32 size)
{
    RwUInt32 sum = 0;
    RwUInt32 i;

    for (i = 0; i < size; i++) {
        sum += bitmap[i];
    }
    return sum;
}

/* `first` is up to alignment - 1 bytes in front of the real first entry; an entry is at least as long as the alignment, so the division
   drops the difference. `bitmap` has to be set after `byte`: the other order gives other registers */
// FUNCTION: 0x001E0B40
RwFreeList *_rwFreeListFreeReal(RwFreeList *fl, void *pData)
{
    RwUInt32  bitmapSize = fl->heapSize;
    RwLLLink *end = rwLinkListGetTerminator(&fl->blockList);
    RwLLLink *cur;

    for (cur = rwLLLinkGetNext(end); cur != end; cur = rwLLLinkGetNext(cur)) {
        RwUInt32 first = (RwUInt32)(cur + 1) + bitmapSize;

        if ((RwUInt32)pData >= first && (RwUInt32)pData <= first + fl->entriesPerBlock * fl->entrySize) {
            RwUInt32 index = ((RwUInt32)pData - first) / fl->entrySize;
            RwUInt32 byte = index >> 3;
            RwUInt32 bit = index - (byte << 3);
            RwUInt8 *bitmap = (RwUInt8 *)(cur + 1);

            bitmap[byte] = (RwUInt8)(bitmap[byte] & ~(0x80 >> bit));
            if (fl->flags & rwFREELISTFLAGFREEBLOCKS) {
                if (SumBitmap(bitmap, bitmapSize) == 0) {
                    rwLinkListRemoveLLLink(cur);
                    RwFree(cur);
                }
            }
            return fl;
        }
    }
    return NULL;
}

/* Gives the blocks without used entries back. The result is not what was freed: it counts one entry for each block */
// FUNCTION: 0x001E0BF0
RwInt32 RwFreeListPurge(RwFreeList *fl)
{
    RwUInt32  bitmapSize = fl->heapSize;
    RwLLLink *end = rwLinkListGetTerminator(&fl->blockList);
    RwLLLink *cur = rwLinkListGetFirstLLLink(&fl->blockList);
    RwInt32   freed = 0;

    while (cur != end) {
        RwUInt8  *bitmap = (RwUInt8 *)(cur + 1);
        RwLLLink *next;

        rwLinkListRemoveLLLink(cur);
        next = rwLLLinkGetNext(cur);
        if (SumBitmap(bitmap, bitmapSize) == 0) {
            RwFree(cur);
            freed++;
        } else {
            rwLinkListAddLLLink(&fl->blockList, cur);
        }
        cur = next;
    }
    return freed * fl->entrySize;
}

/* calls the callback for every entry in use; NULL if there is no memory for the copy of a block's bits */
// FUNCTION: 0x001E0C80
RwFreeList *RwFreeListForAllUsed(RwFreeList *fl, RwFreeListCallBack fpCallBack, void *pData)
{
    RwUInt32  bitmapSize = fl->heapSize;
    RwLLLink *cur = rwLinkListGetFirstLLLink(&fl->blockList);

    while (cur != rwLinkListGetTerminator(&fl->blockList)) {
        RwLLLink *next;
        RwUInt32  i, j;
        /* a callback may free its entry, and with it the block: work on a copy */
        RwUInt8 *bitmap = (RwUInt8 *)RwMalloc(bitmapSize, rwMEMHINTDUR_FUNCTION);

        if (!bitmap) {
            return NULL;
        }
        memcpy(bitmap, cur + 1, bitmapSize);
        next = rwLLLinkGetNext(cur);
        for (i = 0; i < bitmapSize; i++) {
            RwUInt32 bits = bitmap[i];

            if (bits) {
                for (j = 0; j < 8; j++) {
                    if (bits & (RwUInt8)(0x80 >> j)) {
                        fpCallBack((void *)(rwFREELISTFIRSTENTRY(fl, cur, bitmapSize) + (i * 8 + j) * fl->entrySize), pData);
                    }
                }
            }
        }
        RwFree(bitmap);
        cur = next;
    }
    return fl;
}

// FUNCTION: 0x001E0D80
RwInt32 RwFreeListPurgeAllFreeLists(void)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&allFreeLists);
    RwInt32   freed = 0;

    while (cur != rwLinkListGetTerminator(&allFreeLists)) {
        RwInt32 num = RwFreeListPurge(rwLLLinkGetData(cur, RwFreeList, link));

        if (num > 0) {
            freed += num;
        }
        cur = rwLLLinkGetNext(cur);
    }
    return freed;
}

/* the C library's functions behind the interface with a hint (names as in 3.7); the linker kept RenderWare Audio's equal function for this one */
// EXTERN: 0x001FEDE0
static void *HMalloc(size_t size, RwUInt32 hint)
{
    return malloc(size);
}

// FUNCTION: 0x001E0DC0
static void *HRealloc(void *mem, size_t newSize, RwUInt32 hint)
{
    return realloc(mem, newSize);
}

// FUNCTION: 0x001E0DE0
static void *HCalloc(size_t numObj, size_t sizeObj, RwUInt32 hint)
{
    return calloc(numObj, sizeObj);
}

// FUNCTION: 0x001E0E00
RwMemoryFunctions *RwOsGetMemoryInterface(void)
{
    return &RWSRCGLOBAL(memoryFuncs);
}

// FUNCTION: 0x001E0E10
void _rwFreeListClose(void)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&allFreeLists);

    while (cur != rwLinkListGetTerminator(&allFreeLists)) {
        RwFreeListDestroy(rwLLLinkGetData(cur, RwFreeList, link));
        cur = rwLinkListGetFirstLLLink(&allFreeLists);
    }
    RwFreeListDestroy(freeListFreeList);
    freeListFreeList = NULL;
    freeListsOpen = FALSE;
}

// FUNCTION: 0x001E0E70
static RwFreeList *FreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwUInt32 numBlocksToPreallocate,
                                  RwFreeList *fl, RwUInt32 hint)
{
    RwUInt32 bitmapSize;

    if (!freeListsEnabled) {
        numBlocksToPreallocate = 0;
    }
    if (!alignment) {
        alignment = rwFREELISTDEFAULTALIGNMENT;
    }
    if (!fl) {
        if (freeListFreeList) {
            fl = (RwFreeList *)RwFreeListAlloc(freeListFreeList, hint & 0x00FF0000);
        } else {
            fl = (RwFreeList *)RwMalloc(sizeof(RwFreeList), hint & 0x00FF0000);
        }
        if (!fl) {
            return NULL;
        }
        fl->flags = rwFREELISTFLAGFREEBLOCKS;
    } else {
        fl->flags = rwFREELISTFLAGFREEBLOCKS | rwFREELISTFLAGSTATIC;
    }
    entrySize = (entrySize + alignment - 1) & ~(alignment - 1);
    bitmapSize = (RwUInt32)(entriesPerBlock + 7) >> 3;
    fl->entrySize = entrySize;
    fl->entriesPerBlock = entriesPerBlock;
    fl->alignment = alignment;
    fl->heapSize = bitmapSize;
    rwLinkListInitialize(&fl->blockList);
    while (numBlocksToPreallocate > 0) {
        RwLLLink *block = (RwLLLink *)RwMalloc(
            bitmapSize + sizeof(RwLLLink) + entriesPerBlock * entrySize + alignment - 1, hint);

        if (!block) {
            FreeListFree(fl);
            return NULL;
        }
        rwLLLinkInitialize(block);
        rwLinkListAddLLLink(&fl->blockList, block);
        memset(block + 1, 0, bitmapSize);
        numBlocksToPreallocate--;
    }
    rwLinkListAddLLLink(&allFreeLists, &fl->link);
    return fl;
}

// FUNCTION: 0x001E0FB0
RwFreeList *RwFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwUInt32 hint)
{
    return FreeListCreate(entrySize, entriesPerBlock, alignment, 1, NULL, hint);
}

// FUNCTION: 0x001E0FD0
RwFreeList *RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                                                RwInt32 numBlocksToPreallocate, RwFreeList *inPlaceSpaceForFreeListStruct,
                                                RwUInt32 hint)
{
    return FreeListCreate(entrySize, entriesPerBlock, alignment, numBlocksToPreallocate, inPlaceSpaceForFreeListStruct, hint);
}

// FUNCTION: 0x001E1000
void _rwMemoryClose(void)
{
    _rwFreeListClose();
}

// FUNCTION: 0x001E1010
RwBool _rwFreeListOpen(void)
{
    rwLinkListInitialize(&allFreeLists);
    freeListsOpen = TRUE;
    freeListFreeList = FreeListCreate(sizeof(RwFreeList), 16, 4, 0, &freeListFreeListStorage, rwMEMHINTDUR_GLOBAL);
    if (!freeListFreeList) {
        freeListsOpen = FALSE;
        return FALSE;
    }
    rwLinkListRemoveLLLink(&freeListFreeList->link);        /* _rwFreeListClose destroys it after all the others */
    return TRUE;
}

// FUNCTION: 0x001E1070
RwBool _rwMemoryOpen(const RwMemoryFunctions *memFuncs)
{
    if (!_rwFreeListOpen()) {
        return FALSE;
    }
    if (memFuncs) {
        RWSRCGLOBAL(memoryFuncs) = *memFuncs;
    } else {
        RWSRCGLOBAL(memoryFuncs).rwmalloc = HMalloc;
        RWSRCGLOBAL(memoryFuncs).rwfree = free;
        RWSRCGLOBAL(memoryFuncs).rwrealloc = HRealloc;
        RWSRCGLOBAL(memoryFuncs).rwcalloc = HCalloc;
    }
    return TRUE;
}
