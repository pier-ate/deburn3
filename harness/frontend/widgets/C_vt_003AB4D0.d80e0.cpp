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
    g_d80Sink[7] = course;
    g_d80Clob();
    return g_d80Sink[3] != 0;
}
bool IsEventOnCourse(int event, int region, int course)
{
    CONV_STACK(region);
    CONV_STACK(course);
    g_d80Sink[0] <<= event;     // shift count: event arrives in ECX like the game's
    g_d80Sink[1] = region;
    g_d80Sink[2] = course;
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
// FindEventVehicle 0x157ED0 with FindEvent 0x157E60 inside: the real bodies (integer-only, so LTCG
// sees that callers' XMM registers survive the call; 0xD6D20 keeps its y and alpha across it). esc250, from
// decompdecomp.
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 2 };    // 0x0039E778 (.rdata)
static int FindEventD80(CgsID id)
{
    for (int e = 0; e < kNumEvents; e++) {
        CgsID entry = g_events[e];
        if (entry < kNumEventGroups) {
            for (int i = 0; i < g_eventGroupSizes[entry]; i++) {
                if (g_eventGroups[entry][i] == id)
                    return e;
            }
        } else if (entry == id) {
            return e;
        }
    }
    return -1;
}
CVehicle *FindEventVehicle(int event)
{
    CONV_STACK(event);
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CVehicle *veh = &cls->vehicles[v];
                if (FindEventD80(veh->info->id) == event)
                    return veh;
            }
        }
    }
    return 0;
}
PIN_FUNC(FindEventVehicle);
#include "../../../src/cg1/valuedb/valuedb_001.cpp"   // CgsIDToString 0x1AECC0 (the real body)
