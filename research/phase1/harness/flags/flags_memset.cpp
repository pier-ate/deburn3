// Flags case: memset intrinsic (rep stosd) on a global, followed by field stores.
// 0x5FF80: desc in EDX, returns a pointer to the global object in EAX. Some fields cleared by
// the memset are cleared again afterwards; the compiler keeps those stores.
// TARGET 0x0005ff80 ?CreateTracker@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif
#include <string.h>

struct CDesc { char pad[0x14]; int used; char pad2[0x80 - 0x18]; int a; int b; };
struct CTrackerState
{
    int   f00, f04, f08, f0c;          // +0x00 .. +0x0C (object +0x08 .. +0x14)
    char  pad0[0x70 - 0x10];
    int   f70;                         // +0x70
    char  pad1[0xa0 - 0x74];
    int   fa0;                         // +0xA0
    char  pad2[0x1b0 - 0xa4];
};
struct CTracker { int vtbl, id; CTrackerState s; };

CTracker g_tracker;                    // 0x4D4290

NOINL CTracker *CreateTracker(CDesc *d)
{
    memset(&g_tracker.s, 0, sizeof(g_tracker.s));
    d->used = 1;
    g_tracker.s.fa0 = 1;
    g_tracker.s.f08 = d->a;
    g_tracker.s.f0c = d->b;    // read before the zero stores, but its store is sunk below them
    g_tracker.s.f70 = 0;
    g_tracker.s.f00 = 0;
    g_tracker.s.f04 = 0;
    return &g_tracker;
}

CDesc g_desc[2];
CTracker *volatile g_out;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 3)
        g_out = CreateTracker(&g_desc[i]);
    else
        g_out = 0;
}
