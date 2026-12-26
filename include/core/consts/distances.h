// Distances for display. Evidence for the group: 274 of the 459 files with units.h have this 0.001, and exactly those 274
// also keep both 3.28084 and 0.00062137119 of units.h, so one header's inline functions read the three. What the
// functions looked like is not known; only that they read these constants.
#ifndef CORE_CONSTS_DISTANCES_H
#define CORE_CONSTS_DISTANCES_H

#include "core/consts/units.h"

const float krMetresToKilometres = 0.001f;

inline float MetresToKilometres(float rMetres) { return rMetres * krMetresToKilometres; }
inline float MetresToFeet(float rMetres)       { return rMetres * krMetresToFeet; }
inline float MetresToMiles(float rMetres)      { return rMetres * krMetresToMiles; }

#endif
