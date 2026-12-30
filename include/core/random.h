// CRandom: two-word additive pseudo-random generator, and random points in a range built on it.
#ifndef CORE_RANDOM_H
#define CORE_RANDOM_H

// The scale that makes an integer a number from 0 to 1 (2^-32) is krRandomIntToUnit of core/consts/randomconsts.h; each file
// includes its own header constants.
#include "core/vec4.h"
#include "core/conv.h"                  // MATCH_VOLATILE

struct SFxRandRange;                    // fx/effectsmanager.h

// The state of one generator. Many parts of the game (effects, traffic, cameras) have their own, with a seed of their own.
struct CRandom
{
    int a, b;

    // 0x00048760: the next value from 0 to 1. Exactly 1.0 is possible but very rare: the largest integers round up to it as
    // floats. Must not be inline: 37 places in the game call it.
    float Float();

    // The integer step: a's halves change places (`>>` keeps the sign, so for a negative a it is not a pure rotation), then
    // two additions. Must be written like this in every copy, each a statement of its own (docs/research/ltcg-matching.md "CRandom step").
    unsigned Int()
    {
        a = (a << 16) + (a >> 16);
        a += b;
        b += a;
        return (unsigned)a;
    }
};

// 0x0017E600 (fx/effectsmanager.cpp): range->base + range->scale * (three steps scaled as in Float; z from the first).
// Must be a free function (not a CRandom member) and __stdcall: the 25 places that call it show both.
CVec4 __stdcall RandPointInRange(CRandom *rng, const SFxRandRange *MATCH_VOLATILE range);   // MATCH_VOLATILE: range is read from the stack late (ONLY-MATCHING)
// 0x0017E6E0 (fx/effectsmanager.cpp): as RandPointInRange with four steps (w from the first).
CVec4 __stdcall RandVec4InRange(CRandom *rng, const SFxRandRange *MATCH_VOLATILE range);   // MATCH_VOLATILE: as RandPointInRange
//
// Call them directly, not through an inline wrapper. `x = RandPointInRange(rng, &r);` and `CVec4 x = RandPointInRange(rng, &r);`
// give different code; each caller has the form that the game shows.

#endif
