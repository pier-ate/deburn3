/*
 * RenderWare Audio, core: free lists. The same algorithms as RenderWare Graphics' src/plcore/bamemory.c, in an own copy.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /G6
#include "renderware/audio/rwabase.h"

#define rwaFREELISTDEFAULTALIGNMENT 1
#define rwaFREELISTFIRSTENTRY(fl, block, bitmapSize)                                                            \
    (((RwUInt32)(block) + (bitmapSize) + sizeof(RwLLLink) + (fl)->alignment - 1) & ~((fl)->alignment - 1))

// GLOBAL: 0x0041C588
static RwLinkList allFreeLists = {0};
// GLOBAL: 0x0041C590
static RwaFreeList freeListFreeListMem = {0};
// GLOBAL: 0x0041C5B4
static RwBool freeListsOpen = 0;
// GLOBAL: 0x0041C5B8
static RwaFreeList *freeListFreeList = 0;

/* a free entry of the eight that byte i of the bitmap stands for */
static __forceinline void *ByteAlloc(RwaFreeList *fl, RwLLLink *block, RwUInt32 bitmapSize, RwUInt32 i, RwUInt32 *entriesLeft)
{
    RwUInt8 *bitmap = (RwUInt8 *)(block + 1);
    RwUInt8  bits = bitmap[i];
    RwUInt32 j;

    if (bits != 0xFF) {
        for (j = 0; j < 8 && *entriesLeft > 0; j++, (*entriesLeft)--) {
            RwUInt8 mask = (RwUInt8)(0x80 >> j);

            if (!(bits & mask)) {
                bitmap[i] = (RwUInt8)(bits | mask);
                return (void *)(rwaFREELISTFIRSTENTRY(fl, block, bitmapSize) + (i * 8 + j) * fl->entrySize);
            }
        }
    } else {
        *entriesLeft -= 8;
    }
    return NULL;
}

/* a free entry of the block */
static __forceinline void *BlockAlloc(RwaFreeList *fl, RwLLLink *block, RwUInt32 bitmapSize)
{
    RwUInt32 entriesLeft = fl->entriesPerBlock;
    RwUInt32 i;
    void    *entry = NULL;

    for (i = 0; i < bitmapSize && !entry; i++) {
        entry = ByteAlloc(fl, block, bitmapSize, i, &entriesLeft);
    }
    return entry;
}

