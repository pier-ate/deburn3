// Stand-ins for CAwardTracker::Credit 0x1994D0 (src/score/score.cpp, mvploop82): its callees and data.
#include "common/conv.h"
#include "common/pin.h"
#include "camera/tracktables.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "world/worldstream.h"

extern volatile int g_sinkCredit;
volatile int g_sinkCredit;
extern void (*volatile g_fpCredit)();
void (*volatile g_fpCredit)();

CWorldStream g_worldStreams[2];
CB3TrafficSystem g_trafficSystem;
CB3TrafficVehicle g_trafficDrivers[2];
int   g_takedownPoints = 1000;
int   g_revengePoints = 350;
int   g_aftertouchPoints = 150;
int   g_takedownSlamPoints = 250;
float g_takedownChainWindowA = 1.0f;
float g_takedownChainWindowB = 30.0f;
int   g_takedownChainPoints[8] = { 300, 500, 750, 1000, 1500, 2000, 2500, 3000 };
extern const unsigned char g_slamMessages[5] = { 0xAA, 0xAB, 0xAC, 0xAD, 0xAE };
struct STakedownZone { int trackA, trackB; unsigned char msg, sectionMin, sectionMax, pad[5]; };
extern const STakedownZone g_takedownZones[67] = { { 1, 2, 0xB1, 0, 4 } };
struct STakedownCar { int region, variant, idA, idB, msg, pad; };
extern const STakedownCar g_takedownCars[8] = { { 1, -1, 2, 3, 0xB3, 0 } };

// 0x19CEE0 (this=ECX, slot=ESI)
int CWorldStream::SectionOfB(int slot)
{
    // esc356: `g_sinkCredit <<= (int)this; g_fpCredit(); g_sinkCredit += slot; g_fpCredit(); return
    // g_sinkCredit + slot;` gives the game's this=ECX, slot=ESI (conv SAME). w49c re-measured it: 0x1994D0 436 -> 375
    // and 0x198E60 unchanged (14), so it is the body now (the one-call form puts slot on the stack).
    g_sinkCredit <<= (int)this;
    g_fpCredit();
    g_sinkCredit += slot;
    g_fpCredit();
    return g_sinkCredit + slot;
}

// 0x158640 (cdecl)
int FindTrackIndex(CgsID id)
{
    CONV_STACK(id);
    g_sinkCredit = (int)id;
    g_sinkCredit += (int)(id >> 32);        // the game's compare reads both dwords (esc w49c: conv probe said stack[+4] only)
    g_fpCredit();
    return g_sinkCredit;
}

// 0x1586A0 (index=EAX)
int GetTrackRegion(int index)
{
    g_sinkCredit = index;
    g_fpCredit();
    return g_sinkCredit;
}

void *volatile harness_escape_credit[] = { &g_takedownPoints, &g_revengePoints, &g_aftertouchPoints, &g_takedownSlamPoints,
                                           g_takedownChainPoints, g_worldStreams, &g_trafficSystem, g_trafficDrivers };
