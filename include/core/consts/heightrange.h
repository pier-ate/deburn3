// The range -500 .. 500 (probably heights of a line test).
#ifndef CORE_CONSTS_HEIGHTRANGE_H
#define CORE_CONSTS_HEIGHTRANGE_H

const float krLowestHeight  = -500.0f;
const float krHighestHeight = 500.0f;

inline bool HeightInRange(float r) { return r > krLowestHeight && r < krHighestHeight; }

#endif
