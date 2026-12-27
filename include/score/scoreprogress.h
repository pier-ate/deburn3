// Functions of the per-racer score object (a CRaceProgress at racer+0x10D0; score.cpp 0x190220-0x199D60). Its name in the
// original is CB3Score.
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
// `other` is the other racer's score object (read at +0xC8), `value` is passed through.
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, CRaceProgress *other, int value);
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, int arg);

// The work of the registration functions.
// 0x001989A0 (mine=EAX, other/arg/flag on the stack). The order of the parameters must stay. No caller reads the result.
bool SlamImpl(CSlotCar *other, CSlotCar *mine, int arg, bool flag);
// Two arguments of the trading-paint functions must be structs with one member: the functions never read them, and a plain
// int or bool would be dropped, while the game passes them (0x197708).
struct SMeetArg { int v; };
struct SMeetFlag { bool v; };
static __forceinline SMeetArg MeetArg(int v) { SMeetArg m = { v }; return m; }
static __forceinline SMeetFlag MeetFlag(bool v) { SMeetFlag m = { v }; return m; }
// 0x001987A0: all four arguments on the stack.
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg arg, SMeetFlag flag);
// 0x00194600 (score object pushed on the stack, ret 4)
void __stdcall ScoreLapEvent(CRaceProgress *s);

// 0x00198250 (this=EDI, ret 8): the block at racer+0x16D0 (race-end record) of a racer; swaps it
// with the one of the other local racer when the session links replays.
struct CRacerEndBlock
{
    int  f00, f04, finishReason;                 // +0x00
    char pad0C[0x84 - 0x0C];
    int  crashDamage;                           // +0x84
    int  pad88;
    int  crashMultiplier, cashBonus;                      // +0x8C
    unsigned char crashPickups;                  // +0x94
    bool scoreStolen;                           // +0x95
    short pad96;
    int  crashTotal;                           // +0x98
    bool SwapStolenScores(bool force, CRacer *racer);
};

#endif
