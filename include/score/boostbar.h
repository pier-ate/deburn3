// The boost bar: one per racer, embedded at CRacer+0x119C (racer = the 0x27E0-byte driver
// record of include/game/racers.h). Tuned by the "Boost Bar" ValueDB group (Score.cfg),
// registered by 0x17A0F0 (src/score/boostbar.cpp).
//
// Reset, Update, Add and TryStart are in boostbar.cpp; the boost's visual effects
// (0x1797F0, 0x179C90, 0x179F30, 0x179FD0) are in boostfx.cpp.
#ifndef SCORE_BOOSTBAR_H
#define SCORE_BOOSTBAR_H

#include "core/vec4.h"

// Boost Bar tuning (Score.cfg "Boost Bar" group). Indexed by the bar level (0..3).
extern float g_minBoostTime;            // 0x003F72DC "Minimum Boost Time (seconds)" (1.0)
extern float g_minBoostRecoveryTime;    // 0x003F72E0 "Minimum Boost Recovery Time (seconds)" (0.5)
extern float g_boostBarSizes[4];        // 0x003F72E4 "Boost Bar sizes (Boost Units)" (240/360/600/720)
extern float g_boostEarningMult[4];     // 0x003F72F4 "Boost Earning Multiplier" (1/1.5/2.5/3)
extern float g_boostRate[4];            // 0x003F7304 "Boost Rate (Boost Units per Second)"

// The strength of the blur while boosting, 0 to 0.65, from CBoostBar::m_carried and m_onsetPulse (boostfx.cpp; the game has no copy of its
// own: BlurSetup 0x459C0 contains it).
float BoostBlurStrength(float carried, float onsetPulse);

// The earning scale is CB3StageLogic slot 43, GetBoostEarnScale (include/gamemodes/gamemode.h).

struct CCarEntity;

// The boost flame drawn behind a car (filled by CBoostBar::GetFlame for the renderer, 0x1871E0).
struct __declspec(align(16)) CBoostFlame
{
    CVec4 colour;                       // +0x00
    float intensity;                    // +0x10 (0 = no flame)
    int   type;                         // +0x14 (1 = normal, 2 = strong)
};

// A racer's boost: how much is in the bar, whether it is being used, and the strength of the effects that go with it. A larger
// bar (m_level) also earns faster; all sizes drain at the same rate.
struct CBoostBar                        // CRacer+0x119C, 0x58 bytes
{
    CBoostBar *m_self;                  // +0x00 points at itself after Reset
    // The next four are 0 to 1 and are eased by UpdateEffects.
    float      m_speedBlur;             // +0x04 how strong the blur of the speed is: full at 0.3 of the car's top speed in a boost
    float      m_bloomTrail;          // +0x08 the same from 100 to 165 mph
    float      m_lateRamp;              // +0x0C follows m_boostRamp, once that is above a half; no reader found
    float      m_boostRamp;             // +0x10 rises in 1.75 s of boost: the cameras widen their view and move with it
    float      m_flame;                // +0x14 flame strength: 2 when a boost starts, falls to 1 while it lasts and to 0 after it
    float      m_pending;               // +0x18 seconds without boost since the last one started
    float      m_carried;               // +0x1C strength of this boost's effects: min(fill / max size, m_pending * 0.4)
    float      m_onsetPulse;            // +0x20 0 to 1: a short rise when the boost begins, for the blur (render/blursetup.cpp)
    float      m_startTime;             // +0x24 race time the current boost started (-1)
    float      m_endTime;               // +0x28 race time the last boost ended (-1)
    int        m_2c;                    // +0x2C no reader found
    int        m_level;                 // +0x30 0 to 3: up with a takedown, down with a crash
    float      m_size;                  // +0x34 capacity (g_boostBarSizes[level])
    float      m_fill;                  // +0x38
    float      m_earned;                // +0x3C total ever added
    float      m_rate;                  // +0x40 drain per second
    float      m_minFill;               // +0x44 g_minBoostTime * m_rate
    float      m_multiplier;            // +0x48 g_boostEarningMult[level]
    float      m_bonus;                 // +0x4C added to the multiplier: more the farther ahead the others are, at most 8 (UpdateRacerGaps)
    bool       m_full;                  // +0x50 keeps the bar full until the next crash: online a takedown at the highest level or the red team's
                                        //       option in the road rage, in a crash event the boost pickup
    bool       m_infinite;              // +0x51 keeps the bar full too; nothing found sets it
    bool       m_boosting;              // +0x52
    bool       m_boostRelease;          // +0x53 the boost is to end, but not before g_minBoostTime
    bool       m_54;                    // +0x54 no reader found
    bool       m_locked;                // +0x55 a boost once begun cannot be let go; several files test it, but nothing found sets it
    bool       m_usedWhileLocked;       // +0x56 then a crash costs all levels (CModeRaceSlots::OnCrashStart)
    char       m_pad57;

    bool Reset();                       // 0x17A3C0 (this=ESI)
    void Update(struct CRacer *racer);  // 0x17A480 (this=ECX, racer=EAX; tail-jumps to UpdateEffects)
    void UpdateEffects(struct CRacer *racer);   // 0x1797F0 (score/boostfx; this=ECX, racer=EAX)
    void Add(float amount);             // 0x17A530 (this=ESI, amount on the stack, ret 4)
    bool TryStart(CCarEntity *car);     // 0x17A5B0 (this=ESI, car=EAX, ret AL)
    void GetFlame(CBoostFlame *out, bool strong) const;    // 0x179F30 (this=ECX, out=EAX, ret 4)
};
typedef char CheckSize_CBoostBar[sizeof(CBoostBar) == 0x58 ? 1 : -1];

// The racer fields the boost code reads are CRaceProgress::time, boostBar and playerIndex
// (include/game/racers.h, which embeds this bar); the car fields are CCarEntity::m_driverKind and
// m_racer (include/vehicle/carentity.h).

#endif
