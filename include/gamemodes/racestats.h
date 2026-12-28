// Per-race statistics and goals, kept in the profile record at 0x0044CB20 (the whole record: game/savegame.h).
#ifndef GAMEMODES_RACESTATS_H
#define GAMEMODES_RACESTATS_H

#include "game/racers.h"

enum { kNumGoals = 20 };

// The goal view of the current SProfileRecord (game/savegame.h; g_profile 0x0044CFBC points at it, 0
// when there is no profile). Only the best counts (SProfileRecord::goalCounts) and the online takedowns are read here.
struct CGoalSet
{
    char     pad000[0x200];
    unsigned onlineTakedowns;           // +0x200
    char     pad204[0x344 - 0x204];
    unsigned values[15];                // +0x344..+0x37C compared with CRaceStats::counts
};

// The racer that was taken down, as the stats get it (the first argument of 0x242E0): progress.takenDownBy is who did it and
// progress.lastHit how.
struct CRaceEvent : public CRacer
{
};

// The flags of all goals, to copy them as a whole.
struct SGoalFlags { bool f[kNumGoals]; };

// 0x0044D620 (profile +0xB00): which goals are met, and the counters the goals test.
struct CRaceStats
{
    bool     goalMet[kNumGoals];        // +0x00
    unsigned counts[15];                // +0x14 (15: the game counts, compares and saves +0x4C too, 0x1B58E 0x1D40A 0x1B96D)

    // 0x0001B4A0 (this=EAX, event=EDX, flag=BL): count a takedown (flag: in a road rage).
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

// CGoalSet is a view of the goals in the profile record that g_profile (0x0044CFBC, game/savegame.h) points to.
// The goals reached so far: g_calculatedData.m_targetMet (profile/calculateddata.h).
extern CRaceStats g_raceStats;          // 0x0044D620

// 0x0001D2C0 (set=EDX, goal=EDI, ret AL): whether a goal's counter reached its target.
bool IsGoalMet(const CGoalSet *set, int goal);

// What caused a racer's crash (copied into CRaceProgress::lastHit by 0x197750, the start of the crash; 0 clears it). The same
// record as score/scorestate.h's CAwardTracker, with one word more.
struct CRaceResult
{
    char data[0x14];
};

// 0x00197750 (result=EAX, progress on the stack, ret 4). Really a member of CRaceProgress
// (game/racers.h) with `this` on the stack, declared as the equivalent __stdcall function.
void __stdcall HandleCrashStart(const CRaceResult *result, CRaceProgress *progress);

#endif
