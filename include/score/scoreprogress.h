// Score-side helpers of the per-racer score object (a CRaceProgress at racer+0x10D0; score.cpp
// 0x190220-0x199D60, n2_score / p26_score). Placeholder names; the real class is CB3Score.
#ifndef SCORE_SCOREPROGRESS_H
#define SCORE_SCOREPROGRESS_H

#include "game/racers.h"

struct CSlotCar;

// Per-racer value tracker at progress+0x598 (and +0x358 ...): the latest value, the one before,
// and which of `count` ascending thresholds the value has reached. `owner` is the progress object.
struct CThresholdTracker
{
    float          value;               // +0x00
    float          stamp;               // +0x04 owner->time when the value was recorded
    float          prevValue;           // +0x08
    const float   *thresholds;          // +0x0C
    char           f10;                 // +0x10
    signed char    level;               // +0x11 highest threshold reached
    signed char    prevLevel;           // +0x12
    signed char    count;               // +0x13
    int            f14;                 // +0x14
    CRaceProgress *owner;               // +0x18
};

// 0x00192D20 (tracker=EAX, v=XMM0)
CThresholdTracker *ThresholdUpdate(CThresholdTracker *t, float v);

// 0x001979E0 (progress=EAX, other racer=ECX): remembers that `progress` met `other`.
void ScoreMarkMet(CRaceProgress *progress, CRacer *other);

// 0x00194550 / 0x001945A0 (score object in ESI): gate checks of the score update.
void ScoreGateCheckA(CRaceProgress *s);
void ScoreGateCheckB(CRaceProgress *s);

// 0x00197680 / 0x001976D0 (CB3Score::RegisterNetworkSlam / RegisterNetworkTradingPaint):
// flag in AL, racer in EDX, two stack arguments (ret 8).
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, int arg, CRaceProgress *other);
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, int arg);

// Same-TU callees of the registration functions (placeholder names).
void SlamImpl(CSlotCar *other, int arg, bool flag, CSlotCar *mine);     // 0x001989A0 (mine=EAX, rest on the stack)
void TradingPaintImpl(CSlotCar *a, CSlotCar *b, int arg, bool flag);    // 0x001987A0
// 0x00194600 (score object pushed on the stack, ret 4)
void __stdcall ScoreLapEvent(CRaceProgress *s);

#endif
