// Per-race statistics and goals, kept in the profile block at 0x0044CB20 (placeholder names; the
// profile itself has no header yet).
#ifndef GAMEMODES_RACESTATS_H
#define GAMEMODES_RACESTATS_H

#include "game/racers.h"

enum { kNumGoals = 20 };

// The goals set for this race (0x0044CFBC points at it; 0 when there are none). Only the per-goal
// thresholds are read here.
struct CGoalSet
{
    char     pad000[0x344];
    unsigned values[16];                // +0x344..+0x37C compared with CRaceStats::counts
};

// A race event as the stats see it (the first argument of 0x242E0).
struct CRaceEvent
{
    char    pad0000[0x15DC];
    CRacer *racer;                      // +0x15DC (the local player's racer: g_raceState.racerPool)
};

struct SGoalFlags { bool f[kNumGoals]; };

// 0x0044D620 (profile +0xB00): which goals are met, and the counters the goals test.
struct CRaceStats
{
    bool     goalMet[kNumGoals];        // +0x00
    unsigned counts[14];                // +0x14

    // 0x0001B4A0 (this=EAX, event=EDX, flag=BL): count the event.
    void Record(const CRaceEvent *event, bool flag);

    void Reset(const bool *saved)
    {
        *(SGoalFlags *)goalMet = *(const SGoalFlags *)saved;
        counts[0] = 0;
        counts[1] = 0;
        counts[2] = 0;
        counts[3] = 0;
        counts[4] = 0;
        counts[5] = 0;
        counts[6] = 0;
        counts[7] = 0;
        counts[8] = 0;
        counts[9] = 0;
        counts[10] = 0;
        counts[11] = 0;
        counts[12] = 0;
        counts[13] = 0;
    }
};

extern CGoalSet  *g_goalSet;            // 0x0044CFBC
extern bool       g_savedGoalMet[kNumGoals];    // 0x0044D00B (profile +0x4EB)
extern CRaceStats g_raceStats;          // 0x0044D620

// 0x0001D2C0 (set=EDX, goal=EDI, ret AL): whether a goal's counter reached its target.
bool IsGoalMet(const CGoalSet *set, int goal);

// A racer's result (copied into CRaceProgress+0x308 by 0x197750; 0 clears it).
struct CRaceResult
{
    char data[0x14];
};

// 0x00197750 (result=EAX, progress on the stack, ret 4). MERGE ITEM: this is a CRaceProgress
// member with `this` on the stack (include/game/racers.h isn't owned here), declared as the
// equivalent __stdcall function for now.
void __stdcall SetRaceResult(const CRaceResult *result, CRaceProgress *progress);

// MERGE ITEM (include/game/racers.h): racer fields used by the game modes that the shared
// CRaceProgress layout doesn't name yet (offsets from the racer).
inline float &RacerStartTimer(CRacer *r) { return *(float *)((char *)r + 0x13A0); }    // progress+0x2D0
inline int   &RacerMessage(CRacer *r)    { return *(int *)((char *)r + 0x1334); }      // progress+0x264
inline float &RacerMessageTime(CRacer *r) { return *(float *)((char *)r + 0x1338); }   // progress+0x268
inline CRacer *&RacerOpponent(CRacer *r) { return *(CRacer **)((char *)r + 0x13F4); }  // progress+0x324
inline int   &RacerRemote(CRacer *r)     { return *(int *)((char *)r + 0x27D0); }      // progress+0x1700

#endif
