// Functions of the per-racer score object (a CRaceProgress at racer+0x10D0; score.cpp 0x190220-0x199D60). Its name in the
// original is CB3Score.
#ifndef SCORE_SCOREPROGRESS_H
#define SCORE_SCOREPROGRESS_H

#include "game/racers.h"

struct CSlotCar;

// 0x00192D20 (tracker=EAX, v=XMM0): stores the value and raises the tracker's level if it reached the next threshold.
CThresholdTracker *ThresholdUpdate(CThresholdTracker *t, float v);

// 0x001979E0 (progress=EAX, other racer=ECX): the two racers' cars touch in this frame.
void ScoreMarkTouching(CRaceProgress *progress, CRacer *other);

// 0x00194550 / 0x001945A0 (score object in ESI): did the racer go through the gate that ends the lap, or through the next one of
// the lap? Then they note the time; the first also ends the lap.
void CheckLapGate(CRaceProgress *s);
void CheckNextGate(CRaceProgress *s);

// 0x00197680 / 0x001976D0 (CB3Score::RegisterNetworkSlam / RegisterNetworkTradingPaint):
// a hit that another console reports. `other` is the attacker's score object, `racer` the victim; `strength` is 0 in all calls.
void __stdcall RegisterNetworkSlam(bool shunt, CRacer *racer, CRaceProgress *other, float strength);
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, float strength);

// The work of these two and of the functions for hits seen on this console (score.cpp): points, boost, awards, sounds.
// 0x001989A0 (mine=EAX, other/strength/shunt on the stack): `other` slams `mine`; `shunt` = from behind. The order of the parameters
// must stay. No caller reads the result.
bool SlamImpl(CSlotCar *other, CSlotCar *mine, float strength, bool shunt);
// Two arguments of the trading-paint functions must be structs with one member: the functions never read them, and a plain
// float or bool would be dropped, while the game passes them (0x197708). SMeetArg: the strength of the hit; its bits as an
// int, because a float would be copied through an XMM register.
struct SMeetArg { int v; };
struct SMeetFlag { bool v; };
static __forceinline SMeetArg MeetArg(const float &v) { SMeetArg m = { *(const int *)&v }; return m; }
static __forceinline SMeetFlag MeetFlag(bool v) { SMeetFlag m = { v }; return m; }
// 0x001987A0: all four arguments on the stack. `a` trades paint with `b`, or nudges it from behind.
bool TradingPaintImpl(CSlotCar *a, CSlotCar *b, SMeetArg arg, SMeetFlag flag);
// 0x00194600 (score object pushed on the stack, ret 4): the racer ends a lap; after the last one its race ends.
void __stdcall ScoreLapEvent(CRaceProgress *s);

#endif
