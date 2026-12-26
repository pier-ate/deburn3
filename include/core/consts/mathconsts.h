// The basic maths constants: the first header of every game file (589 const runs start with it).
// Small files keep only what this header's own inline functions read (deg, rad, pi/2, 1/65536, 1);
// core/consts/moremaths.h and core/consts/allmaths.h stand for the headers whose functions read the rest.
#ifndef CORE_CONSTS_MATHCONSTS_H
#define CORE_CONSTS_MATHCONSTS_H

const float krDegToRad        = 0.0174532925f;
const float krRadToDeg        = 57.2957795f;
const float krPi              = 3.14159265f;
const float krHalfPi          = 1.57079633f;
const float krTwoPi           = 6.28318531f;    // optional: 11 files
const float krSqrtTwo         = 1.41421356f;
const float krOneOverTwoPi    = 0.159154943f;   // optional: segments 363 and 464
const float krFixed16ToFloat  = 1.0f / 65536.0f;
const float krTwo             = 2.0f;           // meaning of the next four unknown
const float krVectorEpsilon   = 0.01f;
const float krMatrixEpsilon   = 0.01f;
const float krAngleEpsilon    = 0.01f;
const float krNearlyOne       = 0.999f;
const float krTenth           = 0.1f;
const float krOne             = 1.0f;
const float krQuarter         = 0.25f;          // optional: segment 463

inline float DegreesToRadians(float rDegrees) { return rDegrees * krDegToRad; }
inline float RadiansToDegrees(float rRadians) { return rRadians * krRadToDeg; }
inline float ComplementAngle(float rRadians)  { return krHalfPi - rRadians; }
inline float Fixed16ToFloat(int nFixed)       { return (float)nFixed * krFixed16ToFloat; }
inline float OneMinus(float r)                { return krOne - r; }

#endif
