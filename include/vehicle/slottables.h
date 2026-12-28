// Small tables with an entry per car slot, kept outside the cars (src/vehicle/aicarphysics.cpp sets them up).
#ifndef VEHICLE_SLOTTABLES_H
#define VEHICLE_SLOTTABLES_H

// The per-slot arrays that 0x1049A0 resets for the racer's slot (0x478934-0x478A1C).
struct CSlotRecord                      // 0x1C bytes, array at 0x478950
{
    char  pad00[4];
    float m_timeLeft;                         // +0x04
    char  pad08[0x18 - 0x08];
    char  m_easingIn;                         // +0x18
    char  pad19[3];
};
// The per-slot tables (six racer slots). Must stay separate globals, in this order (0x104E20).
#include "core/random.h"
extern float       g_slotValue[7];      // 0x478934
extern CSlotRecord g_slotRec[6];        // 0x478950
extern int         g_slotFlagA[6];      // 0x4789F8
extern CRandom     g_slotRand;          // 0x478A10 a = lo, b = hi: the 0xDEADF00D21520FF2 marker
extern int         g_slotFlagB[6];      // 0x478A18

#endif
