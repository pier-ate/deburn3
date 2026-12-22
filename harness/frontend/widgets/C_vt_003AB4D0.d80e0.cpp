// Stand-ins for src/frontend/widgets/C_vt_003AB4D0.cpp 0xD80E0 (p384_fron): IsOnCourse (region=EAX, entry=ECX,
// course on the stack), FindVehicle, the real assets_011.cpp and the const tables the loops read (raw storage keeps the loads).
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
CVehicle *FindVehicle(int index)
{
    CONV_STACK(index);
    g_d80Sink[5] = index;
    g_d80Clob();
    return (CVehicle *)g_d80Sink[6];
}
PIN_FUNC(FindVehicle);
// h12w: the real assets_011.cpp for IsEventOnCourse 0x158080, GetEventType 0x158340 and FindEventVehicle 0x157ED0.
// None of them writes memory in the game, so 0xD6D20 keeps numGroups in a stack slot over its event loop and
// XMM registers over the calls (esc250); the old opaque stand-ins hid both. The functions that other harness files
// of this TU define are renamed out of the way.
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 2 };    // 0x0039E778 (.rdata)
extern const int g_eventKinds[kNumEvents] = { 2, 1 };              // 0x0039E180 (.rdata)
#define GetRegionCourseStatus GetRegionCourseStatus_Unused
#define GetEventTrack GetEventTrack_Unused
#define GetEventCourse GetEventCourse_Unused
#define EventKindText EventKindText_Unused
#define GetEventMember GetEventMember_Unused
CgsID GetEventTrack(CgsID event);
int GetEventCourse(int event, int region);
#include "../../../src/assets/assets_011.cpp"
#undef GetRegionCourseStatus
#undef GetEventTrack
#undef GetEventCourse
#undef EventKindText
#undef GetEventMember
#include "../../../src/cg1/valuedb/valuedb_001.cpp"   // CgsIDToString 0x1AECC0 (the real body)
