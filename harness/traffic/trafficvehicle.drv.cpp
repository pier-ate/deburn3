// HARNESS-LINK: /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"

#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (in the 0x60EA00 world object)
// Harness driver for src/traffic/trafficvehicle.cpp: call sites shaped like the originals.
#include "core/inobject.h"
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "common/conv.h"

static void (*volatile g_fp)();
volatile int g_sink;

// 0x1A06F0: this on the stack, ret 4. 0x1A0600: this in EAX.
// esc414: the real (call-free, MATCHing in src/world/trafficsystem.cpp) bodies: the game keeps the loop's zero
// in XMM2 across LeaveLightQueues/LeaveLane into the inlined FreeRoute (xmmclobber: game sets eax,ecx,edx / xmm0,eax,ecx,edx);
// the g_fp() stand-ins clobbered everything.
void CTrafficCar::LeaveLightQueues()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficSystem.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficSystem.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == index) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}
bool CTrafficCar::LeaveLane()
{
    CTrafficCar *self = (CTrafficCar *)this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = GetTrafficPath(this->path);
    if (self->carFollowing != 0xFF)
        GetTrafficCar(self->carFollowing)->carInFront = self->carInFront;
    if (self->carInFront != 0xFF)
        GetTrafficCar(self->carInFront)->carFollowing = self->carFollowing;
    else
        path->firstCar = self->carFollowing;
    int count = path->curve.m_table->count;
    int start = (int)pathParam;
    if (start >= count)
        start = count - 1;
    for (int i = start; i >= 0; i--) {
        if (laneCars[path->laneBase + i] != self->index)
            break;
        if (self->carInFront != 0xFF)
            laneCars[path->laneBase + i] = self->carInFront;
        else
            laneCars[path->laneBase + i] = 0xFF;
    }
    int j = path->curve.m_table->count - 1;
    if (laneCars[path->laneBase + j] == self->index)
        laneCars[path->laneBase + j] = 0xFF;
    for (j--; j >= 0; j--) {
        if (laneCars[path->laneBase + j] == self->index)
            laneCars[path->laneBase + j] = laneCars[path->laneBase + j + 1];
    }
    self->carInFront = 0xFF;
    self->carFollowing = 0xFF;
    self->panicSpeedChange = 0.0f;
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
void CB3TrafficSystem::FreeRoute(CTrafficCar *route) { g_sink = ((CTrafficCar *)route)->index << (int)this; g_fp(); }

// Data read by Setup (0x1A7210) and InitalisePosition (0x1A7600).
extern const float g_trafficTypeLean[16];
#include "physics/vehiclestats.h"
extern const float g_trafficTypeLean[];           // 0x003A5E74
CVehicleStats g_vehicleStats[4];                        // 0x00479560 (+0x88 = the model table's dword 0)
#define g_trafficScriptLock IN_OBJECT(g_world, 0x3b199, unsigned char *)  // 0x00649B99
#define g_trafficScriptDriver IN_OBJECT(g_world, 0x12b268, CB3TrafficVehicle **)  // 0x00739C68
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
    if (d->m_route->mode)
        d->Remove();
}

// ---- the driver of traffic_005.cpp until q2x (tools/filemerge.py) ----
extern unsigned char g_trafficHornCycle;                  // 0x00499D20
extern const float g_trafficDodgeSharpness[];
void *volatile g_pins[] = { &g_worldTime };

// 0x19FFA0 stand-in: this in ECX, t and out on the stack, ret 8.
void CTrafficCar::GetFrame(float t, CTrafficFrame *out)
{
    CONV_STACK(t); CONV_STACK(out);
    // esc405: read this before the opaque call so it stays in ECX (the game's entry register)
    g_sink = 1 << (int)this;   // a shift count takes ECX (R3)
    float m30 = ((CTrafficCar *)this)->pathParam;
    g_sink = ((CTrafficCar *)this)->index;
    g_fp();
    out->m.row[0].x = t + m30;
}

// 0x1a6e20: mov eax,[ebp+0xc]; mov ecx,[ebp+8]; push eax; push ecx; mov eax,edi; call
extern "C" __declspec(dllexport) void HarnessEntry_traffic_005(CB3TrafficVehicle *d, CTrafficRacer *racers, int count)
{
    if (!(d->m_type & 4))
        d->DoTrafficBehaviour(racers, count);
    g_sink = d->m_hornState;
}
