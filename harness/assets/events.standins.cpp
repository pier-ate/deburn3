// Stand-ins: the event tables, the vehicle database and profile/profile's 0x1E1A0.
#include "assets/events.h"
#include "assets/progressiondata.h"
#include "common/conv.h"
#include "common/pin.h"
extern const int g_eventGroupSizes[kNumEventGroups];
extern const signed char g_eventRank[kNumEvents];
extern const CgsID  g_trackVariants[kNumTrackVariants] = { 6 };

static void (*volatile g_fp)();
static volatile int g_s;

// 0x1E1A0: best=ECX, profile and event on the stack, callee-pop.
struct SProfileRecord;
bool __stdcall IsNewRace(int best, SProfileRecord *profile, int event)
{
    CONV_STACK(profile);
    CONV_STACK(event);
    g_s = 1 << best;
    g_fp();
    return g_s == (int)profile + event;
}
