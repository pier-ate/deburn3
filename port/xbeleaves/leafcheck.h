// PC port: the XBE leaf functions the data points at and their C versions (port/xbeleaves; tools/portcode.py
// g_portCodeLeaves), and the differential check behind B3_LEAFCHECK=1 (leafcheck.cpp).
#pragma once

struct PortCodeLeaf {
    unsigned va, size, flags;
    unsigned globals[4];   // data the leaf touches: address | size << 24 | (randomise in the check) << 31
};
extern "C" const PortCodeLeaf g_portCodeLeaves[];   // 0-terminated

enum {
    LEAF_EAX = 1,   // writes EAX (the result; else the leaf returns nothing)
    LEAF_TSC = 2,   // reads the time-stamp counter
    LEAF_ECX = 4,   // reads ECX (thiscall / fastcall)
    LEAF_X87 = 8,
};

// port/platform/xbedata.cpp: the copy of a leaf's XBE bytes (B3_LEAFCHECK / B3_LEAFCOPY only, else 0) and the
// port function the code-pointer table binds to an Xbox address (kind: tools/portcode.py's, 0 = none)
void *PortLeafCopy(unsigned va);
const void *PortCodeFunction(unsigned va, unsigned *kind);

// Runs every leaf's XBE copy and its C version on the same generated inputs and compares; prints a line per leaf
// and returns the number that differ (or could not be tested).
int PortLeafCheck();
