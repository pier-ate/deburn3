/*
 * RenderWare Audio, core: the length of a vector, quickly and with 7 bits.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses. The square root is the one of
 * Paul Lalonde and Robert Dawson, "A High Speed, Low Precision Square Root" (Graphics Gems, 1990); the names are taken from there.
 */
#include "renderware/audio/rwalistener.h"

/* The upper 7 bits of the mantissa of the root, by the lowest bit of the exponent and the upper 7 bits of the mantissa:
   the root of 1 + i / 128 for i < 128, of 2 + (i - 128) / 64 for the rest, without its leading 1. */
// GLOBAL: 0x003C2040
static RwInt16 sqrttab[256] = {
    0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7,
    7, 8, 8, 9, 9, 10, 10, 11, 11, 11, 12, 12, 13, 13, 14, 14,
    15, 15, 16, 16, 16, 17, 17, 18, 18, 19, 19, 19, 20, 20, 21, 21,
    22, 22, 22, 23, 23, 24, 24, 25, 25, 25, 26, 26, 27, 27, 27, 28,
    28, 29, 29, 29, 30, 30, 31, 31, 32, 32, 32, 33, 33, 33, 34, 34,
    35, 35, 35, 36, 36, 37, 37, 37, 38, 38, 39, 39, 39, 40, 40, 40,
    41, 41, 42, 42, 42, 43, 43, 43, 44, 44, 45, 45, 45, 46, 46, 46,
    47, 47, 48, 48, 48, 49, 49, 49, 50, 50, 50, 51, 51, 51, 52, 52,
    53, 53, 54, 55, 55, 56, 57, 57, 58, 59, 59, 60, 61, 61, 62, 63,
    64, 64, 65, 65, 66, 67, 67, 68, 69, 69, 70, 71, 71, 72, 73, 73,
    74, 75, 75, 76, 76, 77, 78, 78, 79, 80, 80, 81, 81, 82, 83, 83,
    84, 84, 85, 86, 86, 87, 87, 88, 89, 89, 90, 90, 91, 91, 92, 93,
    93, 94, 94, 95, 96, 96, 97, 97, 98, 98, 99, 99, 100, 101, 101, 102,
    102, 103, 103, 104, 104, 105, 106, 106, 107, 107, 108, 108, 109, 109, 110, 110,
    111, 112, 112, 113, 113, 114, 114, 115, 115, 116, 116, 117, 117, 118, 118, 119,
    119, 120, 120, 121, 121, 122, 122, 123, 123, 124, 124, 125, 125, 126, 126, 127,
};

// RWMATCH-FLAGS: /O2 /Ob1 /G6
// FUNCTION: 0x001FFE00
// NONMATCHING: 119 bytes for 127, 10 rows: the game copies z, as an integer, to v's place and squares it there; here z stays on the x87
// stack. y and x share one variable there too (the second load takes the place of the first).
// Tried: the structure copied as a whole or by members, z as an array, a union or a member, one variable for all three, brackets, the
// squares and their sum as inline functions of one, three or a vector (260 forms, none under 12), rwperm.py 150 s (rwaA).
void _rwaV3dLength(RwReal *length, const RwV3d *v)
{
    RwUInt32 *num = (RwUInt32 *)length;
    RwInt16   e;
    RwReal    value, z, sum;

    value = v->y;
    sum = value * value;
    value = v->x;
    z = v->z;
    *length = (sum + (value * value)) + (z * z);
    if (*length != 0.0f) {
        e = (RwInt16)((*num >> 23) - 127);
        *num &= 0x7FFFFF;
        if (e & 1) {
            *num |= 0x800000;
        }
        e >>= 1;
        *num = (sqrttab[*num >> 16] << 16) | ((e + 127) << 23);
    }
}
