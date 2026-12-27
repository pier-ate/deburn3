/*
 * RenderWare Audio, core: products of more than 32 bits.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

#define LOW31 0x7FFFFFFF

/* one step of the long multiplication. The low halves hold 31 bits, so that a carry shows in the sign. */
#define MULTIPLYSTEP()                  \
    bHigh <<= 1;                        \
    if (b & ~LOW31) {                   \
        bHigh |= 1;                     \
        b &= LOW31;                     \
    }                                   \
    if (a & 1) {                        \
        sumLow += b;                    \
        sumHigh += bHigh;               \
        if (sumLow & ~LOW31) {          \
            sumHigh++;                  \
            sumLow &= LOW31;            \
        }                               \
    }

// FUNCTION: 0x001FFE80
void _rwaMultiply64(RwUInt32 a, RwUInt32 b, RwUInt32 *high, RwUInt32 *low)
{
    RwUInt32 sumLow = 0;
    RwUInt32 sumHigh = 0;
    RwUInt32 bHigh = 0;

    while (a & ~1) {
        MULTIPLYSTEP()
        a >>= 1;
        b <<= 1;
    }
    MULTIPLYSTEP()
    *high = sumHigh >> 1;
    *low = (sumHigh << 31) | sumLow;
}
