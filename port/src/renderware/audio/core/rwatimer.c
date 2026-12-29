/*
 * PC version of RenderWare Audio's processor clock, whole: the original reads the Xbox's 733 MHz counter with inline assembly (rdtsc) and
 * RenderWare Audio takes that frequency for granted. Here the ticks come from the game's clock (PortQueryPerformanceCounter, which is
 * virtual in scripted runs), at the Xbox's frequency.
 */
#include <xtl.h>
#include "renderware/audio/rwabase.h"

#define XBOX_CPU_HZ 733333333

static unsigned __int64 ReadClock(void)
{
    LARGE_INTEGER count, frequency;

    PortQueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&frequency);
    return (unsigned __int64)(count.QuadPart / frequency.QuadPart) * XBOX_CPU_HZ +
           (unsigned __int64)(count.QuadPart % frequency.QuadPart) * XBOX_CPU_HZ / frequency.QuadPart;
}

// FUNCTION: 0x001FC930
RwUInt32 _rwaTimerGetTicks(void)
{
    return (RwUInt32)ReadClock();
}

// FUNCTION: 0x001FC950
RwUInt32 _rwaTimerGetFrequency(void)
{
    return XBOX_CPU_HZ;
}

// FUNCTION: 0x001FC960
RwBool _rwaTimerOpen(void)
{
    return TRUE;                        /* the original notes the time and never reads it */
}

// FUNCTION: 0x001FC980
void _rwaTimerClose(void)
{
}
