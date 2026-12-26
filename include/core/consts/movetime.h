// First half of block H4: 0.2 and its reciprocal, 8 and 500 (uses unknown; the name of the derived one is fixed by
// the .bss order, see core/consts/readme.h).
#ifndef CORE_CONSTS_MOVETIME_H
#define CORE_CONSTS_MOVETIME_H

const float krMoveTime    = 0.2f;
const float krEight       = 8.0f;
const float krFiveHundred = 500.0f;
const float krInvMoveTime = 1.0f / krMoveTime;      // 5

inline bool BetweenEightAndFiveHundred(float r) { return r > krEight && r < krFiveHundred; }

#endif
