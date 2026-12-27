// Zero vector and the three axes. Must stand in front of krRandomIntToUnit (core/consts/randomconsts.h).
#ifndef CORE_CONSTS_WORLDAXES_H
#define CORE_CONSTS_WORLDAXES_H

#include "core/consts/constvector.h"

const CConstVector kZeroVector(0.0f, 0.0f, 0.0f);
const CConstVector kXAxis(1.0f, 0.0f, 0.0f);
const CConstVector kYAxis(0.0f, 1.0f, 0.0f);
const CConstVector kZAxis(0.0f, 0.0f, 1.0f);

#endif
