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

struct CHudCar;
void __stdcall DrawHudCarTags(void *arg);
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

// 0x194200: b=ECX, a=EDX, leaf.
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a)
{
    if (a->state == 3 && b->state == 3)
        return a->rank < b->rank;
    return a->lap > b->lap;
}
PIN_FUNC(RaceProgressAhead);

void *volatile harness_escape[] = { &g_raceState, g_slotCars, &g_currentView, &g_breakerState, &g_session, &g_tracker, &g_hudCarCount, g_hudCars, &g_2dState8F, &g_2dBatchCount };

// 0x1AE570: add edi,0x126b50; push edi; call
extern "C" __declspec(dllexport) void HarnessEntry(void *arg, int view)
{
    DrawHudCarTags(arg);
    DrawResultTags((CRaceResults *)arg, view);          // 0x1AE548: push results; mov eax,ebx
}
