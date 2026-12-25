// Harness driver for src/ai/ai_002.cpp: call sites shaped like the originals.
#include "ai/aibehaviour.h"
#include "ai/aituning.h"

// Stand-ins for globals owned by other TUs. g_worldTime and g_aiRandom get their addresses
// taken (they are members of larger objects in the game), g_aiTuning doesn't: with it pinned,
// VC reloads m_startTime after the m_aggressionStartDelay load.
float     g_worldTime;                  // 0x0060EA20
CAITuning g_aiTuning;                   // 0x0047A140
extern CRandom g_aiRandom;                   // 0x0047A138
void *volatile g_pins[] = { &g_worldTime, &g_aiRandom, &g_aiTuning };

struct CAITask
{
    char         pad000[4];
    CAIOwner    *owner;                 // +0x04
    char         pad008[0x170 - 8];
    CAIBehaviour behaviour;             // +0x170
};

volatile int g_sink;

// 0x175a25: mov eax,[esi+4]; lea ecx,[esi+0x170]; call
extern "C" __declspec(dllexport) void HarnessEntry(CAITask *t)
{
    if (t->behaviour.Start(t->owner))
        g_sink = 1;
}
