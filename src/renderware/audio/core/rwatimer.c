/*
 * RenderWare Audio, core: the processor's clock.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses. The order of the instructions
 * (rdtsc, the address in EBX, two stores) is not the compiler's: this is inline assembly in the original.
 */
#include "renderware/audio/rwabase.h"

#define XBOX_CPU_HZ 733333333

typedef struct RwaClock {
    RwUInt32 low;
    RwUInt32 high;
} RwaClock;

#define READ_CLOCK(clock)           \
    __asm { rdtsc }                 \
    __asm { lea ebx, clock }        \
    __asm { mov [ebx], eax }        \
    __asm { mov [ebx + 4], edx }

// GLOBAL: 0x0041B960
static RwaClock startClock = {0};

// FUNCTION: 0x001FC930
RwUInt32 _rwaTimerGetTicks(void)
{
    RwaClock clock;

    READ_CLOCK(clock)
    return clock.low;
}

// FUNCTION: 0x001FC950
RwUInt32 _rwaTimerGetFrequency(void)
{
    return XBOX_CPU_HZ;
}

// FUNCTION: 0x001FC960
RwBool _rwaTimerOpen(void)
{
    READ_CLOCK(startClock)
    return TRUE;
}

// FUNCTION: 0x001FC980
void _rwaTimerClose(void)
{
    RwaClock clock;

    READ_CLOCK(clock)
}
