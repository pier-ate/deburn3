// CRandom: two-word additive pseudo-random generator.
#ifndef CORE_RANDOM_H
#define CORE_RANDOM_H

// kRandScale (uint32 -> [0,1)) is header block H1, include/core/hconst/h1.h.
#include "core/hconst/h1.h"

struct CRandom
{
    int a, b;

    // Next value in [0,1). Non-inline (37 call sites across the game call 0x00048760). The
    // unsigned->float conversion is x87 (`fild; fadd 2^32` when negative), so the result is
    // returned in ST0 and callers keep it on x87.
    float Float();

    // The integer step (inlined: audio variation 0x142020, was audio/ambientaudio.h's RandomInt).
    unsigned Int()
    {
        int v = (a << 16) + (short)((unsigned)a >> 16) + b;
        b += v;
        a = v;
        return (unsigned)v;
    }
};

#endif
