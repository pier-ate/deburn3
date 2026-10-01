// CRandom (0x48760). config/tu_split.csv puts this function inside
// src/render/C_vt_003AB368.cpp (0x48680-0x4DA90, low confidence); it is kept here as the owner of
// include/core/random.h until the TU boundaries around it are settled.
#include "core/random.h"

// FUNCTION: 0x00048760
float CRandom::Float()
{
    a = (a << 16) + (a >> 16) + b;
    b = a + b;
    return (float)(unsigned)a * kRandScale;
}
