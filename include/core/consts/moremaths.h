// core/consts/mathconsts.h plus inline functions that read pi and the epsilons, so those stay too.
#ifndef CORE_CONSTS_MOREMATHS_H
#define CORE_CONSTS_MOREMATHS_H

#include "core/consts/mathconsts.h"

inline float SupplementAngle(float rRadians) { return krPi - rRadians; }
inline bool  VectorNearlyZero(float rLength) { return rLength * krTwo < krVectorEpsilon; }
inline bool  MatrixNearlyZero(float rScale)  { return rScale < krMatrixEpsilon; }
inline bool  AngleNearlyZero(float rAngle)   { return rAngle < krAngleEpsilon; }

#endif
