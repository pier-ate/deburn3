// Per-race statistics and goals, kept in the profile record at 0x0044CB20 (the whole record: game/savegame.h).
#ifndef GAMEMODES_RACESTATS_H
#define GAMEMODES_RACESTATS_H

#include "game/racers.h"

enum { kNumGoals = 20 };

// The takedowns of one race, counted by kind: the index of CRaceStats::counts, CGoalSet::values and SProfileRecord::goalCounts
// (the best of each). What each one counts: CRaceStats::Record (profile/profile.cpp). In a road rage bus, tram, trailer, wall and
// aftertouch are not counted.
enum ETakedownCount
{
    TDCOUNT_CAR        = 0,             // into a traffic car, and so on
    TDCOUNT_BUS        = 1,
    TDCOUNT_TRAM       = 2,
    TDCOUNT_BIG_RIG    = 3,
    TDCOUNT_TRAILER    = 4,             // a big rig counts here too
    TDCOUNT_WALL       = 5,
    TDCOUNT_AFTERTOUCH = 6,
    TDCOUNT_PSYCHE_OUT = 7,
    TDCOUNT_TRAFFIC    = 8,             // into any traffic; no target asks for it
    TDCOUNT_RACE       = 9,             // all of a race that is no road rage
    TDCOUNT_ROAD_RAGE  = 10,            // all of a road rage
    TDCOUNT_DOUBLE     = 11,
    TDCOUNT_TRIPLE     = 12,
    TDCOUNT_RAMPAGE    = 13,            // five in a row
    TDCOUNT_REVENGE    = 14
};

// g_goalTypes, what each of the 20 takedown targets asks for. The texts 0xB3D to 0xB50 ("2 WALL TAKEDOWNS IN A RACE" ..) stand in
// the order of the targets.
enum EGoalType
{
    GOALTYPE_WALL       = 0,
    GOALTYPE_CAR        = 1,
    GOALTYPE_BIG_RIG    = 2,
    GOALTYPE_BUS        = 3,
    GOALTYPE_TRAM       = 4,
    GOALTYPE_TRAILER    = 5,
    GOALTYPE_RACE       = 6,            // so many in one race
    GOALTYPE_ROAD_RAGE  = 7,            // so many in one road rage
    GOALTYPE_DOUBLE     = 8,
    GOALTYPE_TRIPLE     = 9,
    GOALTYPE_AFTERTOUCH = 10,
    GOALTYPE_RAMPAGE    = 11,
    GOALTYPE_REVENGE    = 12,
    GOALTYPE_PSYCHE_OUT = 13,
    GOALTYPE_TOTAL      = 14            // so many in all, online and offline
};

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
    unsigned counts[15];                // +0x14 by ETakedownCount (15: the game counts, compares and saves +0x4C too, 0x1B58E 0x1D40A 0x1B96D)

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
        counts[13] = 0;                 // the game leaves counts[14] as it is (the last store, 0x242BE, is to 0x44D668)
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
