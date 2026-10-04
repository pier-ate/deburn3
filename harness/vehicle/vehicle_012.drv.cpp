// Harness driver for src/vehicle/vehicle_012.cpp.
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"

struct CHudCar;
void __stdcall DrawHudCarTags(void *arg);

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
void *volatile harness_escape[] = { &g_breakerState, &g_session, &g_tracker, &g_hudCarCount, g_hudCars, &g_2dState8F, &g_2dBatchCount };

// 0x1AE570: add edi,0x126b50; push edi; call
extern "C" __declspec(dllexport) void HarnessEntry(void *arg)
{
    DrawHudCarTags(arg);
}
