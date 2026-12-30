// The order of the racers during a race, and the state of the tags over the rivals' cars (world+0x126B50;
// src/vehicle/raceposition.cpp).
#ifndef VEHICLE_RACEPOSITION_H
#define VEHICLE_RACEPOSITION_H

#include "game/racers.h"

// 0x00194200 (b=ECX, a=EDX, ret AL): whether `a` is ahead of `b`. The same function as
// CRaceProgress::IsAheadOf in game/racers.h.
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a);

// CB3RacePosition::positionType: how the tags look (DrawTagSprite, src/vehicle/cartags.cpp). The game mode chooses.
enum ETagStyle
{
    TAGSTYLE_NONE          = 0,         // no tags
    TAGSTYLE_PLAIN         = 1,         // a blue triangle
    TAGSTYLE_REVENGE       = 2,         // red for a racer with a revenge due, orange for the one just hit
    TAGSTYLE_HEALTH        = 3,         // a triangle with a bar for the car's health; no game mode chooses it
    TAGSTYLE_REVENGE_NAMED = 4,         // as REVENGE, always with the racer's name
    TAGSTYLE_PURSUER       = 5          // with the name; red for a pursuer of the online Road Rage, else grey
};

// The tags over the rivals' cars during the race, not the results behind it: who gets a text, and which style is used.
struct CB3RacePosition                     // world+0x126B50
{
    int  enabled[6];                    // +0x00 the rival is near enough for a text; [0] is the farthest one (DrawRacePositions)
    int  count;                         // +0x18 frames 0 to 29; at 0 the order is worked out again
    int  localSlot;                     // +0x1C the best placed local player; no reader found
    int  positionType;                 // +0x20 ETagStyle, from the game mode's slot 11

    bool Prepare();                        // 0x0018E820 (this=ESI)
};

int CompareRacers(const void *a, const void *b);    // 0x0018E860 (qsort callback)
void __stdcall UpdateRacePosition(CB3RacePosition *r);   // 0x0018E890 (per-frame; ret 4)

#endif
