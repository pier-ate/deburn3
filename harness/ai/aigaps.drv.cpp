// Harness driver for src/ai/aigaps.cpp: call sites shaped like the originals.
#include "ai/cargap.h"
#include "game/racers.h"

struct CAITarget
{
    char        pad00[0x38];
    float       gap0;                   // +0x38
    float       gap1;                   // +0x3C
    char        pad40[0x44 - 0x40];
    CRacer     *self;                   // +0x44
    CRacer     *other;                  // +0x48
};

// 0x16a7ef: mov ecx,[esi+0x48]; mov eax,[esi+0x44]; call; movss [esi+0x3c],xmm0
extern "C" __declspec(dllexport) void HarnessEntry(CAITarget *t)
{
    if (t->other) {
        t->gap1 = CarGapAhead(t->self, t->other);
    }
}

volatile int g_sink;

// 0x1734C0 (aiplanner.cpp) reads the table; without a reader the linker drops it.
extern const int kiRankSlack[7];
extern "C" __declspec(dllexport) int HarnessEntrySlack(int mode) { return kiRankSlack[mode]; }

// 0x170951: mov eax,esi; call; test al,al; jne
extern "C" __declspec(dllexport) void HarnessEntry2(CRacer *d)
{
    if (!d->HasFullPhysics())
        g_sink = 1;
}
