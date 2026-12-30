// The range -3 .. 3 (meaning unknown). Most files have it directly behind core/consts/speeds.h, others behind core/consts/frametime.h.
#ifndef CORE_CONSTS_SMALLRANGES_H
#define CORE_CONSTS_SMALLRANGES_H

const float krMinusThree = -3.0f;
const float krPlusThree  = 3.0f;

inline bool InsideThree(float r) { return r > krMinusThree && r < krPlusThree; }

#endif
