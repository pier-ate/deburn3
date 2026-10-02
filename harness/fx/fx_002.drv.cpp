// Harness driver for src/fx/fx_002.cpp (racer score tags).
#include "fx/racertags.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "cg1/twod.h"
#include "common/pin.h"

CRaceObj     g_race;
bool         g_tagsHidden;
unsigned int g_2dBatchCount;

static void (*volatile g_opaque)();
static volatile int g_sink;
// 0x17E2F0 Draw: this=EAX, returns AL.
bool CRacerTags::Draw()
{
    g_sink = (int)this;
    g_opaque();
    return g_sink != 0;
}
void Flush2D() { g_opaque(); g_2dBatchCount = 0; }
void HudEndBatch() { g_opaque(); g_sink++; }

char g_world[0x130000];
int (__cdecl *volatile g_compare)(const void *, const void *) = CompareTagDistance;
CTagEntry g_entries[2];

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x1AE531: lea edx,[edi+0x12B260]; push edx; call
    ((CRacerTags *)(g_world + 0x12B260 + i))->Render();
    g_sink = g_compare(&g_entries[0], &g_entries[1]);
}
