// Stand-ins: the event tables, the vehicle database and profile_001's 0x1E1A0.
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "common/conv.h"
#include "common/pin.h"

extern const CgsID  g_events[kNumEvents] = { 1 };
static const CgsID  s_group[4] = { 2 };
extern const CgsID *const g_eventGroups[kNumEventGroups] = { s_group };
extern const int    g_eventGroupSizes[kNumEventGroups] = { 3 };
extern const int    g_eventKinds[kNumEvents] = { 4 };
extern const signed char g_eventRank[kNumEvents] = { 5 };
extern const CgsID  g_trackVariants[kNumTrackVariants] = { 6 };
extern const CgsID  g_courses[kNumCourses + 2] = { 7 };
int  g_courseEventCount[kNumCourses];
char g_eventUnlocked[kNumEvents];
CVehicleDb *g_vehicleDb;

static void (*volatile g_fp)();
static volatile int g_s;

// 0x1E1A0: best=ECX, profile and event on the stack, callee-pop.
struct SProfileRecord;
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event)
{
    CONV_STACK(profile);
    CONV_STACK(event);
    g_s = 1 << best;
    g_fp();
    return g_s == (int)profile + event;
}
