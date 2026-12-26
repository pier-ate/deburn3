// Stand-ins for CAwardTracker::Credit 0x1994D0 (src/score/score.cpp, mvploop82): its callees and data.
#include "core/inobject.h"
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

#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[2])  // 0x007397C8
extern int g_takedownPoints;
extern int g_revengePoints;
extern int g_aftertouchPoints;
extern int g_takedownSlamPoints;
extern float g_takedownChainWindowA;
extern float g_takedownChainWindowB;
int   g_takedownChainPoints[8] = { 300, 500, 750, 1000, 1500, 2000, 2500, 3000 };
extern const unsigned char g_slamMessages[];
struct STakedownZone { int trackA, trackB; unsigned char msg, sectionMin, sectionMax, pad[5]; };
extern const STakedownZone g_takedownZones[];
struct STakedownCar { int region, variant, idA, idB, msg, pad; };
extern const STakedownCar g_takedownCars[];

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
