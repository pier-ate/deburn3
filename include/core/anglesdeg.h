// Angles in degrees out of a tangent or a sine (q24x). The game reads 180 / pi everywhere from the constants of row 289 (carstats.cpp, 0x395D78):
// a value has one address in the program, the one its first compiled reader names, and an inline function's constant is that of the first file
// that USES the function. carstats.cpp uses AtanDeg, so the conversion stands in one function under AtanDeg and ASinDeg.
// Include it behind the file's constant headers (core/consts/allmaths.h) and in front of everything that includes core/maths.h.
#ifndef CORE_ANGLESDEG_H
#define CORE_ANGLESDEG_H

#include "core/maths.h"

// Only the product: with atan2 inside as well (y and x as parameters) CCamRig::Resume 0x15A030 keeps the 1.0 in the other stack slot (10).
__forceinline float ToDegrees(float rRadians)
{
    return rRadians * krRadToDeg;
}

// atan in degrees; out-of-line copy at 0x000BFAE0.
inline float AtanDeg(float t)
{
    return ToDegrees(ATan2(t, 1.0f));
}

// Pitch or roll in degrees of a unit vector's y (q19x). The product is a value of its own: written out as
// `0.0f - ATan2(..) * krRadToDeg` VC folds the sign into the constant, the game subtracts from zero.
__forceinline float ASinDeg(float s)
{
    return ToDegrees(ATan2(s, Sqrt(1.0f - s * s)));
}

#endif