// FUNCTION: 0x001FE900
// NONMATCHING: 282 bytes for 291, 51 rows: the game keeps bitmapSize in ebx outside the inner loops and on the stack inside, and tests
// entry right after it is computed. The two small functions are a guess: written in place 87 to 101 rows, with them 51 (rwaA).
void *RwaFreeListAlloc(RwaFreeList *fl, RwUInt32 hint)
{
    RwUInt32  bitmapSize = fl->heapSize;
    RwLLLink *cur = rwLinkListGetFirstLLLink(&fl->blockList);
    void     *entry = NULL;

    while (cur != rwLinkListGetTerminator(&fl->blockList) && !entry) {
        entry = BlockAlloc(fl, cur, bitmapSize);
        cur = rwLLLinkGetNext(cur);
    }

    if (!entry) {
        /* every block is full */
        RwLLLink *block = (RwLLLink *)RwaMalloc(
            bitmapSize + sizeof(RwLLLink) + fl->entriesPerBlock * fl->entrySize + fl->alignment, hint);

        if (block) {
            RwUInt8 *bitmap = (RwUInt8 *)(block + 1);

            memset(bitmap, 0, bitmapSize);
            rwLinkListAddLLLink(&fl->blockList, block);
            bitmap[0] = 0x80;
            return (void *)rwaFREELISTFIRSTENTRY(fl, block, bitmapSize);
        }
        return NULL;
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

// FUNCTION: 0x001FEA30
void RwaFreeListFree(RwaFreeList *fl, void *data)
{
    RwUInt32  bitmapSize = fl->heapSize;
    RwLLLink *cur;

    for (cur = rwLinkListGetFirstLLLink(&fl->blockList); cur != rwLinkListGetTerminator(&fl->blockList); cur = rwLLLinkGetNext(cur)) {
        RwUInt32 first = (RwUInt32)(cur + 1) + bitmapSize;

        if ((RwUInt32)data >= first && (RwUInt32)data <= first + fl->entriesPerBlock * fl->entrySize) {
            RwUInt32 index = ((RwUInt32)data - first) / fl->entrySize;
            RwUInt32 byte = index >> 3;
            RwUInt32 bit = index - (byte << 3);
            RwUInt8 *bitmap = (RwUInt8 *)(cur + 1);

            bitmap[byte] = (RwUInt8)(bitmap[byte] & ~(0x80 >> bit));
            rwLinkListRemoveLLLink(cur);
            if (!rwLinkListEmpty(&fl->blockList) && (fl->flags & rwFREELISTFLAGFREEBLOCKS)) {
                if (SumBitmap(bitmap, bitmapSize) == 0) {
                    RwaFree(cur);
                } else {
                    rwLinkListAddLLLink(&fl->blockList, cur);
                }
            } else {
                rwLinkListAddLLLink(&fl->blockList, cur);
            }
            return;
        }
    }
}

// FUNCTION: 0x001FEB10
static void FreeListDestroy(RwaFreeList *fl)
{
    while (!rwLinkListEmpty(&fl->blockList)) {
        RwLLLink *block = rwLinkListGetFirstLLLink(&fl->blockList);

        rwLinkListRemoveLLLink(block);
        RwaFree(block);
    }
    if (!(fl->flags & rwFREELISTFLAGSTATIC)) {
        if (freeListFreeList != fl && freeListFreeList) {
            RwaFreeListFree(freeListFreeList, fl);
        } else {
            RwaFree(fl);
        }
    }
}

// FUNCTION: 0x001FEB70
void RwaFreeListDestroy(RwaFreeList *fl)
{
    rwLinkListRemoveLLLink(&fl->link);
    FreeListDestroy(fl);
}

// FUNCTION: 0x001FEB90
void _rwaFreeListClose(void)
{
    while (!rwLinkListEmpty(&allFreeLists)) {
        RwaFreeListDestroy(rwLLLinkGetData(rwLinkListGetFirstLLLink(&allFreeLists), RwaFreeList, link));
    }
    RwaFreeListDestroy(freeListFreeList);
    freeListFreeList = NULL;
    freeListsOpen = FALSE;
}

// FUNCTION: 0x001FEBF0
RwaFreeList *RwaFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwUInt32 numBlocksToPreallocate,
                               RwaFreeList *fl, RwUInt32 hint)
{
    RwUInt32 bitmapSize;

    if (!alignment) {
        alignment = rwaFREELISTDEFAULTALIGNMENT;
    }
    if (!fl) {
        if (freeListFreeList) {
            fl = (RwaFreeList *)RwaFreeListAlloc(freeListFreeList, rwMEMHINTDUR_EVENT | rwaID_HEAP);
        } else {
            fl = (RwaFreeList *)RwaMalloc(sizeof(RwaFreeList), hint);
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
        RwLLLink *block = (RwLLLink *)RwaMalloc(
            bitmapSize + sizeof(RwLLLink) + entriesPerBlock * entrySize + alignment, hint);

        if (!block) {
            FreeListDestroy(fl);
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

// FUNCTION: 0x001FED20
RwBool _rwaFreeListOpen(void)
{
    rwLinkListInitialize(&allFreeLists);
    freeListsOpen = TRUE;
    freeListFreeList = RwaFreeListCreate(sizeof(RwaFreeList), 16, 8, 0, &freeListFreeListMem, rwMEMHINTDUR_GLOBAL | rwaID_HEAP);
    if (!freeListFreeList) {
        freeListsOpen = FALSE;
        return FALSE;
    }
    rwLinkListRemoveLLLink(&freeListFreeList->link);
    return TRUE;
}
