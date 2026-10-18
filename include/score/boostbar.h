// The boost bar: one per racer, embedded at CRacer+0x119C (racer = the 0x27E0-byte driver
// record of include/game/racers.h). Tuned by the "Boost Bar" ValueDB group (Score.cfg),
// registered by 0x17A0F0 (src/score/boostbar.cpp).
//
// Functions (placeholder names):
//   0x17A3C0 CBoostBar::Reset        (boostbar.cpp)
//   0x17A480 CBoostBar::Update       (boostbar.cpp)
//   0x17A530 CBoostBar::Add          (score_001)
//   0x17A5B0 CBoostBar::TryStart     (score_002)
//   0x1797F0, 0x179C90, 0x179F30, 0x179FD0: boost visual effects (ai_018, misfiled as AI)
#ifndef SCORE_BOOSTBAR_H
#define SCORE_BOOSTBAR_H

#include "core/vec4.h"

// Boost Bar tuning (Score.cfg "Boost Bar" group). Indexed by the bar level (0..3).
extern float g_minBoostTime;            // 0x003F72DC "Minimum Boost Time (seconds)" (1.0)
extern float g_minBoostRecoveryTime;    // 0x003F72E0 "Minimum Boost Recovery Time (seconds)" (0.5)
extern float g_boostBarSizes[4];        // 0x003F72E4 "Boost Bar sizes (Boost Units)" (240/360/600/720)
extern float g_boostEarningMult[4];     // 0x003F72F4 "Boost Earning Multiplier" (1/1.5/2.5/3)
extern float g_boostRate[4];            // 0x003F7304 "Boost Rate (Boost Units per Second)"

// The earning scale is CB3GameMode slot 43, GetBoostEarnScale (include/gamemodes/gamemode.h).

struct CCarEntity;

// The boost flame drawn behind a car (filled by CBoostBar::GetFlame for the renderer, 0x1871E0).
struct __declspec(align(16)) CBoostFlame
{
    CVec4 colour;                       // +0x00
    float intensity;                    // +0x10 (0 = no flame)
    int   type;                         // +0x14 (1 = normal, 2 = strong)
};

struct CBoostBar                        // CRacer+0x119C, 0x58 bytes
{
    CBoostBar *m_self;                  // +0x00 points at itself after Reset
    float      m_04;
    float      m_08;
    float      m_0c;
    float      m_10;
    float      m_flame;                 // +0x14 flame strength: 2.0 when a boost starts, then decays
    float      m_pending;               // +0x18 accumulated since the last boost
    float      m_carried;               // +0x1C min(fill / max size, pending * 0.4)
    float      m_20;
    float      m_startTime;             // +0x24 race time the current boost started (-1)
    float      m_endTime;               // +0x28 race time the last boost ended (-1)
    int        m_2c;
    int        m_30;
    float      m_size;                  // +0x34 capacity (g_boostBarSizes[level])
    float      m_fill;                  // +0x38
    float      m_earned;                // +0x3C total ever added
    float      m_rate;                  // +0x40 drain per second
    float      m_minFill;               // +0x44 g_minBoostTime * m_rate
    float      m_multiplier;            // +0x48 g_boostEarningMult[level]
    float      m_bonus;                 // +0x4C added to the multiplier
    bool       m_full;                  // +0x50 keeps the bar full (placeholder meaning)
    bool       m_infinite;              // +0x51 keeps the bar full (placeholder meaning)
    bool       m_boosting;              // +0x52
    bool       m_53;
    bool       m_54;
    bool       m_55;
    bool       m_56;
    char       m_pad57;

    bool Reset();                       // 0x17A3C0 (this=ESI)
    void Update(struct CRacer *racer);  // 0x17A480 (this=ECX, racer=EAX; tail-jumps to UpdateEffects)
    void UpdateEffects(struct CRacer *racer);   // 0x1797F0 (ai_018; this=ECX, racer=EAX)
    void Add(float amount);             // 0x17A530 (this=ESI, amount on the stack, ret 4)
    bool TryStart(CCarEntity *car);     // 0x17A5B0 (this=ESI, car=EAX, ret AL)
    void GetFlame(CBoostFlame *out, bool strong) const;    // 0x179F30 (this=ECX, out=EAX, ret 4)
};
typedef char CheckSize_CBoostBar[sizeof(CBoostBar) == 0x58 ? 1 : -1];

// The racer fields the boost code reads are CRaceProgress::time, boostBar and playerIndex
// (include/game/racers.h, which embeds this bar); the car fields are CCarEntity::m_control and
// m_racer (include/vehicle/carentity.h).

#endif
