/*
 * RenderWare Audio, core: reading values of the other byte order.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

// FUNCTION: 0x001FFD80
// NONMATCHING: 125 bytes for 118, 24 rows: how the bytes of cases 2 and 4 are put together, shifts or a union (rwa1)
void _rwaSwapEndian(void *dst, const void *src, RwInt32 size)
{
    switch (size) {
    case 1: {
        RwUInt8 *out = *(RwUInt8 **)dst;

        *out = *(const RwUInt8 *)src;
        out++;
        *(RwUInt8 **)dst = out;
        break;
    }
    case 2: {
        const RwUInt8 *in = (const RwUInt8 *)src;
        RwUInt16       value = (RwUInt16)((in[0] << 8) | in[1]);
        RwUInt16      *out = *(RwUInt16 **)dst;

        *out = value;
        out++;
        *(RwUInt16 **)dst = out;
        break;
    }
    case 4: {
        RwUInt32  in = *(const RwUInt32 *)src;
        RwUInt32 *out = *(RwUInt32 **)dst;

        *out = (((in << 16) | (in & 0xFF00) | (((const RwUInt8 *)&in)[2] << 8)) << 8) | ((const RwUInt8 *)src)[3];
        out++;
        *(RwUInt32 **)dst = out;
        break;
    }
    }
}
