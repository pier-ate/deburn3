// PC port: the Xbox's contiguous ("physical") memory (port/platform/contiguous.cpp).
//
// On the Xbox, GPU memory comes from XPhysicalAlloc / MmAllocateContiguousMemory as a virtual address
// 0x80000000 | physical; D3D resource headers hold the physical address (Data), and code reaches the memory
// through the cached alias 0x80000000 | physical or the write-combined alias 0xF0000000 | physical. Game code
// does all three (src/render/graphicsmgr.cpp `& 0x7FFFFFFF`, `Data | 0x80000000`; src/render/viewrender.cpp
// `pBits | 0xF0000000`; src/cg1/movie/moviectl.cpp `& 0x0FFFFFFF`). The port keeps that memory map: one
// pagefile-backed section mapped at both 0x80000000 and 0xF0000000 (the exe is large-address-aware), physical
// address = offset in the section.
#pragma once

enum : unsigned long {
    PORT_CONTIGUOUS_CACHED = 0x80000000ul,   // the cached alias (what XPhysicalAlloc returns)
    PORT_CONTIGUOUS_WC = 0xF0000000ul,       // the write-combined alias
    PORT_CONTIGUOUS_SIZE = 0x08000000ul,     // 128 MB of "physical" memory (the Xbox has 64)
};

// Memory at the cached alias, `alignment` a power of two (at least 16); NULL when the arena is full.
void *PortContiguousAlloc(unsigned long size, unsigned long alignment);
// Frees a block by any of its addresses (cached, write-combined, or physical); NULL is ignored.
void PortContiguousFree(void *block);
// Physical address <-> cached virtual address. A physical address is below PORT_CONTIGUOUS_SIZE.
// (Pointers go through size_t: MSVC sign-extends a 32-bit pointer cast to a 64-bit integer.)
inline unsigned long PortPhysical(const void *p) { return (unsigned long)(size_t)p & 0x0FFFFFFFul; }
inline void *PortContiguousVirtual(unsigned long physical)
{
    return (void *)(size_t)(physical < PORT_CONTIGUOUS_SIZE ? physical | PORT_CONTIGUOUS_CACHED : physical);
}
