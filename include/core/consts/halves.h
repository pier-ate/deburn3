// 0.5 and 0.6 (meaning unknown).
#ifndef CORE_CONSTS_HALVES_H
#define CORE_CONSTS_HALVES_H

const float krHalfLevel    = 0.5f;
const float krAboveHalf    = 0.6f;

inline bool AroundHalf(float r) { return r > krHalfLevel && r < krAboveHalf; }

#endif
