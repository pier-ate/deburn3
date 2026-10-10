// Stand-ins for the callees of CTrafficDriver::InitalisePosition (0x1A7600) outside this TU.
#include "traffic/trafficcar.h"
#include "world/trafficaxle.h"
#include "common/align.h"

static void (*volatile g_axleFp)();
volatile int g_axleSink;

// 0x19DBF0: this (the axle) in EAX, driver in ECX.
void CTrafficAxle::Attach(const CTrafficDriver *driver)
{
    g_axleSink = (int)this;
    g_axleSink = driver->m_index;
    g_axleFp();
}

// Data read by InitaliseTrailerPosition (0x1A8220, now real source).
#include "game/racers.h"
CRaceState g_raceState;                                 // 0x0073A184
