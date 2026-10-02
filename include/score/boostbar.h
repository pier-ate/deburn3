// The boost bar: one per racer, embedded at CRacer+0x119C (racer = the 0x27E0-byte driver
// record of include/game/racers.h). Tuned by the "Boost Bar" ValueDB group (Score.cfg),
// registered by 0x17A0F0 (src/score/boostbar.cpp, not yet decompiled).
//
// Functions (placeholder names):
//   0x17A3C0 CBoostBar::Reset        (boostbar.cpp)
//   0x17A480 CBoostBar::Update       (boostbar.cpp)
//   0x17A530 CBoostBar::Add          (score_001)
//   0x17A5B0 CBoostBar::TryStart     (score_002)
//   0x1797F0, 0x179C90, 0x179F30, 0x179FD0: boost visual effects (ai_018, misfiled as AI)
#ifndef SCORE_BOOSTBAR_H
#define SCORE_BOOSTBAR_H

#include "game/racers.h"
#include "race/playerflow.h"
#include "core/vec4.h"

// Boost Bar tuning (Score.cfg "Boost Bar" group). Indexed by the bar level (0..3).
extern float g_minBoostTime;            // 0x003F72DC "Minimum Boost Time (seconds)" (1.0)
extern float g_minBoostRecoveryTime;    // 0x003F72E0 "Minimum Boost Recovery Time (seconds)" (0.5)
extern float g_boostBarSizes[4];        // 0x003F72E4 "Boost Bar sizes (Boost Units)" (240/360/600/720)
extern float g_boostEarningMult[4];     // 0x003F72F4 "Boost Earning Multiplier" (1/1.5/2.5/3)
extern float g_boostRate[4];            // 0x003F7304 "Boost Rate (Boost Units per Second)"

// MERGE ITEM (include/gamemodes/gamemode.h): F01 game-mode rules slot 43 (+0xAC) returns the
// boost earning scale on the x87 stack (base 0x155A0 `fld 1.0`; 0x24B50 another constant).
// gamemode.h only declares slots 57/63/64/65, so this view declares the slot at its real index.
class CBoostRules
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42();
    virtual float GetBoostEarnScale();  // slot 43 (+0xAC)
};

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
    int        m_04;
    int        m_08;
    int        m_0c;
    int        m_10;
    float      m_flame;                 // +0x14 flame strength: 2.0 when a boost starts, then decays
    float      m_pending;               // +0x18 accumulated since the last boost
    float      m_carried;               // +0x1C min(fill / max size, pending * 0.4)
    int        m_20;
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

    void Add(float amount);             // 0x17A530 (this=ESI, amount on the stack, ret 4)
    bool TryStart(CCarEntity *car);     // 0x17A5B0 (this=ESI, car=EAX, ret AL)
    void GetFlame(CBoostFlame *out, bool strong) const;    // 0x179F30 (this=ECX, out=EAX, ret 4)
};
typedef char CheckSize_CBoostBar[sizeof(CBoostBar) == 0x58 ? 1 : -1];

// MERGE ITEM (include/game/racers.h): racer fields used by the boost code. CRaceProgress
// (racer+0x10D0) would get `float time` at +0x0C, `CBoostBar boostBar` at +0xCC and
// `int playerIndex` at +0x1700 (racer+0x27D0).
inline float RacerTime(CRacer *r)        { return *(float *)((char *)r + 0x10DC); }
inline int   RacerPlayerIndex(CRacer *r) { return *(int *)((char *)r + 0x27D0); }
inline CBoostBar *RacerBoostBar(CRacer *r) { return (CBoostBar *)((char *)r + 0x119C); }

// MERGE ITEM (include/vehicle/carentity.h): CCarEntity fields read here.
//   +0x215  char    m_control (1 = local human player)
//   +0x13F4 CRacer *m_racer
inline char    CarControl(const CCarEntity *c) { return *((const char *)c + 0x215); }
inline CRacer *CarRacer(const CCarEntity *c)   { return *(CRacer *const *)((const char *)c + 0x13F4); }

#endif
