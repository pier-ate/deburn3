/*
 * RenderWare Audio, streams: counters that several threads change.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses. The other operations on them,
 * InterlockedIncrement and InterlockedDecrement, are in line in stream/rwastreameng.c.
 */
#include <xtl.h>

#include "renderware/audio/rwastream.h"

// FUNCTION: 0x00204710
RwInt32 *_rwaCounterInitialize(volatile RwInt32 *counter, RwInt32 value)
{
    InterlockedExchange((LPLONG)counter, value);
    return (RwInt32 *)counter;
}
