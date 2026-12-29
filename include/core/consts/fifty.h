// 50 and 10 (meaning unknown; most files have it behind core/consts/fadelevel.h, some, mostly of the sound, behind core/consts/frametime.h).
#ifndef CORE_CONSTS_FIFTY_H
#define CORE_CONSTS_FIFTY_H

const float krFifty = 50.0f;
const float krTen   = 10.0f;

inline bool BetweenTenAndFifty(float r) { return r > krTen && r < krFifty; }

#endif
