// Harness driver for src/fx/fx_002.cpp (racer score tags).
#include "fx/racertags.h"
#include "fx/fxtypes.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "game/eventrequest.h"
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "cg1/twod.h"
#include "common/pin.h"
#include "core/conv.h"
#include "app/racetask.h"
#include <stdlib.h>

CRaceObj     g_race;
bool         g_tagsHidden;
unsigned int g_2dBatchCount;

// p419_mix: BreakerAddHit (0x17E150) globals.
int          g_breakerTotals[2];
bool         g_752D80;
float        g_audioTime;
CRaceSetup   g_crashSetup2P;
CRaceState   g_raceState;
CSnapSession *g_session;
C_vt_003B122C g_breakerObj;
char         g_hitCar[0x10];
void *volatile harness_escape[] = { &g_breakerObj, g_breakerTotals, &g_raceState, &g_752D80, &g_audioTime, &g_session, &g_crashSetup2P };

static void (*volatile g_opaque)();
static volatile int g_sink;
bool C_vt_003B122C::Init() { g_opaque(); return true; }   // 0x17D790 (real body in C_vt_003B122C.cpp)
// 0x17E2F0 Draw is the real body (src); its callees:
CViewCamera *g_currentView;
char g_tagText[0x40];
void HudBeginBatch() { g_opaque(); g_sink += 3; }
void Set2DMode(int mode) { g_sink = mode; g_opaque(); g_sink += mode; }          // 0x1C82E0 (mode=ESI)
void Set2DStateB(int index) { g_sink = index + 1; g_opaque(); g_sink += index; } // 0x1C83D0 (index=ESI)
const void *volatile g_qsortBase;
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_qsortBase = base;
    g_sink = (int)n + (int)size;
    g_qsortBase = (const void *)cmp;
    g_opaque();
}
// 0x18EF10 CHudCar::DrawTag: this=ESI, idx=EAX, rest on the stack, ret 0x10.
struct CHudCar { void DrawTag(int idx, void *tags, int money, float scale, bool flag); };
void CHudCar::DrawTag(int idx, void *tags, int money, float scale, bool flag)
{
    CONV_STACK(tags);
    CONV_STACK(money);
    CONV_STACK(scale);
    CONV_STACK(flag);
    g_sink = idx;
    g_opaque();
    g_sink += (int)this;
    ((int *)this)[1] = idx;
    g_opaque();
    ((int *)this)[2] = idx;
    g_sink += (int)this;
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
    // 0x165441: mov ecx,[esi+0x40]; mov eax,0x739C60; call
    BreakerAddHit(&g_breakerObj, g_hitCar + i);
}
