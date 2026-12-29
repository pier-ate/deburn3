// Harness driver for src/fx/crashtags.cpp (racer score tags).
#include "fx/crashtags.h"
#include "fx/fxtypes.h"
#include "audio/soundmgr.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/eventrequest.h"
#include "game/racers.h"
#include "vehicle/snapshotbuffer.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "cg1/twod.h"
#include "common/pin.h"
#include "core/conv.h"
#include "app/racetask.h"
#include <stdlib.h>
#include "render/graphicsmgr.h"

CB3Game     g_game;
unsigned int g_2dBatchCount;

// p419_mix: CrashScoreAddWreck (0x17E150) globals.
CB3CrashScore g_breakerObj;
char         g_hitCar[0x10];
void *volatile harness_escape[] = { &g_breakerObj, g_breakerTotals, &g_raceState, &g_crashSceneActive, &g_audioTime, &g_session, &g_game.crashSetup2P };

static void (*volatile g_opaque)();
static volatile int g_sink;
bool CB3CrashScore::Prepare() { g_opaque(); return true; }   // 0x17D790 (real body in crashcount.cpp)
// 0x17E2F0 Draw is the real body (src); its callees:
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
void HudBeginBatch() { g_opaque(); g_sink += 3; }
void Set2DMode(int mode) { g_sink = mode; g_opaque(); g_sink += mode; }          // 0x1C82E0 (mode=ESI)
void Set2DTextureFilter(int index) { g_sink = index + 1; g_opaque(); g_sink += index; } // 0x1C83D0 (index=ESI)
// qsort (0x2434C0): harness/fx/crashtags.qsort.nogl.cpp (non-LTCG, keeps cdecl; esc353).
// 0x18EF10 CHudCar::DrawTag: this=ESI, idx=EAX, rest on the stack, ret 0x10.
struct CHudCar { void DrawTag(int idx, void *tags, int money, float scale, bool flag); };
void CHudCar::DrawTag(int idx, void *tags, int money, float scale, bool flag)
{
    CONV_STACK(tags);
    CONV_STACK(money);
    CONV_STACK(scale);
    CONV_STACK(flag);
    // idx (EAX in the game) is read before the first call only, so LTCG keeps it in a scratch register (esc353).
    ((int *)this)[1] = idx;
    g_opaque();
    g_sink += (int)this;
    g_opaque();
    ((int *)this)[2] = 1;
    g_sink += (int)this;
}
void Flush2D() { g_opaque(); g_2dBatchCount = 0; }
void HudEndBatch() { g_opaque(); g_sink++; }

char g_worldStub[0x130000];
int (__cdecl *volatile g_compare)(const void *, const void *) = CompareTagDistance;
CTagEntry g_entries[2];

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x1AE531: lea edx,[edi+0x12B260]; push edx; call
    ((CB3CrashScore *)(g_worldStub + 0x12B260 + i))->Render();
    g_sink = g_compare(&g_entries[0], &g_entries[1]);
    // 0x165441: mov ecx,[esi+0x40]; mov eax,0x739C60; call
    CrashScoreAddWreck(&g_breakerObj, g_hitCar + i);
}
