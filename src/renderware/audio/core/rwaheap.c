/*
 * RenderWare Audio, core: heaps of pages, for objects of different sizes with one alignment.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /G6
#include "renderware/audio/rwabase.h"

#define rwaHEAPFLAGSTATIC 1

// GLOBAL: 0x0041C558
static RwLinkList allHeaps = {0};
// GLOBAL: 0x0041C560
static RwaFreeList heapFreeList = {0};
// GLOBAL: 0x0041C584
static RwBool heapsOpen = 0;

// FUNCTION: 0x001FE550
RwBool _rwaHeapOpen(void)
{
    rwLinkListInitialize(&allHeaps);
    if (RwaFreeListCreate(sizeof(RwaHeap), 8, 8, 0, &heapFreeList, rwMEMHINTDUR_GLOBAL | rwaID_HEAP)) {
        heapsOpen = TRUE;
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FE590
// NONMATCHING: 137 bytes for 139, 56 rows: the same operations and jumps, but nearly every value in another register. place ranks too high:
// it takes eax first, in the game ecx after a temporary; `rwtrace.py --keys place-100` leaves 28 rows. Tried: the search as a function that
// returns the place, the test of one entry as a function, cur->size and cur->next with and without a local, about 450 forms (rwaA).
void *_rwaHeapPageAlloc(RwaHeapPage *page, RwUInt32 size, RwUInt32 alignment)
{
    RwaHeapEntry *cur = page->first;
    RwaHeapEntry *entry;
    RwUInt32      needed = size + sizeof(RwaHeapEntry);

    /* the first place behind an entry where the next one is far enough away */
    do {
        RwaHeapEntry *next = cur->next;

        if ((RwUInt32)next - cur->size - (RwUInt32)cur - sizeof(RwaHeapEntry) >= needed) {
            RwUInt32 end = (RwUInt32)cur + cur->size;
            RwUInt32 place = ((end + 2 * sizeof(RwaHeapEntry) + alignment - 1) & ~(alignment - 1)) - sizeof(RwaHeapEntry);

            if (place + needed <= (RwUInt32)next && place >= end + sizeof(RwaHeapEntry)) {
                entry = (RwaHeapEntry *)place;
                goto found;
            }
        }
        cur = next;
    } while (cur != page->end);
    entry = NULL;

found:
    if (entry) {
        entry->prev = cur;
        entry->next = cur->next;
        if (entry->next != page->end) {
            entry->next->prev = entry;
        }
        if (entry->prev != page->end) {
            entry->prev->next = entry;
        }
        entry->size = size;
        return entry + 1;
    }
    return NULL;
}

// FUNCTION: 0x001FE620
void _rwaHeapPageFree(RwaHeapPage *page, void *mem)
{
    RwaHeapEntry *cur = page->first;

    do {
        if ((void *)(cur + 1) == mem) {
            if (cur->prev != page->end) {
                cur->prev->next = cur->next;
            }
            if (cur->next != page->end) {
                cur->next->prev = cur->prev;
            }
            return;
        }
        cur = cur->next;
    } while (cur != page->end);
}

// FUNCTION: 0x001FE660
static RwaHeapPage *HeapPageCreate(RwaHeap *heap)
{
    RwUInt32     size = heap->pageSize;
    RwaHeapPage *page = (RwaHeapPage *)RwaMalloc(size, rwMEMHINTDUR_EVENT | rwaID_HEAP);

    if (page) {
        page->first = &page->start;
        page->end = (RwaHeapEntry *)((RwUInt8 *)page + size);
        page->first->size = 0;
        page->first->prev = NULL;
        page->first->next = page->end;
        rwLinkListAddLLLink(&heap->pages, &page->link);
        return page;
    }
    return NULL;
}

// FUNCTION: 0x001FE6B0
void RwaHeapDestroy(RwaHeap *heap)
{
    while (!rwLinkListEmpty(&heap->pages)) {
        RwLLLink *page = rwLinkListGetFirstLLLink(&heap->pages);

        rwLinkListRemoveLLLink(page);
        RwaFree(page);
    }
    rwLinkListRemoveLLLink(&heap->link);
    if (!(heap->flags & rwaHEAPFLAGSTATIC)) {
        RwaFreeListFree(&heapFreeList, heap);
    }
}

// FUNCTION: 0x001FE710
void *RwaHeapAlloc(RwaHeap *heap, RwUInt32 size)
{
    RwLLLink    *cur = rwLinkListGetFirstLLLink(&heap->pages);
    void        *mem = NULL;
    RwaHeapPage *page;

    while (cur != rwLinkListGetTerminator(&heap->pages)) {
        mem = _rwaHeapPageAlloc((RwaHeapPage *)cur, size, heap->alignment);
        cur = rwLLLinkGetNext(cur);
        if (mem) {
            break;
        }
    }
    if (!mem) {
        page = HeapPageCreate(heap);
        if (page) {
            return _rwaHeapPageAlloc(page, size, heap->alignment);
        }
    }
    return mem;
}

// FUNCTION: 0x001FE770
void RwaHeapFree(RwaHeap *heap, void *mem)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&heap->pages);

    while (cur != rwLinkListGetTerminator(&heap->pages)) {
        if ((RwUInt32)mem > (RwUInt32)cur && (RwUInt32)mem < (RwUInt32)cur + heap->pageSize) {
            RwaHeapPage *page = (RwaHeapPage *)cur;

            _rwaHeapPageFree(page, mem);
            if (page->first->next == page->end) {
                /* the page is empty; the heap keeps one */
                rwLinkListRemoveLLLink(cur);
                if (rwLinkListEmpty(&heap->pages)) {
                    rwLinkListAddLLLink(&heap->pages, cur);
                } else {
                    RwaFree(page);
                }
            }
            return;
        }
        cur = rwLLLinkGetNext(cur);
    }
}

// FUNCTION: 0x001FE7E0
void _rwaHeapClose(void)
{
    while (!rwLinkListEmpty(&allHeaps)) {
        RwaHeapDestroy(rwLLLinkGetData(rwLinkListGetFirstLLLink(&allHeaps), RwaHeap, link));
    }
    RwaFreeListDestroy(&heapFreeList);
    heapsOpen = FALSE;
}

// FUNCTION: 0x001FE820
RwaHeap *RwaHeapCreate(RwInt32 entrySize, RwInt32 entriesPerPage, RwInt32 alignment, RwUInt32 numPages, RwaHeap *heap)
{
    if (!heap) {
        heap = (RwaHeap *)RwaFreeListAlloc(&heapFreeList, rwMEMHINTDUR_EVENT | rwaID_HEAP);
        if (!heap) {
            return NULL;
        }
        heap->flags = 0;
    } else {
        heap->flags = rwaHEAPFLAGSTATIC;
    }
    heap->alignment = alignment;
    heap->pageSize = entriesPerPage * (sizeof(RwaHeapEntry) + entrySize) + sizeof(RwaHeapPage) + alignment;
    rwLinkListInitialize(&heap->pages);
    rwLinkListAddLLLink(&allHeaps, &heap->link);
    while (numPages > 0) {
        numPages--;
        if (!HeapPageCreate(heap)) {
            RwaHeapDestroy(heap);
            return NULL;
        }
    }
    return heap;
}
