// Stand-in for CB3TrafficVehicle::Remove (0x1A75A0, this=ECX; recursive through the driver at +0x110).
// esc127: shaped like the game's body: a member of a recursive cycle keeps its declared thiscall convention
// (R1), so the stand-in recurses too (the old opaque tail-call body came out this=EAX); it sets the +0x17A flag,
// calls out, recurses on +0x110 and clears +0x174, using this after its calls (EDI in the game).
// Its first call out is a copy of the real ReleaseRoute (0x1A8C30, this=ESI; src/auto/b3_traffic_traffic_003.cpp),
// the second goes to HarnessCallOut (drv.cpp, for ReleaseCar): callees LTCG sees, which clobber XMM0-2 (FreeRoute ->
// CTrafficCar::Reset) but leave XMM3-6 alone, as the game's did; StepLaneSpan keeps its constants there across this call.
#include "world/trafficsystem.h"
void HarnessCallOut();
volatile int g_sinkRemove;
void CB3TrafficVehicle::ReleaseRoute()
{
    if (m_route) {
        ((CTrafficCar *)m_route)->LeaveLightQueues();
        m_route->LeaveLane();
        g_trafficSystem.FreeRoute((CTrafficCar *)m_route);
        m_route = 0;
    }
    if (m_link) {
        m_link = 0;
        m_linkParam = -1.0f;
    }
}
void CB3TrafficVehicle::Remove()
{
    *((unsigned char *)this + 0x17A) |= 1;
    ReleaseRoute();
    CB3TrafficVehicle *next = *(CB3TrafficVehicle **)((char *)this + 0x110);
    if (next && !(*((unsigned char *)this + 0x174) & 2))
        next->Remove();
    HarnessCallOut();
    *((unsigned char *)this + 0x174) = 0;
}
