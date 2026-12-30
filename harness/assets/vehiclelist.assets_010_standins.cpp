// Stand-ins: the course table, unlock flags and two profile/profile helpers.
#include "assets/progressiondata.h"
#include "frontend/randomunlock.h"
#include "common/pin.h"

// g_crashEventIds 0x0039D870: the real table, defined in assets_010.cpp (esc682).
extern const CgsID g_courseIds[];                // 0x0039DD38

static void (*volatile g_fp)();
static volatile int g_s1, g_s2;

// 0x1E050: no arguments, returns an int; clobbers like a normal call.
int HighestCrashEventRank()
{
    g_fp();
    return g_s1;
}

// 0x1E2B0: three stack arguments, ret 0xC, no this: __stdcall.
struct SProfileRecord;
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int entry, int x)
{
    g_fp();
    g_s2 = (int)profile + entry + x;
    return g_s2 != 0;
}
PIN_FUNC(IsNewCrashEvent);
