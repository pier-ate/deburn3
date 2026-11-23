// PC port: RenderWare driver/xbox/xbmemory.c -- the driver's video-memory manager (contiguous XPhysicalAlloc
// blocks carved into texture / vertex memory). Only its start-up and shutdown are ported so far: the free lists
// of its bookkeeping records.
#include "xbdriver.h"

#include <xtl.h>

static RwFreeList s_blockRecords;     // RW 0x0041AD94: 0x10-byte records of the blocks handed out
static RwFreeList s_arenaRecords;     // RW 0x0041AD70: 0x10-byte records of the physical arenas
static RwFreeList s_freeRecords12;    // RW 0x0041AD28: 0x0C-byte records
static RwFreeList s_freeRecords16;    // RW 0x0041AD4C: 0x10-byte records
struct XbArena { RwUInt32 physical; RwUInt32 size; XbArena *next; RwUInt32 pad; };
static void *s_blockList;             // RW 0x0041ADB8
static XbArena *s_arenaList;          // RW 0x0041ADBC

// RW 0x001E3B40 _rwXbMemoryOpen
RwBool _rwXbMemoryOpen()
{
    const RwUInt32 hint = 0x40411;
    RwFreeListCreateAndPreallocateSpace(0x10, 0x100, 4, 1, &s_blockRecords, hint);
    RwFreeListCreateAndPreallocateSpace(0x10, 0x80, 4, 1, &s_arenaRecords, hint);
    RwFreeListCreateAndPreallocateSpace(0x0C, 0x155, 4, 1, &s_freeRecords12, hint);
    RwFreeListCreateAndPreallocateSpace(0x10, 0x100, 4, 1, &s_freeRecords16, hint);
    return 1;
}

// RW 0x001E4120 _rwXbMemoryClose (the 0x001E3EC0 defragment / release pass is not ported: nothing is allocated
// through this manager yet)
void _rwXbMemoryClose()
{
    while (s_blockList) {
        void *next = ((void **)s_blockList)[2];
        RwFreeListFree(&s_blockRecords, s_blockList);
        s_blockList = next;
    }
    while (s_arenaList) {
        XbArena *next = s_arenaList->next;
        if (s_arenaList->physical)   // the Xbox stores the physical address and frees its 0x80000000 alias
            XPhysicalFree((void *)(size_t)s_arenaList->physical);
        RwFreeListFree(&s_arenaRecords, s_arenaList);
        s_arenaList = next;
    }
    RwFreeListDestroy(&s_arenaRecords);
    RwFreeListDestroy(&s_blockRecords);
    RwFreeListDestroy(&s_freeRecords12);
}
