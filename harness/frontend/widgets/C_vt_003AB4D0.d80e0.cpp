// Stand-ins for src/frontend/widgets/C_vt_003AB4D0.cpp 0xD80E0 (p384_fron): IsOnCourse (region=EAX, entry=ECX,
// course on the stack), IsEventOnCourse (event=ECX, region and course on the stack), FindVehicle,
// FindEventVehicle (cdecl), and the const tables the loops read (raw storage keeps the loads).
#include "frontend/C_vt_003AB4D0.h"
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "frontend/randomunlock.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_d80Clob)();
static volatile int g_d80Sink[8];
char g_unlocked[kNumUnlockables];
char g_eventUnlocked[kNumEvents];
void *volatile g_d80Esc[] = { g_unlocked, g_eventUnlocked };
extern "C" unsigned __int64 g_trackVariantsStorage[40];
unsigned __int64 g_trackVariantsStorage[40] = { 1, 2 };
#pragma comment(linker, "/alternatename:?g_trackVariants@@3QB_KB=_g_trackVariantsStorage")
void *volatile g_d80EscTv[] = { g_trackVariantsStorage };

static void __fastcall D80Sink(int a, int b) { g_d80Sink[0] = a + b; }
PIN_FUNC(D80Sink);
bool IsOnCourse(int region, int entry, int course)
{
    CONV_STACK(course);
    g_d80Sink[1] = region;
    g_d80Sink[2] = entry;
    g_d80Clob();
    return g_d80Sink[3] != 0;
}
bool IsEventOnCourse(int event, int region, int course)
{
    CONV_STACK(region);
    CONV_STACK(course);
    g_d80Sink[0] <<= event;     // shift count: event arrives in ECX like the game's
    g_d80Clob();
    return g_d80Sink[4] != 0;
}
CVehicle *FindVehicle(int index)
{
    CONV_STACK(index);
    g_d80Sink[5] = index;
    g_d80Clob();
    return (CVehicle *)g_d80Sink[6];
}
PIN_FUNC(FindVehicle);
CVehicle *FindEventVehicle(int event)
{
    CONV_STACK(event);
    g_d80Sink[6] = event;
    g_d80Clob();
    return (CVehicle *)g_d80Sink[7];
}
PIN_FUNC(FindEventVehicle);
#include "../../../src/cg1/valuedb/valuedb_001.cpp"   // CgsIDToString 0x1AECC0 (the real body)
