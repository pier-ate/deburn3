// Harness driver for src/world/world_009.cpp.
#include "world/trafficaxle.h"
#include "traffic/trafficcar.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_axleSink;
volatile int g_axleSink2;

CTrafficPath   g_trafficPaths[64];
CB3TrafficVehicle g_trafficDrivers[16];

// 0x1B2230: seg=EAX, v0=ECX, five stack arguments, caller-pop.
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v)
{
    CONV_STACK(v1); CONV_STACK(v2); CONV_STACK(t); CONV_STACK(u); CONV_STACK(v);
    g_axleSink = (int)seg;
    g_axleSink2 = (int)v0;
    g_fp();
    *t = 0.5f;
    *u = 0.25f;
    *v = 0.25f;
    g_axleSink = (int)v1 + (int)v2;
    return g_axleSink != 0;
}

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
