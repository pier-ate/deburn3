// Harness driver for src/traffic/traffic_005.cpp: call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// (esc27: the game link's inliner thresholds, T 71 / fcsw 30, minus the +15/+10 a small harness gets)
#include "traffic/trafficcar.h"
#include "common/conv.h"

float          g_worldTime;                         // 0x0060EA20 (in the 0x60EA00 world object)
CTrafficFrame  g_trafficFrames[254];                // 0x00642C10
float          g_trafficRacerDist[6][TRAFFIC_MAX_CARS];  // 0x00647C34
unsigned char  g_trafficHornCycle;                  // 0x00499D20
const float    g_trafficDodgeTime[6] = { 1.0f, 4.0f, 3.0f, 1.5f, 1.5f, 1.5f };
void *volatile g_pins[] = { &g_worldTime };

static void (*volatile g_fp)();
volatile int g_sink;

// 0x19FFA0 stand-in: this in ECX, t and out on the stack, ret 8.
void CTrafficCar::GetFrame(float t, CTrafficFrame *out)
{
    CONV_STACK(t); CONV_STACK(out);
    // esc405: read this before the opaque call so it stays in ECX (the game's entry register)
    g_sink = 1 << (int)this;   // a shift count takes ECX (R3)
    float m30 = ((CTrafficRoute *)this)->m_30;
    g_sink = ((CTrafficRoute *)this)->m_49;
    g_fp();
    out->m.row[0].x = t + m30;
}

// 0x1a6e20: mov eax,[ebp+0xc]; mov ecx,[ebp+8]; push eax; push ecx; mov eax,edi; call
extern "C" __declspec(dllexport) void HarnessEntry(CB3TrafficVehicle *d, CTrafficRacer *racers, int count)
{
    if (!(d->m_type & 4))
        d->DoTrafficBehaviour(racers, count);
    g_sink = d->m_hornState;
}
