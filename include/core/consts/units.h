// Unit conversions. Header constants, see core/consts/readme.h for the rules all these files follow.
// Const run 0x3830E8: 2.2369363 0.44704 [3.28084 0.00062137119].
#ifndef CORE_CONSTS_UNITS_H
#define CORE_CONSTS_UNITS_H

const float krMpsToMph      = 2.2369363f;
const float krMphToMps      = 0.44704f;
const float krMetresToFeet  = 3.28084f;         // left in the 274 files with core/consts/distances.h, and in two that read it themselves
const float krMetresToMiles = 0.00062137119f;   // left in the same 274 files

inline float MpsToMph(float rMetresPerSecond) { return rMetresPerSecond * krMpsToMph; }
inline float MphToMps(float rMilesPerHour)    { return rMilesPerHour * krMphToMps; }

#endif
