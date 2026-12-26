// Block H3: 50 miles per hour in metres per second, behind a lone 1.0.
#ifndef CORE_CONSTS_SPEEDS_H
#define CORE_CONSTS_SPEEDS_H

#include "core/consts/units.h"

const float krUnitSpeed      = 1.0f;
const float kr50MilesPerHour = 50.0f * krMphToMps;      // 22.352

inline bool IsFasterThanUnit(float rSpeed) { return rSpeed > krUnitSpeed; }

#endif
