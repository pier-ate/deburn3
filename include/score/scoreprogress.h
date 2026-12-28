// Functions of the per-racer score object (a CRaceProgress at racer+0x10D0; score.cpp 0x190220-0x199D60). Its name in the
// original is CB3Score.
#ifndef SCORE_SCOREPROGRESS_H
#define SCORE_SCOREPROGRESS_H

#include "game/racers.h"

struct CSlotCar;

// 0x00192D20 (tracker=EAX, v=XMM0)
CThresholdTracker *ThresholdUpdate(CThresholdTracker *t, float v);

// 0x001979E0 (progress=EAX, other racer=ECX): remembers that `progress` met `other`.
void ScoreMarkTouching(CRaceProgress *progress, CRacer *other);

// 0x00194550 / 0x001945A0 (score object in ESI): gate checks of the score update.
void ScoreGateCheckA(CRaceProgress *s);
void ScoreGateCheckB(CRaceProgress *s);

// 0x00197680 / 0x001976D0 (CB3Score::RegisterNetworkSlam / RegisterNetworkTradingPaint):
// `other` is the other racer's score object (read at +0xC8), `strength` is passed through.
void __stdcall RegisterNetworkSlam(bool shunt, CRacer *racer, CRaceProgress *other, float strength);
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, float strength);

// The work of the registration functions.
// 0x001989A0 (mine=EAX, other/strength/shunt on the stack). The order of the parameters must stay. No caller reads the result.
bool SlamImpl(CSlotCar *other, CSlotCar *mine, float strength, bool shunt);
// Two arguments of the trading-paint functions must be structs with one member: the functions never read them, and a plain
// float or bool would be dropped, while the game passes them (0x197708). SMeetArg: the strength of the hit; its bits as an
// int, because a float would be copied through an XMM register.
struct SMeetArg { int v; };
struct SMeetFlag { bool v; };
static __forceinline SMeetArg MeetArg(const float &v) { SMeetArg m = { *(const int *)&v }; return m; }
static __forceinline SMeetFlag MeetFlag(bool v) { SMeetFlag m = { v }; return m; }
// 0x001987A0: all four arguments on the stack.
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg arg, SMeetFlag flag);
// 0x00194600 (score object pushed on the stack, ret 4)
void __stdcall ScoreLapEvent(CRaceProgress *s);

#endif
