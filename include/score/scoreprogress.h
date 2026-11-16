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
// flag in AL, racer in EDX, two stack arguments (ret 8): the other racer's progress ([esp+4], read at +0xC8)
// and a value passed through to the impl (esc223/esc226: Slam has the same declaration as TradingPaint).
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, CRaceProgress *other, int value);
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, int arg);

// Same-TU callees of the registration functions (placeholder names).
// 0x001989A0 (mine=EAX, other/arg/flag on the stack, caller-pop). esc226: `mine` is declared between the first
// stack param and the rest; (other, arg, flag, mine) built RegisterNetworkSlam 0x197680 with racer=EAX/flag=EDX
// (18), (other, mine, arg, flag) gives the game's flag=EAX/racer=EDX (with CONV_STACK on its value: MATCH).
// esc479: returns bool like TradingPaintImpl (the game ends `mov al, 1` at 0x198E4E; no caller reads it).
bool SlamImpl(CSlotCar *other, CSlotCar *mine, int arg, bool flag);
// The pass-through arguments of the paint-trade path are one-member PODs passed by value (esc384 / esc688): LTCG
// drops an unread scalar parameter but keeps an unread aggregate, and an aggregate never takes a register.
// Func_197F90 0x197F90 never reads its SMeetArg, TradingPaintImpl never reads its SMeetFlag, yet every game
// caller pushes them (0x197708: `push eax` flag, `push ecx` arg, then b and a; `add esp,0x10`).
struct SMeetArg { int v; };
struct SMeetFlag { bool v; };
static __forceinline SMeetArg MeetArg(int v) { SMeetArg m = { v }; return m; }
static __forceinline SMeetFlag MeetFlag(bool v) { SMeetFlag m = { v }; return m; }
// 0x001987A0: plain cdecl, a / b / arg / flag all on the stack (esc688: with `int arg, bool flag` LTCG took arg in
// EAX and dropped flag, so RegisterNetworkTradingPaint 0x1976D0 lost its flag=AL / racer=EDX convention in the
// whole-program link).
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg arg, SMeetFlag flag);
// 0x00194600 (score object pushed on the stack, ret 4)
void __stdcall ScoreLapEvent(CRaceProgress *s);

// 0x00198250 (this=EDI, ret 8): the block at racer+0x16D0 (race-end record) of a racer; swaps it
// with the one of the other local racer when the session links replays.
struct CRacerEndBlock
{
    int  f00, f04, f08;                 // +0x00
    char pad0C[0x84 - 0x0C];
    int  f84;                           // +0x84
    int  pad88;
    int  f8c, f90;                      // +0x8C
    unsigned char f94;                  // +0x94
    bool f95;                           // +0x95
    short pad96;
    int  f98;                           // +0x98
    bool Func_198250(bool force, CRacer *racer);
};

#endif
