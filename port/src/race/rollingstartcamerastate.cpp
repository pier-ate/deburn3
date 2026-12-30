// PC port partial override of src/race/rollingstartcamerastate.cpp (docs/research/pc-port.md "Port build": a partial override
// includes the src/ TU through PORT_ORIGINAL_TU). Nothing of the original is replaced.
//
// BeginRollingStart 0x169390 seeds a CRandom from the performance counter's low dword and picks the player flow cameras'
// variant (0..11, CB3PlayerCameraManager +0x408 / +0x448 / +0x488) from it. Its ENTER runs at every race start, so the variant
// decides the race intro's fly-by and the crash cameras. On the console and in normal play it follows the clock.
// Test aid (agent 50, docs/research/port-testing.md "Synchronised intros, turntables and movies"):
// $B3_CRASHSEED=<n> makes that one read return n as its low dword, so a scripted run picks the same variant as the
// original in xemu, where porttest patches the instruction that loads the low dword (0x1693A6 `mov edx,[esp+8]` ->
// `xor edx,edx`: the macro `xemu_crash_seed0`) for n = 0. Unset (normal play), the read is the game's own.
#include <xtl.h>
#include <stdlib.h>

static BOOL WINAPI PortCrashSeedCounter(LARGE_INTEGER *out)
{
    static int s_fixed = -1;
    static unsigned s_seed;
    if (s_fixed < 0) {
        const char *e = getenv("B3_CRASHSEED");
        s_fixed = e && *e ? 1 : 0;
        if (s_fixed)
            s_seed = (unsigned)strtoul(e, NULL, 0);
    }
    BOOL r = PortQueryPerformanceCounter(out);
    if (s_fixed)
        out->LowPart = s_seed;
    return r;
}

#undef QueryPerformanceCounter
#define QueryPerformanceCounter PortCrashSeedCounter
#include PORT_ORIGINAL_TU
#undef QueryPerformanceCounter
#define QueryPerformanceCounter PortQueryPerformanceCounter
