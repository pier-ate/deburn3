// The race-results block in the world object (world+0x126B50) and the racer ordering used to
// fill it (placeholder names; vehicle_011).
#ifndef VEHICLE_RACERESULTS_H
#define VEHICLE_RACERESULTS_H

#include "game/racers.h"

// 0x00194200 (b=ECX, a=EDX, ret AL): whether `a` is ahead of `b`. MERGE ITEM: a CRaceProgress
// member in include/game/racers.h (not owned here), declared as the equivalent __fastcall
// function for now.
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a);

struct CRaceResults                     // world+0x126B50
{
    int  enabled[6];                    // +0x00
    int  count;                         // +0x18
    int  localSlot;                     // +0x1C
    int  modeValue;                     // +0x20 the game mode's slot 11

    bool Init();                        // 0x0018E820 (this=ESI)
};

int CompareRacers(const void *a, const void *b);    // 0x0018E860 (qsort callback)
void __stdcall UpdateRaceResults(CRaceResults *r);   // 0x0018E890 (per-frame; ret 4)

#endif
