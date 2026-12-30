// deburn3 web build: the Xbox's contiguous ("physical") memory (port/web/platform/contiguous.cpp). The native build
// maps one section at 0x80000000 and 0xF0000000 (port/include/port/contiguous.h); WebAssembly linear memory cannot
// alias, so here the "physical" address of a block IS its linear address, and the two aliases the game forms
// (graphicsmgr.cpp `Data | 0x80000000`, viewrender.cpp `pBits | 0xF0000000`) are taken back by web overrides of those
// two statements (tools/webbuild.py WEB_SUBST). The game's `& 0x7FFFFFFF` / `& 0x0FFFFFFF` (resource Register,
// moviectl, radialblur, staticworld) leave such addresses unchanged because the whole linear memory stays below
// 0x10000000 (256 MB: tools/webbuild.py links with a fixed memory of that size). docs/research/pc-port-web.md
// "Memory map".
#pragma once

enum : unsigned long {
    PORT_CONTIGUOUS_CACHED = 0,           // no alias bit: the address itself
    PORT_CONTIGUOUS_WC = 0,
    PORT_CONTIGUOUS_SIZE = 0x07000000ul,  // 112 MB arena (the Xbox has 64 MB in all)
};

void *PortContiguousAlloc(unsigned long size, unsigned long alignment);
void PortContiguousFree(void *block);
inline unsigned long PortPhysical(const void *p) { return (unsigned long)(size_t)p & 0x0FFFFFFFul; }
inline void *PortContiguousVirtual(unsigned long physical) { return (void *)(size_t)physical; }
