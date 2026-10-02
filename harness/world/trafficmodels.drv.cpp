// Harness driver for src/world/trafficmodels.cpp.
#include "world/trafficnet.h"

static void (*volatile g_fp)();
volatile int g_sink;
unsigned char g_edgeBits[0x100];
CTrafficWorld g_trafficWorld;
CTrafficCar g_trafficCars[8];
CTrafficFrame g_trafficFrames[8];

void CTrafficCar::GetFrame(float t, CTrafficFrame *out) { g_sink = (int)t + (int)this; g_fp(); g_sink = (int)out; }

char g_trafficFrozen2;
char g_driverMgr[0x100];
void RestartDriver(void *mgr, CTrafficDriver *car) { g_fp(); g_sink = (int)mgr + (int)car; g_fp(); g_sink += (int)car; }
int (*volatile g_cmp)(const void *, const void *);

extern "C" __declspec(dllexport) void HarnessEntry(CTrafficCar *c, CTrafficDriver *d, int side, unsigned short idx)
{
    c->UpdateFrame();
    c->Reset();
    g_sink += g_trafficWorld.RandomLane();
    g_trafficWorld.PopPending();
    g_trafficWorld.AdvanceRouteCursor();
    g_sink += g_trafficWorld.TestEdgeBit(side, idx);
    g_trafficWorld.QueuePending(d);
    g_trafficWorld.QueueRemoved(d);
    c->Unlink();
    g_trafficWorld.FreeRoute(c);
    g_trafficWorld.ReleaseCar(d, side != 0);
    g_cmp = CompareByFloat4;
    g_cmp = CompareByKeyByte9;
}
