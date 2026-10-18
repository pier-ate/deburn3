// Stand-ins for the callees of CB3TrafficVehicle::InitalisePosition (0x1A7600) outside this TU.
#include "traffic/trafficcar.h"
#include "world/trafficaxle.h"
#include "common/align.h"
#include "core/conv.h"

static void (*volatile g_axleFp)();
volatile int g_axleSink;

// 0x19DBF0: this (the axle) in EAX, driver in ECX.
void CTrafficAxle::Attach(const CB3TrafficVehicle *driver)
{
    g_axleSink = (int)this;
    g_axleSink = driver->m_index;
    g_axleFp();
}

// 0x19DC60: this in EAX, returns bool (UpdateTrailerPosition 0x1A8640).
__declspec(noinline) bool CTrafficAxle::Advance()
{
    g_axleSink = (int)this;
    g_axleFp();
    return g_axleSink != 0;
}

// 0x19DFD0: this in ESI, target on the stack, ret 4.
void CTrafficAxle::Follow(const CVec4 *target)
{
    CONV_STACK(target);
    g_axleFp();
    g_axleSink = m_point;
    g_axleSink = m_path;
    g_axleSink = target->x > 0.0f;
}

// Data read by InitaliseTrailerPosition (0x1A8220, now real source).
#include "game/racers.h"
CRaceState g_raceState;                                 // 0x0073A184
