// Angles in degrees from a tangent or a sine.
// Include it behind the file's constant headers (core/consts/allmaths.h) and in front of everything that includes core/maths.h.
// AtanDeg and ASinDeg must share ToDegrees: 180 / pi then has one address in the program, 0x395D78, as in the game.
#ifndef CORE_ANGLESDEG_H
#define CORE_ANGLESDEG_H

#include "core/maths.h"

// Must be only the product, without the atan2 (CCamRig::Resume 0x15A030).
__forceinline float ToDegrees(float rRadians)
{
    return rRadians * krRadToDeg;
}

// atan in degrees; out-of-line copy at 0x000BFAE0.
inline float AtanDeg(float t)
{
    return ToDegrees(ATan2(t, 1.0f));
}

// Pitch or roll in degrees of a unit vector's y. Must go through ToDegrees: written out as `0.0f - ATan2(..) * krRadToDeg`
// the compiler folds the sign into the constant, and the game subtracts from zero.
__forceinline float ASinDeg(float s)
{
    return ToDegrees(ATan2(s, Sqrt(1.0f - s * s)));
}

#endif
