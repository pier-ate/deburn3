// A lone 1.0 behind the maths constants (all but 21 small files; its place moves in segment 392).
#ifndef CORE_CONSTS_UNITSCALE_H
#define CORE_CONSTS_UNITSCALE_H

const float krUnitScale = 1.0f;

inline bool IsUnitScale(float rScale) { return rScale == krUnitScale; }

#endif
