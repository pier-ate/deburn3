// Per-race statistics and goals, kept in the profile block at 0x0044CB20 (placeholder names; the
// profile itself has no header yet).
#ifndef GAMEMODES_RACESTATS_H
#define GAMEMODES_RACESTATS_H

#include "game/racers.h"

enum { kNumGoals = 20 };

// The goal view of the current SProfileRecord (game/savegame.h; g_profile 0x0044CFBC points at it, 0
// when there is no profile). Only the per-goal thresholds (SProfileRecord::goalCounts) are read here.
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
    unsigned counts[15];                // +0x14 (q17x: 15, not 14: the game counts, compares and saves +0x4C too, 0x1B58E 0x1D40A 0x1B96D;
                                        // with 14 the last one lay in the next object of our link, the radial blur's g_blurTabA)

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
        counts[13] = 0;                 // the game leaves counts[14] as it is (0x2426C-0x242C4 end with [0x44D668])
    }
};
typedef char CheckSize_CRaceStats[sizeof(CRaceStats) == 0x50 ? 1 : -1];

// 0x0044CFBC (once g_goalSet here) is g_profile in game/savegame.h: the game stores the record address
// 0x44CB20 into it (0x15CC9, 0x161D5). CGoalSet is only the goal view of that SProfileRecord (esc315).
// The goals reached so far: g_calculatedData.m_targetMet (profile/calculateddata.h).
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

// The racer fields the game modes use (startTimer, message, messageTime, opponent, playerIndex)
// are CRaceProgress members (include/game/racers.h).

#endif
