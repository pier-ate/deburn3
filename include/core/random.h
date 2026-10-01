// CRandom: two-word additive pseudo-random generator.
#ifndef CORE_RANDOM_H
#define CORE_RANDOM_H

// Scale from a uint32 to [0,1). This is header block H1 of xcu-segmentation.md: every including
// module gets its own copy with a dynamic initialiser (1/2^32 is pool constant 0x3B191C); the
// copy read by CRandom::Float is 0x0054F46C.
const float kRandScale = 1.0f / 4294967296.0f;

struct CRandom
{
    int a, b;

    // Next value in [0,1). Non-inline (37 call sites across the game call 0x00048760). The
    // unsigned->float conversion is x87 (`fild; fadd 2^32` when negative), so the result is
    // returned in ST0 and callers keep it on x87.
    float Float();
};

#endif
