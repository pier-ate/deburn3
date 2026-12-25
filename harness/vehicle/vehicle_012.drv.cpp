// Harness driver for src/vehicle/vehicle_012.cpp.
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "game/racers.h"
#include "vehicle/raceresults.h"
#include "audio/sound3d.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "common/pin.h"
#include "common/align.h"

struct CHudCar { void DrawTag(int idx, void *tags, int money, float scale, bool flag); };
void __stdcall DrawHudCarTags(void *arg);

// DrawTag 0x18EF10's second game site, 0x17E46C in 0x17E2F0 (the first, 0x18EED5, is DrawHudCarTags
// in src): esi = [edi-8], eax = [edi+4], push 0x735550 (a global tag list), money [edi], scale [edi+8]
// (a float from memory, not 0.5), flag 0 (esc156).
char g_tagList735550[0x100];            // 0x00735550
static __declspec(noinline) void DrawTagSite17E46C(char *rec)
{
    (*(CHudCar **)(rec - 8))->DrawTag(*(int *)(rec + 4), g_tagList735550, *(int *)rec, *(float *)(rec + 8), false);
}
void __stdcall DrawResultTags(CRaceResults *results, int view);

CBreakerState g_breakerState;           // 0x00739C60
CSnapSession *g_session;                // 0x004D5370
CRaceSetup g_tracker;                   // 0x004D4290
int g_hudCarCount;                      // 0x00731F9C
CHudCar *g_hudCars[8];                  // 0x00731E90
bool g_2dState8F;                       // 0x004A1B98
unsigned int g_2dBatchCount;            // 0x004A1B9C
extern "C" {
RwUInt32 g_rwXbRenderState[168];
RwUInt32 g_rwXbRenderStateDirty[168];
RwUInt32 g_rwXbRenderStateList[168];
RwInt32  g_rwXbRenderStateNumDirty;
}
CRaceState g_raceState;                 // 0x0073A184
CRacerSlotRec g_slotCars[8];            // 0x0064B380
CViewCamera *g_currentView;             // 0x004D6520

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
void *volatile harness_escape[] = { &g_raceState, g_slotCars, &g_breakerState, &g_session, &g_tracker, &g_hudCarCount, g_hudCars, &g_2dState8F,
    &g_currentView };           // m46x: its address is taken in the game's program: the loads through it stay behind the matrix copy (0x18F060)

// 0x1AE570: add edi,0x126b50; push edi; call. esc160: the game's caller 0x1AE340 realigns (`and esp,-8`)
// and aligns for this call; a provider like it gives DrawHudCarTags its aligned entry.
static __declspec(noinline) void DrawHudCarTagsFromProvider(void *arg)
{
    ALIGN_PROVIDER();
    DrawHudCarTags(arg);
}
extern "C" __declspec(dllexport) void HarnessEntry(void *arg, int view)
{
    DrawHudCarTagsFromProvider(arg);
    DrawTagSite17E46C((char *)arg + 8);
    DrawResultTags((CRaceResults *)arg, view);          // 0x1AE548: push results; mov eax,ebx
}
