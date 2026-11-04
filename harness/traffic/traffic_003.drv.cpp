// Harness driver for src/traffic/traffic_003.cpp: call sites shaped like the originals.
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "common/conv.h"

unsigned char g_trafficFrozen;          // 0x00649B97
CB3TrafficSystem g_trafficSystem;           // 0x006137E0
static void (*volatile g_fp)();
volatile int g_sink;

CTrafficCar g_trafficCars[254];         // 0x0063DCB0
unsigned char *g_laneCars;              // 0x00649B7C
// 0x1A06F0: this on the stack, ret 4. 0x1A0600: this in EAX.
// esc414: the real (call-free, MATCHing in src/world/trafficmodels.cpp) bodies: the game keeps the loop's zero
// in XMM2 across Unlink/Clear into the inlined FreeRoute (xmmclobber: game sets eax,ecx,edx / xmm0,eax,ecx,edx);
// the g_fp() stand-ins clobbered everything.
void CTrafficCar::Unlink()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficSystem.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficSystem.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == m_49) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}
bool CTrafficRoute::Clear()
{
    CTrafficCar *self = (CTrafficCar *)this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = GetTrafficPath(m_path);
    if (self->ahead != 0xFF)
        GetTrafficCar(self->ahead)->behind = self->behind;
    if (self->behind != 0xFF)
        GetTrafficCar(self->behind)->ahead = self->ahead;
    else
        path->firstCar = self->ahead;
    int count = path->curve.m_table->count;
    int start = (int)m_30;
    if (start >= count)
        start = count - 1;
    for (int i = start; i >= 0; i--) {
        if (laneCars[path->laneBase + i] != self->m_49)
            break;
        if (self->behind != 0xFF)
            laneCars[path->laneBase + i] = self->behind;
        else
            laneCars[path->laneBase + i] = 0xFF;
    }
    int j = path->curve.m_table->count - 1;
    if (laneCars[path->laneBase + j] == self->m_49)
        laneCars[path->laneBase + j] = 0xFF;
    for (j--; j >= 0; j--) {
        if (laneCars[path->laneBase + j] == self->m_49)
            laneCars[path->laneBase + j] = laneCars[path->laneBase + j + 1];
    }
    self->behind = 0xFF;
    self->ahead = 0xFF;
    self->m_1C = 0.0f;
    return true;
}
// 0x1A3970: this in ESI, car in EAX, flags on the stack, ret 4.
void CB3TrafficSystem::ReleaseCar(CB3TrafficVehicle *car, bool flags)
{
    CONV_STACK(flags);
    g_sink = car->m_index;
    g_fp();
    g_sink = (int)this + flags;
    g_sink = (int)this;
}
// 0x1A3A80: this in ECX (a shift count asks for it), route in EAX.
void CB3TrafficSystem::FreeRoute(CTrafficCar *route) { g_sink = ((CTrafficRoute *)route)->m_49 << (int)this; g_fp(); }

// Data read by Setup (0x1A7210) and InitalisePosition (0x1A7600).
CTrafficFrame g_trafficFrames[64];                      // 0x00642C10
extern const float g_trafficTypeLean[16];
extern const int g_trafficModelTab[0x2C * 4];
const float g_trafficTypeLean[16] = { 0.2f };           // 0x003A5E74
const int g_trafficModelTab[0x2C * 4] = { 0 };          // 0x004795E8
unsigned char g_trafficScriptLock;                      // 0x00649B99
CB3TrafficVehicle *g_trafficScriptDriver;                  // 0x00739C68
void *volatile harness_escape[] = { g_trafficFrames, &g_trafficScriptLock, &g_trafficScriptDriver };

// 0x1A2B20 (the caller of Setup) and 0x1A6B40 (the caller of InitalisePosition).
extern "C" __declspec(dllexport) bool HarnessEntrySetup(CB3TrafficVehicle *d, int type, int a2)
{
    return d->Setup(type, a2);
}
extern "C" __declspec(dllexport) void HarnessEntryPlace(CB3TrafficVehicle *d)
{
    d->InitalisePosition();
}

// 0x1a2641 (CB3TrafficSystem::Update): this=EDI.
extern "C" __declspec(dllexport) void HarnessEntryTrailer(CB3TrafficVehicle *d)
{
    d->UpdateTrailerPosition();
}

// 0x1a2610 (CB3TrafficSystem::Update): driver in EAX, racers and count pushed.
// The caller keeps its loop counter in EDI, so the driver cannot arrive in EDI (the callee gets EAX).
extern "C" __declspec(dllexport) void HarnessEntryUpdate(CB3TrafficVehicle **drivers, int n, CTrafficRacer *racers, int count)
{
    for (int i = 0; i < n; i++)
        drivers[i]->Update(racers, count);
}

// 0x1a6e25 (CB3TrafficVehicle::Update): the driver is in EDI. A second caller keeps Drive out of line.
extern "C" __declspec(dllexport) void HarnessEntryDrive(CB3TrafficVehicle *d)
{
    d->Drive();
}

// 0x1a6dc4: mov ecx,edi; call
extern "C" __declspec(dllexport) void HarnessEntry(CB3TrafficVehicle *d)
{
    if (d->m_route->m_state)
        d->Remove();
}
