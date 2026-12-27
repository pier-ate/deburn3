/*
 * RenderWare Audio, core: the lowest bit of a number.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

/* the upper bytes of the result are not cleared: callers may only use it as a shift count or a byte */
// FUNCTION: 0x001FFF00
RwUInt8 _rwaLowestBit(RwUInt32 value)
{
    RwUInt8 bit;

    for (bit = 0; bit < 32; bit++) {
        if (value & (1 << bit)) {
            break;
        }
    }
    return bit;
}
