// core/consts/moremaths.h plus inline functions that read sqrt(2), 0.999 and 0.1: the full maths run.
#ifndef CORE_CONSTS_ALLMATHS_H
#define CORE_CONSTS_ALLMATHS_H

#include "core/consts/moremaths.h"

inline float DiagonalOfSquare(float rSide)  { return rSide * krSqrtTwo; }
inline bool  NearlyParallel(float rCosine)  { return rCosine > krNearlyOne; }
inline float OneTenth(float r)              { return r * krTenth; }

#endif
