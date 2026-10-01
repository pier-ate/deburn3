// Header block H1 (523 TUs): the uint32 -> [0,1) random scale, 1/2^32 (pool constant 0x3B191C).
// The copy read by CRandom::Float (0x48760) is 0x0054F46C. See include/core/hconst.h.
#ifndef CORE_HCONST_H1_H
#define CORE_HCONST_H1_H

static float kRandScale = 1.0f / 4294967296.0f;

#endif
