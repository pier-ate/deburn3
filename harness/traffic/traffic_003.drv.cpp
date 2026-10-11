// Harness driver for src/traffic/traffic_003.cpp: call sites shaped like the originals.
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "common/conv.h"

unsigned char g_trafficFrozen;          // 0x00649B97
CTrafficWorld g_trafficWorld;           // 0x006137E0
static void (*volatile g_fp)();
volatile int g_sink;

// 0x1A06F0: this on the stack, ret 4.
void CTrafficCar::Unlink() { CONV_STACK_THIS(); g_fp(); g_sink = ((CTrafficRoute *)this)->m_45; }
// 0x1A0600: this in EAX.
bool CTrafficRoute::Clear() { g_sink = m_49; g_fp(); return true; }
// 0x1A3970: this in ESI, car in EAX, flags on the stack, ret 4.
void CTrafficWorld::ReleaseCar(CTrafficDriver *car, bool flags)
{
    CONV_STACK(flags);
    g_sink = car->m_index;
    g_fp();
    g_sink = (int)this + flags;
    g_sink = (int)this;
}
// 0x1A3A80: this in ECX (a shift count asks for it), route in EAX.
void CTrafficWorld::FreeRoute(CTrafficCar *route) { g_sink = ((CTrafficRoute *)route)->m_49 << (int)this; g_fp(); }

// Data read by Setup (0x1A7210) and InitalisePosition (0x1A7600).
CTrafficFrame g_trafficFrames[64];                      // 0x00642C10
extern const float g_trafficTypeLean[16];
extern const int g_trafficModelTab[0x2C * 4];
const float g_trafficTypeLean[16] = { 0.2f };           // 0x003A5E74
const int g_trafficModelTab[0x2C * 4] = { 0 };          // 0x004795E8
unsigned char g_trafficScriptLock;                      // 0x00649B99
CTrafficDriver *g_trafficScriptDriver;                  // 0x00739C68
void *volatile harness_escape[] = { g_trafficFrames, &g_trafficScriptLock, &g_trafficScriptDriver };

// 0x1A2B20 (the caller of Setup) and 0x1A6B40 (the caller of InitalisePosition).
extern "C" __declspec(dllexport) bool HarnessEntrySetup(CTrafficDriver *d, int type, int a2)
{
    return d->Setup(type, a2);
}
extern "C" __declspec(dllexport) void HarnessEntryPlace(CTrafficDriver *d)
{
    d->InitalisePosition();
}

// 0x1a2641 (CB3TrafficSystem::Update): this=EDI.
extern "C" __declspec(dllexport) void HarnessEntryTrailer(CTrafficDriver *d)
{
    d->UpdateTrailerPosition();
}

// 0x1a2610 (CB3TrafficSystem::Update): driver in EAX, racers and count pushed.
// The caller keeps its loop counter in EDI, so the driver cannot arrive in EDI (the callee gets EAX).
extern "C" __declspec(dllexport) void HarnessEntryUpdate(CTrafficDriver **drivers, int n, CTrafficRacer *racers, int count)
{
    for (int i = 0; i < n; i++)
        drivers[i]->Update(racers, count);
}

// 0x1a6e25 (CTrafficDriver::Update): the driver is in EDI. A second caller keeps Drive out of line.
extern "C" __declspec(dllexport) void HarnessEntryDrive(CTrafficDriver *d)
{
    d->Drive();
}

// 0x1a6dc4: mov ecx,edi; call
extern "C" __declspec(dllexport) void HarnessEntry(CTrafficDriver *d)
{
    if (d->m_route->m_state)
        d->Remove();
}
