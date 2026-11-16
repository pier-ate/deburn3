// Stand-ins: the course table, unlock flags and two profile_001 helpers.
#include "assets/vehicledb.h"
#include "frontend/randomunlock.h"
#include "common/pin.h"

// g_vehicleIds 0x0039D870: the real table, defined in assets_010.cpp (esc682).
extern const CgsID g_courseIds[10] = { 2 };                // 0x0039DD38
char g_unlocked[kNumUnlockables];                   // 0x0044D068

static void (*volatile g_fp)();
static volatile int g_s1, g_s2;

// 0x1E050: no arguments, returns an int; clobbers like a normal call.
int Func_1E050()
{
    g_fp();
    return g_s1;
}

// 0x1E2B0: three stack arguments, ret 0xC, no this: __stdcall.
struct SProfileRecord;
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x)
{
    g_fp();
    g_s2 = (int)profile + entry + x;
    return g_s2 != 0;
}
PIN_FUNC(Func_1E2B0);
