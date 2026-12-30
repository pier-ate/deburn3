/*
 * RenderWare Audio, core: reading values of the other byte order.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

// FUNCTION: 0x001FFD80
void _rwaSwapEndian(void *dst, const void *src, RwInt32 size)
{
    switch (size) {
    case sizeof(RwUInt8): {
        RwUInt8 *out = *(RwUInt8 **)dst;

        *out = *(const RwUInt8 *)src;
        out++;
        *(RwUInt8 **)dst = out;
        break;
    }
    case sizeof(RwUInt16): {
        const RwUInt16 *in = (const RwUInt16 *)src;
        RwUInt16       *out = *(RwUInt16 **)dst;

        *out = (RwUInt16)(((*in & 0xFF) << 8) | ((*in & 0xFF00) >> 8));
        out++;
        *(RwUInt16 **)dst = out;
        break;
    }
    case sizeof(RwUInt32): {
        const RwUInt32 *in = (const RwUInt32 *)src;
        RwUInt32       *out = *(RwUInt32 **)dst;

        *out = ((*in & 0xFF) << 24) | ((*in & 0xFF00) << 8) | ((*in & 0xFF0000) >> 8) | ((*in & 0xFF000000) >> 24);
        out++;
        *(RwUInt32 **)dst = out;
        break;
    }
    }
}
