// PC port: RenderWare driver/xbox/xbmemory.c -- the driver's video-memory manager (contiguous XPhysicalAlloc
// blocks carved into texture / vertex memory). Only its start-up and shutdown are ported so far: the free lists
// of its bookkeeping records.
#include "xbdriver.h"

#include <xtl.h>
#include <port/contiguous.h>

extern RwFreeList s_blockRecords;    // RW 0x0041AD94: 0x10-byte records of the blocks handed out
extern RwFreeList s_arenaRecords;     // RW 0x0041AD70: 0x10-byte records of the physical arenas
extern RwFreeList s_freeRecords12;    // RW 0x0041AD28: 0x0C-byte records
extern RwFreeList s_freeRecords16;    // RW 0x0041AD4C: 0x10-byte records
struct XbArena { RwUInt32 physical; RwUInt32 size; XbArena *next; RwUInt32 pad; };
extern void *s_blockList;             // RW 0x0041ADB8
extern XbArena *s_arenaList;          // RW 0x0041ADBC

// RW 0x001E41B0 / 0x001E3BD0: allocate / free a block of video memory (texture and palette memory).
// PORT REPLACEMENT: the Xbox manager carves contiguous XPhysicalAlloc arenas into blocks (best fit, the free
// blocks in a size-ordered list at 0x0041ADB8, the arenas at 0x0041ADBC), returns the block's physical address
// and keeps its address and size in the 8 bytes in front of it (read through the 0x80000000 alias). The port takes
// each block straight from its contiguous memory (port/include/port/contiguous.h); the result is the block's
// physical address, as on the Xbox (0 when there is no room).
RwUInt32 _rwXbVideoMemoryAlloc(RwUInt32 size, RwUInt32 alignment)
{
    return PortPhysical(PortContiguousAlloc(size, alignment));
}
void _rwXbVideoMemoryFree(RwUInt32 physical)
{
    if (physical)
        PortContiguousFree(PortContiguousVirtual(physical));
}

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
