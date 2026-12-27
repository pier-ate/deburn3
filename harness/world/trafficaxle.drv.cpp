// Harness driver for src/world/trafficaxle.cpp.
#include "world/trafficaxle.h"
#include "traffic/trafficcar.h"
#include "score/scoregate.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_axleSink;
volatile int g_axleSink2;


// 0x1B2230 IntersectSegmentTriangle: the real body (trafficaxle.math001.cpp). The stand-in that was here stored seg and v0,
// so 0x19DDF0's segment escaped; its score then was 9 here and 19 in the whole-program link (i5v). What intersection.cpp needs:
#include "core/vec4init.h"
extern CVec4F g_zeroVec4;                      // 0x4A4240
CVec4 CMoveSegment::RecipExtent() const { CVec4 r; r = to; g_fp(); return r; }     // 0x162350

extern "C" __declspec(dllexport) void HarnessEntry(CB3TrafficVehicle *driver, CTrafficAxle *axle)
{
    // 0x1A778A: mov ecx,esi; mov eax,esi; call / lea eax,[esi+0x30]; call
    CTrafficAxle *axles = (CTrafficAxle *)driver;
    axles[0].Attach(driver);
    axles[1].Attach(driver);
    // 0x1A7E90: mov eax,edi; call 0x19DC60; test al,al
    if (!axle->Advance())
        g_axleSink = 1;
}

// ---- the driver of world_010.cpp until q2x (tools/filemerge.py) ----
volatile int g_followSink;

extern "C" __declspec(dllexport) void HarnessEntry_world_010(CTrafficAxle *axle, CVec4 *target)
{
    // 0x1A7DE8: lea eax,[edi+0x60]; push eax; mov esi,edi; call
    axle->Follow(target);
    axle[1].Follow(target);
}
