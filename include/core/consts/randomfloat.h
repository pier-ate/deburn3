// core/consts/randomconsts.h plus an inline function that reads krRandomRange, so the float stays.
#ifndef CORE_CONSTS_RANDOMFLOAT_H
#define CORE_CONSTS_RANDOMFLOAT_H

#include "core/consts/randomconsts.h"

inline float RandomFraction(float rRandom) { return rRandom / krRandomRange; }

#endif
