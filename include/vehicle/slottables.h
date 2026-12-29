// Small tables with an entry per car slot, kept outside the cars (src/vehicle/aicarphysics.cpp sets them up).
#ifndef VEHICLE_SLOTTABLES_H
#define VEHICLE_SLOTTABLES_H

// The per-slot arrays that 0x1049A0 resets for the racer's slot (0x478934-0x478A30).
// The throttle with which an AI car in an odd slot revs on the start line: it rises to a level and falls
// back to 0 at once (StepRevEase 0x104890).
struct CSlotRecord                      // 0x1C bytes, array at 0x478950
{
    float m_level;                      // +0x00 now
    float m_timeLeft;                   // +0x04 seconds left of the rise or the fall
    float m_target;                     // +0x08 the level it rises to
    float m_riseTime;                   // +0x0C seconds
    float m_fallTime;                   // +0x10
    float m_holdTime;                   // +0x14 counted down, but nothing waits for it
    char  m_easingIn;                   // +0x18 it rises
    char  pad19[3];
};
// The per-slot tables (six racer slots). Must stay separate globals, in this order (0x104E20).
#include "core/random.h"
extern float       g_slotValue[7];      // 0x478934 a random time up to 1.5 s, but nothing depends on it
extern CSlotRecord g_startRevs[6];        // 0x478950
extern int         g_revsUntilNewPattern[6];      // 0x4789F8 how often it revs before it takes another pattern
extern CRandom     g_slotRand;          // 0x478A10 the random numbers for all of this
extern int         g_revPattern[6];      // 0x478A18 0 to 4: how high and how fast it revs (GetPreRaceDrivingControls)

#endif
