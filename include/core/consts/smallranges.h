// The range -3 .. 3 (meaning unknown). Its place is before or behind core/consts/speeds.h.
#ifndef CORE_CONSTS_SMALLRANGES_H
#define CORE_CONSTS_SMALLRANGES_H

const float krMinusThree = -3.0f;
const float krPlusThree  = 3.0f;

inline bool InsideThree(float r) { return r > krMinusThree && r < krPlusThree; }

#endif
