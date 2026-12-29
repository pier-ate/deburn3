// Harness driver for src/vehicle/cartags.cpp.
#include "core/inobject.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "game/racers.h"
#include "vehicle/raceposition.h"
#include "audio/sound3d.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "common/pin.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

struct CHudCar { void DrawTag(int idx, void *tags, int money, float scale, bool flag); };
void __stdcall DrawTrafficValues(void *arg);

// DrawTag 0x18EF10's second game site, 0x17E46C in 0x17E2F0 (the first, 0x18EED5, is DrawTrafficValues
// in src): esi = [edi-8], eax = [edi+4], push 0x735550 (a global tag list), money [edi], scale [edi+8]
// (a float from memory, not 0.5), flag 0 (esc156).
char g_tagList735550[0x100];            // 0x00735550
static __declspec(noinline) void DrawTagSite17E46C(char *rec)
{
    (*(CHudCar **)(rec - 8))->DrawTag(*(int *)(rec + 4), g_tagList735550, *(int *)rec, *(float *)(rec + 8), false);
}
void __stdcall DrawRacePositions(CB3RacePosition *results, int view);

#define g_numCrashedTraffic IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_flowCarTags IN_OBJECT(g_world, 0x123490, CHudCar *(*)[8])  // 0x00731E90
bool g_2dZTest;                       // 0x004A1B98
unsigned int g_2dBatchCount;            // 0x004A1B9C
extern "C" {
RwUInt32 g_rwXbRenderState[168];
RwUInt32 g_rwXbRenderStateDirty[168];
RwUInt32 g_rwXbRenderStateList[168];
RwInt32  g_rwXbRenderStateNumDirty;
}

// 0x194200: b=ECX, this=EDX, leaf. Unpinned member (esc295, esc293 rule: the game sets ECX (b) before EDX, so
// EDX is `this`); a pinned __fastcall sink homes the registers.
static int g_fsA, g_fsB;
static void __fastcall FSink(const void *x, const void *y) { g_fsA = (int)x; g_fsB = (int)y; }
PIN_FUNC(FSink);
bool CRaceProgress::IsAheadOf(const CRaceProgress *b) const
{
    FSink(b, this);
    if (state == 3 && b->state == 3)
        return rank < b->rank;
    return lap > b->lap;
}

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dBatchCount
void *volatile harness_escape[] = { &g_raceState, g_slotCars, &g_crashScore, &g_session, &g_carViewer, &g_numCrashedTraffic, g_flowCarTags, &g_2dZTest,
    &g_graphicsManager.m_currentView };           // m46x: its address is taken in the game's program: the loads through it stay behind the matrix copy (0x18F060)

// 0x1AE570: add edi,0x126b50; push edi; call. esc160: the game's caller 0x1AE340 realigns (`and esp,-8`)
// and aligns for this call; a provider like it gives DrawTrafficValues its aligned entry.
static __declspec(noinline) void DrawTrafficValuesFromProvider(void *arg)
{
    ALIGN_PROVIDER();
    DrawTrafficValues(arg);
}
extern "C" __declspec(dllexport) void HarnessEntry(void *arg, int view)
{
    DrawTrafficValuesFromProvider(arg);
    DrawTagSite17E46C((char *)arg + 8);
    DrawRacePositions((CB3RacePosition *)arg, view);          // 0x1AE548: push results; mov eax,ebx
}
