// PC port: which release of the game the disc holds (docs/research/pc-port.md "The PAL release").
//
// The port's code is the USA release's, and it finds the game's data at that release's addresses. The European (PAL) release has the
// same data elsewhere; port/platform/palxbe.cpp loads its default.xbe to the addresses the code expects. What the game does
// differently there asks PortIsPal().
#pragma once

#include <stddef.h>

#include <port/xcueval.h>

#ifdef __cplusplus
extern "C" {
#endif

// 1 once the PAL release's default.xbe has been recognised (at start-up, before any of the game's code runs).
int PortIsPal(void);

// A disc path the game asks for -> the file of this release: the USA release starts with American texts, which the PAL disc does
// not have. Returns `name` itself when nothing changes.
const char *PortRegionFile(const char *name);

// The first bytes of a file as they have been read into `buf`: in a PAL text bank the text that only that release has moves to
// the end, so that all others have the numbers that the code uses.
void PortRegionFixRead(void *buf, size_t size);

#ifdef __cplusplus
}

// For port/platform/xbedata.cpp: recognises the file by its SHA-1 (hexadecimal).
bool PortPalRecognise(const char *sha1);
// Fills the Xbox data range from the PAL file: every object at its USA address, its pointers and text numbers put right.
void PortPalLoadData(const unsigned char *file, size_t size, unsigned rangeLo, unsigned rangeHi);
// The results of the PAL file's start-up calculations -> USA addresses.
void PortPalXcu(std::vector<PortXcuWrite> &writes);
#endif
