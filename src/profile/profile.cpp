// The player's progress: which races, crash events, cars and tracks a profile has unlocked, its medals and its goals. All of it
// is worked out anew from the saved record (ApplyProfile) into g_calculatedData. What this file calls a "vehicle" with an
// index of 0 to 99 is a crash event, an "event" (0 to 72) a race; a level is the best medal: 0 or less none, 3 gold.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/inobject.h"
#include <xtl.h>
#include "game/savegame.h"
#include "profile/calculateddata.h"
#include "core/rdataconst.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "core/conv.h"
#include "frontend/flowscreens.h"
#include "game/racers.h"
#include "cg1/cgsid.h"


// Track and car lookups elsewhere.
// g_game.trackList (0x004D3000) and CIdList::Find (0x1575F0, this=ECX, ret 8): assets/idlist.h.
#include "assets/idlist.h"
#include "core/maths.h"
#include <math.h>
#include <string.h>
#include "gamemodes/racestats.h"
#include "game/raceobj.h"               // g_race.trackList
#include "assets/trackregion.h"         // TrackRegionAt (Func_1D4C0)
int FindTrackIndex(CgsID id);                                   // 0x158640 (cdecl)
bool IsCarEarned(const SProfileRecord *record, int car);        // 0x1CBC0 (car=EAX, record=ECX)
bool IsGoalDone(const SProfileRecord *record, int goal);        // 0x1D1D0 (record=EDX, goal=EDI)

// What ResetProfile (0x1B5C0) needs (profile block 0x44CB20).
void ResetProfileRecord(SProfileRecord *record);         // 0x1AF70 (record=EDX)
bool ClearUnlocks(SProfileUnlocks *dst);           // 0x1B2B0 (dst=EDX)
extern int  g_profileResets;                        // 0x0044CFC0 (g_profile+4)
extern const int g_goalCarTable[20];                // 0x0039FB00
bool ResetCalculatedData(CB3ProfileCalculatedData *data); // 0x1B3A0 (data=EDX)
void UpdateCupFlags();                              // 0x1CED0

static inline int FindCarIdx(CgsID id)       // inlined copy of FindCarIndex (0x158A60)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

// UpdateLongestOncoming/B's view of a record: 36 per-track bests (best[0] at +0x20C or +0x2A0).
struct SBestViewA { char pad[0x20C]; float best[kNumTrackVariants]; };
struct SBestViewB { char pad[0x2A0]; float best[kNumTrackVariants]; };

const CgsID kNoCar = 0x5B55839B95EB4000ui64;

static inline CgsID CarIdOf(int index)
{
    if (index == -1)
        return 0;
    CgsID id;
    if (index < NUM_CARS)
        id = g_carIds[index];
    else
        id = kNoCar;
    return id;
}


#include "frontend/randomunlock.h"

#include "core/textbank.h"

// FUNCTION: 0x0001af40
// Floor (core/maths.h) as an ordinary function. ONLY-MATCHING: `extern inline` must stay, the callers depend on it (0xC6720).
extern inline __declspec(noinline) float FloorF(float x)
{
    return Floor(x);
}

// The bounded copy the game inlines three times below: at most n characters, the terminator
// written at dst[n] when the source is longer.
static __forceinline void ProfileCopyName(unsigned short *dst, const unsigned short *src, int n)
{
    unsigned short *end = dst + n;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

// FUNCTION: 0x0001af70
// Resets a profile record to a fresh profile: default name ("BURNOUT") and two other default
// strings, all counters and best times cleared, id tables set to -1, record marked empty.
void ResetProfileRecord(SProfileRecord *record)
{
    char *base = (char *)record;
    *(float *)(base + 4) = 0.0f;
    ProfileCopyName((unsigned short *)(base + 0x08), g_textBank->strings[0xC8], 8);
    ProfileCopyName((unsigned short *)(base + 0x1A), g_textBank->strings[0x1A4], 8);
    ProfileCopyName((unsigned short *)(base + 0x2C), g_textBank->strings[0x1A5], 8);
    for (int i = 0; i < 2; i++)
        ((int *)(base + 0x40))[i] = 0;
    for (int i = 0; i < 0x43; i++)
        ((int *)(base + 0x48))[i] = 0;
    *(int *)(base + 0x154) = 0;
    *(int *)(base + 0x158) = 0;
    *(int *)(base + 0x15C) = 0;
    *(int *)(base + 0x160) = 0;
    *(int *)(base + 0x164) = 0;
    *(int *)(base + 0x168) = 0;
    *(int *)(base + 0x16C) = 0;
    for (int i = 0; i < 0x24; i++)
        ((int *)(base + 0x170))[i] = 0;
    *(int *)(base + 0x200) = 0;
    *(int *)(base + 0x204) = 0;
    *(int *)(base + 0x208) = 0;
    for (int i = 0; i < 0x24; i++) {
        ((float *)(base + 0x20C))[i] = 0.0f;
        ((float *)(base + 0x2A0))[i] = 0.0f;
    }
    *(int *)(base + 0x29C) = 0;
    *(int *)(base + 0x330) = 0;
    *(int *)(base + 0x334) = 0;
    *(int *)(base + 0x338) = 0;
    *(int *)(base + 0x33C) = 0;
    *(int *)(base + 0x340) = 0;
    *(int *)(base + 0x348) = 0;
    *(int *)(base + 0x34C) = 0;
    *(int *)(base + 0x354) = 0;
    *(int *)(base + 0x358) = 0;
    *(int *)(base + 0x35C) = 0;
    *(int *)(base + 0x360) = 0;
    *(int *)(base + 0x364) = 0;
    *(int *)(base + 0x368) = 0;
    *(int *)(base + 0x378) = 0;
    *(int *)(base + 0x37C) = 0;
    *(int *)(base + 0x344) = 0;
    *(int *)(base + 0x350) = 0;
    *(int *)(base + 0x370) = 0;
    *(int *)(base + 0x374) = 0;
    *(int *)(base + 0x36C) = 0;
    for (int i = 0; i < 0x49; i++)
        base[0x386 + i] = (char)0xFF;
    for (int i = 0; i < 0x64; i++)
        base[0x3CF + i] = (char)0xFF;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = false;
    for (int i = 0; i < 10; i++)
        base[0x447 + i] = 0;
    for (int i = 0; i < 67; i++)
        record->carOwned[i] = false;
    base[0x384] = 0;
    *(int *)(base + 0x380) = -1;
    record->empty = true;
    base[0x494] = (char)0xFF;
    base[0x495] = (char)0xFF;
    base[0x496] = (char)0xFF;
    base[0x497] = (char)0xFF;
    base[0x498] = (char)0xFF;
    base[0x499] = (char)0xFF;
    record->lastWasRace = true;
}

// FUNCTION: 0x0001b2b0
// Clears all unlock flags. The first group must be cleared by memset, the others by loops.
bool ClearUnlocks(SProfileUnlocks *dst)
{
    memset(dst->m_carUnlocked, 0, sizeof(dst->m_carUnlocked));
    for (int i = 0; i < 20; i++)
        dst->m_targetMet[i] = false;
    for (int i = 0; i < kNumEvents; i++)
        dst->m_eventUnlocked[i] = 0;
    for (int i = 0; i < kNumCrashEventIds; i++)
        dst->m_crashUnlocked[i] = 0;
    for (int i = 0; i < kNumTrackVariants; i++)
        dst->m_trackOpen[i] = false;
    for (int i = 0; i < 10; i++)
        dst->m_specialUnlocked[i] = false;
    for (int i = 0; i < 10; i++)
        dst->m_specialGold[i] = false;
    for (int i = 0; i < 20; i++)
        dst->m_signatureDone[i] = false;
    for (int i = 0; i < 10; i++)
        dst->m_headlineDone[i] = false;
    for (int i = 0; i < 5; i++)
        dst->m_seriesOpen[i] = false;
    for (int i = 0; i < 3; i++)
        dst->m_videoOpen[i] = false;
    return true;
}

// FUNCTION: 0x0001b3a0
// Reset the whole block: the flags, no car and no tracks (-1), every count 0 (all but m_medalsByKind, which only 0x1D4C0 clears).
bool ResetCalculatedData(CB3ProfileCalculatedData *data)
{
    ClearUnlocks(data);
    data->m_oncomingDistance = 0.0f;
    data->m_driftDistance = 0.0f;
    data->m_favouriteCar = -1;
    data->m_oncomingTrack = -1;
    data->m_driftTrack = -1;
    data->m_onlineSlamPercent = 0;
    data->m_offlineSlamPercent = 0;
    data->m_numGold = 0;
    data->m_numSignatures = 0;
    data->m_offlineTakedowns = 0;
    data->m_percentComplete = 0;
    data->m_numCarsUnlocked = 0;
    data->m_numTargetsMet = 0;
    data->m_numEventsUnlocked = 0;
    data->m_numCrashesUnlocked = 0;
    data->m_numTracksOpen = 0;
    data->m_numSpecialGold = 0;
    // must stay loops
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[0] = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[1] = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[2] = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[3] = 0;
    data->m_numCompleted = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].total = 0;
    data->m_numHeadlines = 0;
    return true;
}

extern const signed char g_rankTable[20];       // 0x0039DD20 (rank within a block of 20 unlockables)
CVehicle      *FindVehicle(int index);          // 0x157760 (cdecl)
CVehicleClass *FindVehicleClass(int index);     // 0x157850 (cdecl)

// FUNCTION: 0x0001b4a0
// Counts a race event for the local player into the stats counters (flag selects the alternate
// counter set).
void CRaceStats::Record(const CRaceEvent *event, bool flag)
{
    if (event->racer != g_raceState.racerPool)
        return;
    if (flag)
        counts[10]++;
    else
        counts[9]++;
    const char *eventBytes = (const char *)event;
    const char *raceBytes = (const char *)&g_raceState;
    if (eventBytes[0x13D9] && *(const char *const *)(eventBytes + 0x13E0)) {
        counts[8]++;
        switch (*(const signed char *)(*(const char *const *)(eventBytes + 0x13E0) + 0x173)) {
        case 1:
            counts[0]++;
            break;
        case 5:
            if (!flag)
                counts[1]++;
            break;
        case 8:
            if (!flag)
                counts[2]++;
            break;
        case 4:
            counts[3]++;
        case 11:
            if (!flag)
                counts[4]++;
            break;
        }
    }
    if (eventBytes[0x13D8] && !flag)
        counts[5]++;
    if (raceBytes[0x1247])
        counts[7]++;
    if (raceBytes[0x1248] && !flag)
        counts[6]++;
    if (*(const int *)(raceBytes + 0x1354) == 2 || *(const int *)(raceBytes + 0x1368) == 2)
        counts[11]++;
    if (*(const int *)(raceBytes + 0x1354) == 3 || *(const int *)(raceBytes + 0x1368) == 3)
        counts[12]++;
    if (*(const int *)(raceBytes + 0x135C) == 5)
        counts[13]++;
    if (raceBytes[0x1246])
        counts[14]++;
}

// FUNCTION: 0x0001b5c0
// Reset a profile record and the live tables derived from it (record=EBX; callers keep it there).
bool ResetProfile(SProfileRecord *record)
{
    ResetProfileRecord(record);
    memset(g_raceStats.goalMet, 0, 20);
    ResetCalculatedData(&g_calculatedData);
    ClearUnlocks(&g_profileCopyB);
    memcpy(&g_profileCopyA, &g_calculatedData, sizeof(g_calculatedData));
    ApplyProfile(record);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    g_profileResets++;
    return true;
}

struct SClampView { char pad[0x40]; int value; };    // +0x40 of the block 0x1B6F0 works on

// A vehicle's lookup key at +0x28 (the field behind the 0x1B640 search).
struct CVehicleKeyView
{
    char          pad00[0x28];
    int           key;                  // +0x28
    char          pad2C[0x34 - 0x2C];
    CVehicleInfo *info;                 // +0x34
    char          pad38[0x40 - 0x38];
};

// A vehicle class from its vehicles pointer on (0x18 bytes in all).
struct SClassTail
{
    CVehicle *vehicles;                 // +0x10 of the class
    int       numVehicles;              // +0x14
    char      pad08[0x10];
};

// FUNCTION: 0x0001b640
// The id of the first vehicle in the database whose key matches (0 = none).
CgsID __stdcall FindVehicleIdByKey(int key)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            int numVehicles = cls->numVehicles;
            for (int i = 0; i < numVehicles; i++) {
                CVehicleKeyView *v = &((CVehicleKeyView *)cls->vehicles)[i];
                if (v->key == key)
                    return v->info->id;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x0001b6f0
// Add to a clamped counter in a profile-like block (this=EAX, amount=ECX).
void AddClamped(SProfileRecord *record, int amount)
{
    SClampView *view = (SClampView *)record;
    view->value += amount;
    int v = view->value;
    v = Max(v, 0);
    v = Min(v, 1999999999);
    view->value = v;
}

// Max and Min of core/maths.h. ONLY-MATCHING: ApplyProfile and AddCrashDamage must use them through these two.
static __forceinline int MaxI(int a, int b)
{
    return Max(a, b);
}
static __forceinline int MinI(int a, int b)
{
    return Min(a, b);
}

int HighestCrashEventRank();                                       // 0x1E050
bool __stdcall IsNewRace(int best, SProfileRecord *profile, int event);
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int entry, int x);
bool __stdcall RegionHasNewEvent(bool flag, SProfileRecord *record, int region);   // flag=EAX, record=EBX

// The front end's selection: +0x34 points to an entry whose id (+8) names an event or a vehicle.
struct SFeSelectView
{
    char          pad00[0x34];
    CVehicleInfo *info;                 // +0x34
};
// The profile record as 0x1DFC0 sees it: the best level headlineDone per event/vehicle at +0x386/+0x3CF
// and the current selection at +0x380 and +0x494.
struct SSelectView
{
    char pad000[0x380];
    int  pendingIndex;                     // +0x380
    char pendingMedal;                     // +0x384
    char pendingIsRace;                   // +0x385
    char raceMedal[0x3CF - 0x386];     // +0x386
    char crashMedal[0x494 - 0x3CF];   // +0x3CF
    char lastRace;                    // +0x494
    char lastCrashEvent;                  // +0x495
    char lastRaceMedal;                   // +0x496
    char lastCrashMedal;                 // +0x497
    char prevRaceMedal;                // +0x498
    char prevCrashMedal;              // +0x499
    char lastWasRace;                       // +0x49A
};

// Profile crashDamage (+0x44) and per-milestone flags (+0x447) as 0x1B760 sees them.
struct SProfileTotalView { char pad00[0x44]; int crashDamage; char pad48[0x447 - 0x48]; bool headlineDone[10]; };
extern const signed char g_milestoneTrack[10];  // 0x0039DE40 track index of each milestone
extern const unsigned g_milestoneNeed[10];      // 0x0039DE4C crashDamage needed

// FUNCTION: 0x0001b760
// Adds the damage of a crash (probably in dollars) to the profile's crashDamage and marks the headline that this much damage earns on
// this track. `a` and `b` are the two halves of the track's id.
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    SProfileTotalView *view = (SProfileTotalView *)profile;
    view->crashDamage += delta;
    int v = view->crashDamage;
    v = MaxI(v, 0);
    v = MinI(v, 1999999999);
    view->crashDamage = v;
    union { CgsID q; struct { int lo, hi; } d; } id;
    id.d.lo = a;
    id.d.hi = b;
    int track = FindTrackIndex(id.q);
    for (int i = 0; i < 10; i++) {
        int t = g_milestoneTrack[i];
        if (track == t || track == t + 1) {
            if ((unsigned)delta >= g_milestoneNeed[i]) {
                view->headlineDone[i] = true;
                return;
            }
        }
    }
}

extern const int g_vehicleCategory[0x43];       // 0x0039FEA8 (frontend/online/gameoptions.h)

// FUNCTION: 0x0001b820
// Adds `amount` takedowns to a record's counters per car class and per track, raises its best counts per race to those of this
// race, and adds the takedowns to the total of the online ones at +0x200 if `addToTotal`.
void __stdcall IncreaseTakeDownTotal(int amount, SProfileRecord *record, CgsID car, CgsID track, bool addToTotal)
{
    char *base = (char *)record;
    int carIndex = FindCarIndex(car);
    if (carIndex != -1)
    {
        int category = g_vehicleCategory[carIndex];
        ((int *)(base + 0x154))[category] += amount;
    }
    int trackIndex = FindTrackIndex(track);
    if (trackIndex != -1)
        *(int *)(base + 0x170 + trackIndex * 4) += amount;
    const unsigned *stats = g_raceStats.counts;
    unsigned *goal = (unsigned *)(base + 0x344);
    if (stats[0] > goal[0])
        goal[0] = stats[0];
    if (stats[1] > goal[1])
        goal[1] = stats[1];
    if (stats[2] > goal[2])
        goal[2] = stats[2];
    if (stats[3] > goal[3])
        goal[3] = stats[3];
    if (stats[4] > goal[4])
        goal[4] = stats[4];
    if (stats[5] > goal[5])
        goal[5] = stats[5];
    if (stats[6] > goal[6])
        goal[6] = stats[6];
    if (stats[7] > goal[7])
        goal[7] = stats[7];
    if (stats[8] > goal[8])
        goal[8] = stats[8];
    if (stats[9] > goal[9])
        goal[9] = stats[9];
    if (stats[10] > goal[10])
        goal[10] = stats[10];
    if (stats[11] > goal[11])
        goal[11] = stats[11];
    if (stats[12] > goal[12])
        goal[12] = stats[12];
    if (stats[13] > goal[13])
        goal[13] = stats[13];
    if (stats[14] > goal[14])
        goal[14] = stats[14];
    if (addToTotal) {
        int *totalPtr = (int *)(base + 0x200);
        *totalPtr += amount;
        int total = *totalPtr;
        total = Max(total, 0);
        total = Min(total, 1999999999);
        *totalPtr = total;
    }
}

// FUNCTION: 0x0001ba00
// Notes a new longest distance in the oncoming lane on a track; if it is the best of all tracks also the car. The flag with
// `break` must stay.
void SProfileRecord::UpdateLongestOncoming(float value, CgsID car, CgsID track)
{
    SBestViewA *view = (SBestViewA *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (view->best[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = FindCarIdx(car);
            if (c != -1)
                oncomingCar = c;
        }
        view->best[t] = value;
    }
}

// FUNCTION: 0x0001ba90
CgsID GetLongestOncomingTrack()
{
    if (g_calculatedData.m_oncomingTrack == -1)
        return 0;
    return g_trackVariants[g_calculatedData.m_oncomingTrack];
}

// FUNCTION: 0x0001bab0
CgsID GetLongestOncomingVehicle(const SProfileRecord *record)
{
    if (record->oncomingCar == -1)
        return 0;
    CgsID id;
    if (record->oncomingCar < NUM_CARS)
        id = g_carIds[record->oncomingCar];
    else
        id = kNoCar;
    return id;
}

// FUNCTION: 0x0001baf0
// The same for the longest drift.
void SProfileRecord::UpdateLongestDrift(float value, CgsID car, CgsID track)
{
    SBestViewB *view = (SBestViewB *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (view->best[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = FindCarIdx(car);
            if (c != -1)
                driftCar = c;
        }
        view->best[t] = value;
    }
}

// FUNCTION: 0x0001bb80
CgsID GetLongestDriftTrack()
{
    if (g_calculatedData.m_driftTrack == -1)
        return 0;
    return g_trackVariants[g_calculatedData.m_driftTrack];
}

// FUNCTION: 0x0001bba0
CgsID GetLongestDriftVehicle(const SProfileRecord *record)
{
    if (record->driftCar == -1)
        return 0;
    CgsID id;
    if (record->driftCar < NUM_CARS)
        id = g_carIds[record->driftCar];
    else
        id = kNoCar;
    return id;
}

void CommitPendingMedal(SProfileRecord *record);         // 0x1BBE0

// FUNCTION: 0x0001bbe0
// Takes the new best level of the last race or crash event (pendingIndex/pendingMedal) over into the tables. For a crash event the
// game reads the previous level from the table of the races, probably a mistake of its own.
void CommitPendingMedal(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    int index = r->pendingIndex;
    if (index == -1)
        return;
    char zero = 0;
    char prev;
    if (r->pendingIsRace != zero) {
        prev = r->raceMedal[index];
        r->prevRaceMedal = prev;
        r->raceMedal[index] = r->pendingMedal;
        r->lastRace = (char)r->pendingIndex;
        r->lastWasRace = 1;
        r->lastRaceMedal = r->pendingMedal;
    } else {
        prev = r->raceMedal[index];
        r->prevCrashMedal = prev;
        r->crashMedal[index] = r->pendingMedal;
        r->lastCrashEvent = (char)r->pendingIndex;
        r->lastWasRace = zero;
        r->lastCrashMedal = r->pendingMedal;
    }
    r->pendingIndex = -1;
    r->pendingMedal = zero;
}

// FUNCTION: 0x0001bc90
// Mark the goals set in a 20-bit mask as done.
void MarkGoals(SProfileRecord *record, const unsigned *mask)
{
    for (int i = 0; i < 20; i++) {
        if (mask[0x2A] & (1 << i))
            record->goalDone[i] = true;
    }
}

// Must be a member although it does not use `this`.
// FUNCTION: 0x0001bcc0
bool SProfileRecord::IsTrackOpen(CgsID id)
{
    if (g_game.trackList.Find(id) < 0)
        return false;
    int t = FindTrackIndex(id);
    if (t == -1)
        return true;
    return g_calculatedData.m_trackOpen[t];
}

// FUNCTION: 0x0001bd10
CgsID GetFavouriteVehicleID()
{
    return CarIdOf(g_calculatedData.m_favouriteCar);
}

// FUNCTION: 0x0001bd50
// Marks the record as used and stamps it with the time: seconds since 2000, every month counted as 31 days.
void SProfileRecord::Stamp()
{
    SYSTEMTIME t;
    GetSystemTime(&t);
    empty = false;
    timestamp = (((((((unsigned)t.wYear % 100) * 12 + t.wMonth - 1) * 31 + t.wDay - 1) * 24 + t.wHour) * 60
                  + t.wMinute) * 60) + t.wSecond;
}

bool AllGoalsDoneFor(int key);                          // 0x1D010 (key=ECX)

// FUNCTION: 0x0001bdb0
// The next cup after `cup` whose goals are done but which still has fewer than five car goals
// done in the copy (-1 = none). The second argument is unused.
int __fastcall NextOpenCup(int cup, int unusedEdx, int unusedStack)
{
    CONV_STACK(unusedStack);
    for (cup++; cup < 4; cup++) {
        if (!AllGoalsDoneFor(cup))
            continue;
        int count = 0;
        for (int i = 0; i < 20; i++) {
            if (g_goalCarTable[i] == cup && g_profileCopyB.m_targetMet[i])
                count++;
        }
        if (count < 5)
            return cup;
    }
    return -1;
}
void __stdcall EvaluateChallengeUnlocking(SProfileRecord *record);
void __stdcall EvaluateMedals(SProfileRecord *record);
void EvaluateFavourites(SProfileRecord *record);         // record=ESI
void EvaluateGameCounts(SProfileRecord *record);         // record=ESI
void EvaluateHeadlines(SProfileRecord *record);         // record=EAX
void __stdcall EvaluateTrackUnlocking(SProfileRecord *record);
void EvaluateMovieUnlocking(SProfileRecord *record);         // record=ESI
void UpdateUnlockedCars(const SProfileRecord *record);
void UpdateCupFlags();
void UpdateGoals(const SProfileRecord *record);

// FUNCTION: 0x0001be60
// Applies a loaded profile record to the game state, then recomputes the 0-100 profile completion score.
void ApplyProfile(SProfileRecord *record)
{
    ResetCalculatedData(&g_calculatedData);
    CommitPendingMedal(record);
    EvaluateChallengeUnlocking(record);
    EvaluateMedals(record);
    EvaluateFavourites(record);
    EvaluateGameCounts(record);
    for (int i = 0; i < 20; i++)
        g_calculatedData.m_signatureDone[i] = record->goalDone[i];
    EvaluateHeadlines(record);
    UpdateGoals(record);
    UpdateUnlockedCars(record);
    EvaluateTrackUnlocking(record);
    UpdateCupFlags();
    EvaluateMovieUnlocking(record);
    float progress = MaxF((float)(g_calculatedData.m_medals[3].total + g_calculatedData.m_numCarsUnlocked - 3), 0.0f);   // the order of the sum must stay
    float curve = (float)pow(2.0, (double)(progress * 0.00421940908f));
    g_calculatedData.m_percentComplete = (int)Floor(curve * g_k3A2928 - g_k3A2928 + 0.5f);
    int score = MaxI(g_calculatedData.m_percentComplete, 0);
    g_calculatedData.m_percentComplete = MinI(score, 100);
}


// FUNCTION: 0x0001bfd0
// Unlocks everything (for testing): all medals gold, every car, goal and headline, all bests 10000, all counters 1000.
void UnlockEverything(SProfileRecord *record)
{
    char *raw = (char *)record;
    for (int i = 0; i < 0x49; i++) {
        g_calculatedData.m_eventUnlocked[i] = 1;
        raw[0x386 + i] = 3;
    }
    g_calculatedData.m_numEventsUnlocked = 0x49;
    raw[0x494] = 0x48;
    for (int i = 0; i < 100; i++) {
        g_calculatedData.m_crashUnlocked[i] = 1;
        raw[0x3CF + i] = 3;
    }
    g_calculatedData.m_numCrashesUnlocked = 100;
    raw[0x495] = 99;
    for (int i = 0; i < NUM_CARS; i++) {
        g_calculatedData.m_carUnlocked[i] = true;
        record->carOwned[i] = true;
    }
    g_calculatedData.m_numCarsUnlocked = NUM_CARS;
    for (int i = 0; i < 10; i++)
        raw[0x447 + i] = 1;
    for (int i = 0; i < 20; i++)
        g_calculatedData.m_targetMet[i] = true;
    g_calculatedData.m_numHeadlines = 10;
    g_calculatedData.m_numTargetsMet = 20;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = true;
    g_calculatedData.m_numSignatures = 20;
    for (int i = 0; i < 20; i++)
        g_calculatedData.m_targetMet[i] = true;
    for (int i = 0; i < 36; i++) {
        *(int *)(raw + 0x170 + i * 4) = 1000;
        *(float *)(raw + 0x20C + i * 4) = g_k3A340C;
        *(float *)(raw + 0x2A0 + i * 4) = g_k3A340C;
    }
    for (int i = 0; i < 7; i++)
        *(int *)(raw + 0x154 + i * 4) = 1000;
    record->oncomingCar = 0;
    record->driftCar = 0;
    *(int *)(raw + 0x200) = 1000;
    *(int *)(raw + 0x344) = 1000;
    *(int *)(raw + 0x348) = 1000;
    *(int *)(raw + 0x34C) = 1000;
    *(int *)(raw + 0x350) = 1000;
    *(int *)(raw + 0x354) = 1000;
    *(int *)(raw + 0x358) = 1000;
    *(int *)(raw + 0x35C) = 1000;
    *(int *)(raw + 0x360) = 1000;
    *(int *)(raw + 0x364) = 1000;
    *(int *)(raw + 0x368) = 1000;
    *(int *)(raw + 0x36C) = 1000;
    *(int *)(raw + 0x370) = 1000;
    *(int *)(raw + 0x374) = 1000;
    *(int *)(raw + 0x378) = 1000;
    *(int *)(raw + 0x37C) = 1000;
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
}

// FUNCTION: 0x0001c1d0
// Start a fresh profile: restore the live block from copy A, mark every event and vehicle level unset and zero the record's
// goals, owned cars, per-track counters and bests, then snapshot the block into copy B.
void LockEverything(SProfileRecord *record)
{
    SSelectView *view = (SSelectView *)record;
    char *raw = (char *)record;
    memcpy(&g_calculatedData, &g_profileCopyA, sizeof(g_calculatedData));
    for (int i = 0; i < 0x49; i++)
        view->raceMedal[i] = (char)0xFF;
    view->lastRace = (char)0xFF;
    for (int i = 0; i < 100; i++)
        view->crashMedal[i] = (char)0xFF;
    view->lastCrashEvent = (char)0xFF;
    for (int i = 0; i < 10; i++)
        raw[0x447 + i] = 0;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = false;
    for (int i = 0; i < 67; i++)
        record->carOwned[i] = false;
    memset(g_calculatedData.m_targetMet, 0, 20);
    for (int i = 0; i < 36; i++) {
        *(int *)(raw + 0x170 + i * 4) = 0;
        *(float *)(raw + 0x20C + i * 4) = 0.0f;
        *(float *)(raw + 0x2A0 + i * 4) = 0.0f;
    }
    for (int i = 0; i < 7; i++)
        *(int *)(raw + 0x154 + i * 4) = 0;
    *(int *)(raw + 0x200) = 0;
    *(int *)(raw + 0x344) = 0;
    *(int *)(raw + 0x348) = 0;
    *(int *)(raw + 0x34C) = 0;
    *(int *)(raw + 0x350) = 0;
    *(int *)(raw + 0x354) = 0;
    *(int *)(raw + 0x358) = 0;
    *(int *)(raw + 0x35C) = 0;
    *(int *)(raw + 0x360) = 0;
    *(int *)(raw + 0x364) = 0;
    *(int *)(raw + 0x368) = 0;
    *(int *)(raw + 0x36C) = 0;
    *(int *)(raw + 0x370) = 0;
    *(int *)(raw + 0x374) = 0;
    *(int *)(raw + 0x378) = 0;
    *(int *)(raw + 0x37C) = 0;
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
}

// ---- what ApplyProfile unlocks ----

// An entry of a vehicle-db class (0x40 bytes) as the unlock passes see it. Its info names either an
// event (FindEvent) or a vehicle (g_crashEventIds); info's own first id is the track variant.
struct SUnlockEntry
{
    char          pad00[0x1C];
    unsigned      flags;                // +0x1C 0 = always; 1 = the previous one played; 2 = record+0x40
                                        //       headlineDone `need`; 8 = by keys (0x10: any, else all); 4 = "played"
                                        //       means won; 0x20 = no earlier sibling played; 0x1C00 = mark won
    unsigned      need;                 // +0x20
    unsigned char keys[4];              // +0x24 FindVehicleIdByKey keys (0xFF = none)
    char          pad28[0x34 - 0x28];
    CVehicleInfo *info;                 // +0x34
    char          pad38[0x40 - 0x38];
};
struct SUnlockInfo { CgsID track; CgsID id; };  // CVehicleInfo with its first id named

static inline int VehicleSlot(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}
// FUNCTION: 0x0001c340
// Must stay: one set of variables for both passes, and the arrays cleared by loops.
// Which events (g_calculatedData.m_eventUnlocked) and vehicles (g_calculatedData.m_crashUnlocked) a record has unlocked, from the
// unlock rules of the vehicle database's entries.
void __stdcall EvaluateChallengeUnlocking(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    unsigned flags;
    bool result;
    unsigned any;
    bool played;
    CgsID id;
    int level;
    int g, i, c;
    CVehicleGroup *group;
    CVehicleClass *cls;
    SUnlockEntry *e;
    for (i = 0; i < kNumEvents; i++)
        g_calculatedData.m_eventUnlocked[i] = 0;
    for (i = 0; i < kNumUnlockables; i++)
        g_calculatedData.m_crashUnlocked[i] = 0;
    g_calculatedData.m_numEventsUnlocked = 0;
    g_calculatedData.m_numCrashesUnlocked = 0;
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                e = &((SUnlockEntry *)cls->vehicles)[i];
                int ev = FindEvent(e->info->id);
                if (ev == -1)
                    continue;
                if (e->flags & 0x1C00)
                    r->raceMedal[ev] = 3;
                if (e->flags == 0)
                    g_calculatedData.m_eventUnlocked[ev] = 1;
                if (e->flags & 1) {
                    if (ev != 0) {
                        if (r->raceMedal[ev - 1] > 0)
                            g_calculatedData.m_eventUnlocked[ev] = 1;
                    } else
                        g_calculatedData.m_eventUnlocked[0] = 1;
                }
                if ((e->flags & 2) && *(unsigned *)((char *)record + 0x40) >= e->need)
                    g_calculatedData.m_eventUnlocked[ev] = 1;
                // the entries its keys name have been played: all of them, or any one with flag 0x10
                if (e->flags & 8) {
                    flags = e->flags;
                    result = true;
                    any = flags & 0x10;
                    if (any)
                        result = false;
                    for (int k = 0; k < 4; k++) {
                        if (e->keys[k] != 0xFF) {
                            played = false;
                            id = FindVehicleIdByKey(e->keys[k]);
                            if (id == 0) {
                                if (any) {
                                    result = true;
                                    break;
                                }
                            } else {
                                level = 0;
                                int ev2 = FindEvent(id);
                                if (ev2 == -1) {
                                    int v2 = VehicleSlot(id);
                                    if (v2 != -1)
                                        level = r->crashMedal[v2];
                                } else {
                                    level = r->raceMedal[ev2];
                                }
                                if (flags & 4) {
                                    if (level == 3)
                                        played = true;
                                } else if (level > 0) {
                                    played = true;
                                }
                                if (any) {
                                    if (played) {
                                        result = true;
                                        break;
                                    }
                                } else if (!played) {
                                    result = false;
                                    break;
                                }
                            }
                        }
                    }
                    g_calculatedData.m_eventUnlocked[ev] = result;
                }
                if (e->flags & 0x20) {
                    flags = e->flags;
                    result = true;
                    for (int j = 0; j < i; j++) {
                        int ev2 = FindEvent(((SUnlockEntry *)cls->vehicles)[j].info->id);
                        if (ev2 == -1)
                            continue;
                        level = r->raceMedal[ev2];
                        if (flags & 4) {
                            if (level != 3) {
                                result = false;
                                break;
                            }
                        } else if (level > 0) {
                            result = false;
                            break;
                        }
                    }
                    g_calculatedData.m_eventUnlocked[ev] = result;
                }
                if (g_calculatedData.m_eventUnlocked[ev])
                    g_calculatedData.m_numEventsUnlocked++;
            }
        }
    }
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                e = &((SUnlockEntry *)cls->vehicles)[i];
                int v = VehicleSlot(e->info->id);
                if (v == -1)
                    continue;
                if (e->flags & 0x1C00)
                    r->crashMedal[v] = 3;
                if (e->flags == 0)
                    g_calculatedData.m_crashUnlocked[v] = 1;
                if (e->flags & 1) {
                    if (v != 0) {
                        if (r->crashMedal[v - 1] > 0 && g_calculatedData.m_crashUnlocked[v - 1])
                            g_calculatedData.m_crashUnlocked[v] = 1;
                    } else
                        g_calculatedData.m_crashUnlocked[0] = 1;
                }
                if ((e->flags & 2) && *(unsigned *)((char *)record + 0x40) >= e->need)
                    g_calculatedData.m_crashUnlocked[v] = 1;
                if (e->flags & 8) {
                    flags = e->flags;
                    result = true;
                    any = flags & 0x10;
                    if (any)
                        result = false;
                    for (int k = 0; k < 4; k++) {
                        if (e->keys[k] != 0xFF) {
                            played = false;
                            id = FindVehicleIdByKey(e->keys[k]);
                            if (id == 0) {
                                if (any) {
                                    result = true;
                                    break;
                                }
                            } else {
                                level = 0;
                                int ev2 = FindEvent(id);
                                if (ev2 == -1) {
                                    int v2 = VehicleSlot(id);
                                    if (v2 != -1)
                                        level = r->crashMedal[v2];
                                } else {
                                    level = r->raceMedal[ev2];
                                }
                                if (flags & 4) {
                                    if (level == 3)
                                        played = true;
                                } else if (level > 0) {
                                    played = true;
                                }
                                if (any) {
                                    if (played) {
                                        result = true;
                                        break;
                                    }
                                } else if (!played) {
                                    result = false;
                                    break;
                                }
                            }
                        }
                    }
                    g_calculatedData.m_crashUnlocked[v] = result;
                }
                if (e->flags & 0x20) {
                    flags = e->flags;
                    result = true;
                    for (int j = 0; j < i; j++) {
                        int v2 = VehicleSlot(((SUnlockEntry *)cls->vehicles)[j].info->id);
                        if (v2 == -1)
                            continue;
                        level = r->crashMedal[v2];
                        if (flags & 4) {
                            if (level != 3) {
                                result = false;
                                break;
                            }
                        } else if (level > 0) {
                            result = false;
                            break;
                        }
                    }
                    g_calculatedData.m_crashUnlocked[v] = result;
                }
                if (g_calculatedData.m_crashUnlocked[v])
                    g_calculatedData.m_numCrashesUnlocked++;
            }
        }
    }
}

extern const char g_eventSelectable[kNumEvents];    // 0x0039E2A8

static inline int EventMemberCount(CgsID cup)
{
    if (cup < kNumEventGroups)
        return g_eventGroupSizes[(int)cup];
    return 1;
}

static inline CgsID EventMemberOf(CgsID cup, int j)
{
    if (cup < kNumEventGroups)
        return g_eventGroups[(int)cup][j];
    return cup;
}

// FUNCTION: 0x0001c9d0 EvaluateTrackUnlocking
// Open the tracks of every unlocked, played event of the record (cups expand to their member events), then count the open tracks.
void __stdcall EvaluateTrackUnlocking(SProfileRecord *record)
{
    memset(g_calculatedData.m_trackOpen, 0, 9 * 4);
    for (int i = 0; i < kNumEvents; i++) {
        if (!g_calculatedData.m_eventUnlocked[i]) {
            continue;
        } else if (!g_eventSelectable[i]) {
            continue;
        } else if (0 >= ((const SSelectView *) record)->raceMedal[i]) {
            continue;
        }
        int count = EventMemberCount(g_events[i]);
        for (int j = 0; j < count; j++) {
            CgsID event = EventMemberOf(g_events[i], j);
            CgsID track = EventTrackOf(event);
            int index = TrackIndexOf(track);
            if (index != -1) {
                g_calculatedData.m_trackOpen[index] = true;
            }
        }
    }
    g_calculatedData.m_trackOpen[4] = true;
    // must count in the member itself, not in a local (0x44D164)
    g_calculatedData.m_numTracksOpen = 0;
    for (int i = 0; i < kNumTrackVariants; ++i) {
        if (g_calculatedData.m_trackOpen[i]) {
            ++g_calculatedData.m_numTracksOpen;
        }
    }
}

extern const CgsID g_carUnlockEvents[]; // 0x003A0620 the event that unlocks a car, by rank

// The unlock argument of car `car`: the event index for kinds 1/2, else its g_carRank value (0 for no car).
static inline int CarUnlockArg(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    int kind = g_carClass[car];
    int arg = (kind == 2 || kind == 1) ? FindEvent(g_carUnlockEvents[g_carRank[car]]) : g_carRank[car];
    return arg;
}

// The unlock kind of car `car` (0 = always earned, also for no car).
static inline unsigned CarUnlockKind(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    return g_carClass[car];
}

// FUNCTION: 0x0001cbc0 IsCarEarned
// Every kind must set `earned` and `break` to the one return; the two loops with `goto` must keep it.
// Whether car `car` (0..66) is earned under `record`, by its unlock kind g_carClass[car]: 0 always, 1 its race unlocked,
// 2 its race won with gold, 3 a whole series in gold, 4 points, 5 takedowns, 6 gold medals in races, 7 all races in gold,
// 8 all crash events in gold, 9 173 gold medals, 10 crash damage, 11 all signature takedowns, 12 all targets, 13 all special
// events in gold, 14 all headlines.
bool IsCarEarned(const SProfileRecord *record, int car)
{
    const unsigned char *r = (const unsigned char *)record;
    int arg = CarUnlockArg(car);
    bool earned = false;
    switch (CarUnlockKind(car)) {
    case 0:
        earned = true;
        break;
    case 2:
        if (r[0x386 + arg] != 3)
            break;
    case 1:
        if (g_calculatedData.m_eventUnlocked[arg])
            earned = true;
        break;
    case 3: {
        int lo, hi;
        switch (arg) {
        case 0: lo = 0; hi = 10; break;
        case 1: lo = 0x0B; hi = 0x17; break;
        case 2: lo = 0x18; hi = 0x25; break;
        case 3: lo = 0x26; hi = 0x36; break;
        case 4: lo = 0x37; hi = 0x48; break;
        default: lo = 0; hi = 10; break;
        }
        earned = true;
        for (int i = lo; i <= hi; i++) {
            if (r[0x386 + i] != 3) {
                earned = false;
                break;
            }
        }
        break;
    }
    case 4:
        if (*(const unsigned *)(r + 0x40) >= (unsigned)arg)
            earned = true;
        break;
    case 5:
        if ((unsigned)(*(const int *)(r + 0x200) + g_calculatedData.m_offlineTakedowns) >= (unsigned)arg)
            earned = true;
        break;
    case 6:
        if (g_calculatedData.m_medalsByKind[0].byLevel[3] + g_calculatedData.m_medalsByKind[2].byLevel[3] + g_calculatedData.m_medalsByKind[4].byLevel[3] >= arg)    // the order of the sum must stay
            earned = true;
        break;
    case 7:
        earned = true;
        for (int i = 0; i < 0x49; i++) {
            if (r[0x386 + i] != 3) {
                earned = false;
                break;
            }
        }
        break;
    case 8:
        earned = true;
        for (int i = 0; i < 100; i++) {
            if (r[0x3CF + i] != 3) {
                earned = false;
                break;
            }
        }
        break;
    case 9:
        if (g_calculatedData.m_numGold >= 0xAD)
            earned = true;
        break;
    case 10:
        if (*(const unsigned *)(r + 0x44) >= (unsigned)arg)
            earned = true;
        break;
    case 0xB:
        earned = true;
        for (int i = 0; i < 20; i++) {
            if (r[0x433 + i] == 0) {
                earned = false;
                break;
            }
        }
        break;
    // Kinds 0xC and 0xD only ever succeed through the counter: when every flag is set the game still leaves
    // `earned` false (0x1CDC1, 0x1CDF1).
    case 0xC:
        earned = false;
        if (g_calculatedData.m_numTargetsMet >= 20) {
            earned = true;
            break;
        }
        for (int i = 0; i < 20; i++) {
            if (!g_calculatedData.m_targetMet[i])
                goto done;
        }
        break;
    case 0xD:
        earned = false;
        if (g_calculatedData.m_numSpecialGold >= 10) {
            earned = true;
            break;
        }
        for (int i = 0; i < 10; i++) {
            if (!g_calculatedData.m_specialGold[i])
                goto done;
        }
        break;
    case 0xE:
        earned = true;
        for (int i = 0; i < 10; i++) {
            if (r[0x447 + i] == 0) {
                earned = false;
                break;
            }
        }
        break;
    }
done:
    return earned;
}

// FUNCTION: 0x0001ce70
void UpdateUnlockedCars(const SProfileRecord *record)
{
    g_calculatedData.m_numCarsUnlocked = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        g_calculatedData.m_carUnlocked[i] = false;
        if (record->carOwned[i])
            g_calculatedData.m_carUnlocked[i] = true;
        else
            g_calculatedData.m_carUnlocked[i] = IsCarEarned(record, i);
        if (g_calculatedData.m_carUnlocked[i])
            g_calculatedData.m_numCarsUnlocked++;
    }
}

// FUNCTION: 0x0001ced0
// Flag the cup types of the unlocked events (g_calculatedData.m_seriesOpen[1..4]).
void UpdateCupFlags()
{
    for (int i = 0; i < kNumEvents; i++) {
        if (g_calculatedData.m_eventUnlocked[i]) {
            CgsID id = g_events[i];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            int slot;
            switch (GetCupType(id)) {
            case 1:
                slot = 1;
                break;
            case 2:
                slot = 2;
                break;
            case 3:
                slot = 3;
                break;
            case 4:
                slot = 4;
                break;
            default:
                continue;
            }
            g_calculatedData.m_seriesOpen[slot] = true;
        }
    }
}

static inline int FindVehicleSlot(CgsID id)     // inlined copy of the g_crashEventIds search
{
    for (int i = 0; i < kNumCrashEventIds; i++) {
        if (g_crashEventIds[i] == id)
            return i;
    }
    return -1;
}
// FUNCTION: 0x0001cf50
// The three films a profile may watch: two for one race and one crash event done, the third for gold everywhere.
__declspec(noinline) void EvaluateMovieUnlocking(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    bool allEvents = true;
    bool allVehicles = true;
    for (int i = 0; i < 0x49; i++) {
        if (r->raceMedal[i] != 3) {
            allEvents = false;
            break;
        }
    }
    for (int i = 0; i < 100; i++) {
        if (r->crashMedal[i] != 3) {
            allVehicles = false;
            break;
        }
    }
    g_calculatedData.m_videoOpen[0] = r->raceMedal[FindEvent(0x11E910E5664BF854ui64)] > 0;
    g_calculatedData.m_videoOpen[1] = r->crashMedal[FindVehicleSlot(0x1A0F3A891F1A3A94ui64)] > 0;
    if (allVehicles && allEvents)
        g_calculatedData.m_videoOpen[2] = true;
    else
        g_calculatedData.m_videoOpen[2] = false;
}

// FUNCTION: 0x0001d010
// Whether five or more of the goals tied to `key` are done.
bool AllGoalsDoneFor(int key)
{
    int count = 0;
    for (int i = 0; i < 20; i++) {
        if (g_goalCarTable[i] == key && g_calculatedData.m_targetMet[i])
            count++;
    }
    if (count >= 5)
        return true;
    return false;
}

// FUNCTION: 0x0001d090
// Copies the ten headline flags at +0x447 of the profile record to the live table and counts the set ones.
void EvaluateHeadlines(SProfileRecord *record)
{
    const bool *savedFlags = (const bool *)record + 0x447;
    g_calculatedData.m_numHeadlines = 0;
    for (int i = 0; i < 10; i++) {
        if (savedFlags[i])
            g_calculatedData.m_numHeadlines++;
        g_calculatedData.m_headlineDone[i] = savedFlags[i];
    }
}

extern const int g_goalTypes[20];       // 0x0039FBB0
extern const int g_goalTargets[20];     // 0x0039FC00
// FUNCTION: 0x0001d1d0
// Whether goal `goal` is headlineDone: a counter of the record (chosen by the goal's type) against its target.
bool IsGoalDone(const SProfileRecord *record, int goal)
{
    bool done = false;
    int value = 0;
    switch (g_goalTypes[goal]) {
    case 0:  value = record->goalCounts[5]; break;
    case 1:  value = record->goalCounts[0]; break;
    case 2:  value = record->goalCounts[3]; break;
    case 3:  value = record->goalCounts[1]; break;
    case 4:  value = record->goalCounts[2]; break;
    case 5:  value = record->goalCounts[4]; break;
    case 6:  value = record->goalCounts[9]; break;
    case 7:  value = record->goalCounts[10]; break;
    case 8:  value = record->goalCounts[11]; break;
    case 9:  value = record->goalCounts[12]; break;
    case 10: value = record->goalCounts[6]; break;
    case 11: value = record->goalCounts[13]; break;
    case 12: value = record->goalCounts[14]; break;
    case 13: value = record->goalCounts[7]; break;
    case 14: value = *(const int *)((const char *)record + 0x200) + g_calculatedData.m_offlineTakedowns; break;
    }
    if (value >= g_goalTargets[goal])
        done = true;
    return done;
}

// FUNCTION: 0x0001d2c0 IsGoalMet
// Whether goal `goal` is headlineDone: the larger of the record's counter and the live race counter (by the goal's type) against its target.
bool IsGoalMet(const CGoalSet *set, int goal)
{
    bool met = false;
    unsigned value = 0;
    const unsigned *live = g_raceStats.counts;
    switch (g_goalTypes[goal]) {
    case 0:  value = live[5] > set->values[5] ? live[5] : set->values[5];  break;
    case 1:  value = live[0] > set->values[0] ? live[0] : set->values[0];  break;
    case 2:  value = live[3] > set->values[3] ? live[3] : set->values[3];  break;
    case 3:  value = live[1] > set->values[1] ? live[1] : set->values[1];  break;
    case 4:  value = live[2] > set->values[2] ? live[2] : set->values[2];  break;
    case 5:  value = live[4] > set->values[4] ? live[4] : set->values[4];  break;
    case 6:  value = live[9] > set->values[9] ? live[9] : set->values[9];  break;
    case 7:  value = live[10] > set->values[10] ? live[10] : set->values[10]; break;
    case 8:  value = live[11] > set->values[11] ? live[11] : set->values[11]; break;
    case 9:  value = live[12] > set->values[12] ? live[12] : set->values[12]; break;
    case 10: value = live[6] > set->values[6] ? live[6] : set->values[6];  break;
    case 11: value = live[13] > set->values[13] ? live[13] : set->values[13]; break;
    case 12: value = live[14] > set->values[14] ? live[14] : set->values[14]; break;
    case 13: value = live[7] > set->values[7] ? live[7] : set->values[7];  break;
    case 14: value = *(const unsigned *)((const char *)set + 0x200) + g_calculatedData.m_offlineTakedowns + *(const unsigned *)((const char *)&g_raceState.racerPool[0] + 0x1138); break;
    }
    if ((int)value >= (int)g_goalTargets[goal])
        met = true;
    return met;
}

// FUNCTION: 0x0001d490
void UpdateGoals(const SProfileRecord *record)
{
    g_calculatedData.m_numTargetsMet = 0;
    for (int i = 0; i < 20; i++) {
        bool done = IsGoalDone(record, i);
        g_calculatedData.m_targetMet[i] = done;
        if (done)
            g_calculatedData.m_numTargetsMet++;
    }
}

// Counts one medal: for its region (0 USA, 1 Europe, 2 Asia), for the world (3) and by kind (0 race, 1 crash event).
static __forceinline void CountLevel(int region, int kind, int level)
{
    g_calculatedData.m_medals[region].byLevel[level]++;
    g_calculatedData.m_medals[3].byLevel[level]++;
    g_calculatedData.m_medals[3].total++;
    g_calculatedData.m_numCompleted++;
    g_calculatedData.m_medalsByKind[region * 2 + kind].byLevel[level]++;
}

// FUNCTION: 0x0001d4c0
// Counts the medals of the races and of the crash events per region, and sets the flags of the special events. `e->info` must
// be read anew at each use.
void __stdcall EvaluateMedals(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    CB3ProfileCalculatedData &s = g_calculatedData;
    int g, i, c;
    CVehicleGroup *group;
    s.m_medals[0].byLevel[0] = 0;
    s.m_medals[1].byLevel[0] = 0;
    s.m_medals[2].byLevel[0] = 0;
    s.m_medals[3].byLevel[0] = 0;
    s.m_medalsByKind[0].byLevel[0] = 0;
    s.m_medalsByKind[1].byLevel[0] = 0;
    s.m_medalsByKind[2].byLevel[0] = 0;
    s.m_medalsByKind[3].byLevel[0] = 0;
    s.m_medalsByKind[4].byLevel[0] = 0;
    s.m_medalsByKind[5].byLevel[0] = 0;
    s.m_medals[0].byLevel[1] = 0;
    s.m_medals[1].byLevel[1] = 0;
    s.m_medals[2].byLevel[1] = 0;
    s.m_medals[3].byLevel[1] = 0;
    s.m_medalsByKind[0].byLevel[1] = 0;
    s.m_medalsByKind[1].byLevel[1] = 0;
    s.m_medalsByKind[2].byLevel[1] = 0;
    s.m_medalsByKind[3].byLevel[1] = 0;
    s.m_medalsByKind[4].byLevel[1] = 0;
    s.m_medalsByKind[5].byLevel[1] = 0;
    s.m_medals[0].byLevel[2] = 0;
    s.m_medals[1].byLevel[2] = 0;
    s.m_medals[2].byLevel[2] = 0;
    s.m_medals[3].byLevel[2] = 0;
    s.m_medalsByKind[0].byLevel[2] = 0;
    s.m_medalsByKind[1].byLevel[2] = 0;
    s.m_medalsByKind[2].byLevel[2] = 0;
    s.m_medalsByKind[3].byLevel[2] = 0;
    s.m_medalsByKind[4].byLevel[2] = 0;
    s.m_medalsByKind[5].byLevel[2] = 0;
    s.m_medals[0].byLevel[3] = 0;
    s.m_medals[1].byLevel[3] = 0;
    s.m_medals[2].byLevel[3] = 0;
    s.m_medals[3].byLevel[3] = 0;
    s.m_medalsByKind[0].byLevel[3] = 0;
    s.m_medalsByKind[1].byLevel[3] = 0;
    s.m_medalsByKind[2].byLevel[3] = 0;
    s.m_medalsByKind[3].byLevel[3] = 0;
    s.m_medalsByKind[4].byLevel[3] = 0;
    s.m_medalsByKind[5].byLevel[3] = 0;
    s.m_medals[0].total = 0;
    s.m_medals[1].total = 0;
    s.m_medals[2].total = 0;
    s.m_medals[3].total = 0;
    s.m_numCompleted = 0;
    s.m_numSpecialGold = 0;
    s.m_medalsByKind[0].total = 0;
    s.m_medalsByKind[1].total = 0;
    s.m_medalsByKind[2].total = 0;
    s.m_medalsByKind[3].total = 0;
    s.m_medalsByKind[4].total = 0;
    s.m_medalsByKind[5].total = 0;
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                SUnlockEntry *e = &((SUnlockEntry *)cls->vehicles)[i];
                int ev = FindEvent(((const SUnlockInfo *)e->info)->id);
                if (ev == -1)
                    continue;
                int t = TrackIndexOf(((const SUnlockInfo *)e->info)->track);
                if (t == -1)
                    continue;
                int region = TrackRegionAt(t);
                switch (region) {
                case REGION_US:
                    s.m_medalsByKind[0].total++;
                    s.m_medals[0].total++;
                    break;
                case REGION_EU:
                    s.m_medalsByKind[2].total++;
                    s.m_medals[1].total++;
                    break;
                case REGION_AS:
                    s.m_medalsByKind[4].total++;
                    s.m_medals[2].total++;
                    break;
                }
                bool unlocked = g_calculatedData.m_eventUnlocked[ev] != 0;
                if (!unlocked)
                    continue;
                int k;
                for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                    if (ev == FindEvent(g_specialEvents[k])) {
                        s.m_specialUnlocked[k] = 1;
                        break;
                    }
                int level = r->raceMedal[ev];
                if (level <= 0)
                    continue;
                switch (region) {
                case REGION_US:
                    CountLevel(0, 0, level);
                    break;
                case REGION_EU:
                    CountLevel(1, 0, level);
                    break;
                case REGION_AS:
                    CountLevel(2, 0, level);
                    break;
                default:
                    continue;
                }
                if (level == 3) {
                    s.m_numGold++;
                    for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                        if (ev == FindEvent(g_specialEvents[k])) {
                            s.m_specialGold[k] = 1;
                            s.m_numSpecialGold++;
                            break;
                        }
                }
            }
        }
    }
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                SUnlockEntry *e = &((SUnlockEntry *)cls->vehicles)[i];
                int v = VehicleSlot(((const SUnlockInfo *)e->info)->id);
                if (v == -1)
                    continue;
                int t = TrackIndexOf(((const SUnlockInfo *)e->info)->track);
                if (t == -1)
                    continue;
                int region = TrackRegionAt(t);
                switch (region) {
                case REGION_US:
                    s.m_medalsByKind[1].total++;
                    s.m_medals[0].total++;
                    break;
                case REGION_EU:
                    s.m_medalsByKind[3].total++;
                    s.m_medals[1].total++;
                    break;
                case REGION_AS:
                    s.m_medalsByKind[5].total++;
                    s.m_medals[2].total++;
                    break;
                }
                bool unlocked = g_calculatedData.m_crashUnlocked[v] != 0;
                if (!unlocked)
                    continue;
                int level = r->crashMedal[v];
                if (level <= 0)
                    continue;
                switch (region) {
                case REGION_US:
                    CountLevel(0, 1, level);
                    break;
                case REGION_EU:
                    CountLevel(1, 1, level);
                    break;
                case REGION_AS:
                    CountLevel(2, 1, level);
                    break;
                default:
                    continue;
                }
                if (level == 3)
                    s.m_numGold++;
            }
        }
    }
}


// FUNCTION: 0x0001dbb0
// Scans a profile record for the favourites: the most used car (per-car use counts at record+0x48)
// and the tracks with the longest drive in the oncoming lane and the longest drift.
void EvaluateFavourites(SProfileRecord *record)
{
    unsigned mostUses = 0;
    g_calculatedData.m_favouriteCar = -1;
    int car = 0;
    const unsigned *carUses = (const unsigned *)((const char *)record + 0x48);
    for (; car < 0x43; car++, carUses++)
        if (mostUses < *carUses) {
            g_calculatedData.m_favouriteCar = car;
            mostUses = *carUses;
        }
    const SBestViewA *bestA = (const SBestViewA *)record;
    const SBestViewB *bestB = (const SBestViewB *)record;
    g_calculatedData.m_oncomingTrack = -1;
    g_calculatedData.m_oncomingDistance = 0.0f;
    g_calculatedData.m_driftTrack = -1;
    g_calculatedData.m_driftDistance = 0.0f;
    for (int track = 0; track < kNumTrackVariants; track++) {
        if (bestA->best[track] > g_calculatedData.m_oncomingDistance) {
            g_calculatedData.m_oncomingDistance = bestA->best[track];
            g_calculatedData.m_oncomingTrack = track;
        }
        if (bestB->best[track] > g_calculatedData.m_driftDistance) {
            g_calculatedData.m_driftDistance = bestB->best[track];
            g_calculatedData.m_driftTrack = track;
        }
    }
}

// FUNCTION: 0x0001de50
// Works out the player's slam percentage online and offline (50 when the two counts are equal) and counts the signature
// takedowns done.
void EvaluateGameCounts(SProfileRecord *record)
{
    const unsigned *fields = (const unsigned *)record;
    if (fields[0x200 / 4] == fields[0x208 / 4])
        g_calculatedData.m_onlineSlamPercent = 50;
    else
        g_calculatedData.m_onlineSlamPercent = (int)((float)fields[0x208 / 4] / (float)(fields[0x208 / 4] + fields[0x200 / 4]) * g_k3A2928);
    g_calculatedData.m_offlineTakedowns = 0;
    g_calculatedData.m_offlineTakedowns = fields[0x154 / 4];
    g_calculatedData.m_offlineTakedowns += fields[0x158 / 4];
    g_calculatedData.m_offlineTakedowns += fields[0x15C / 4];
    g_calculatedData.m_offlineTakedowns += fields[0x160 / 4];
    g_calculatedData.m_offlineTakedowns += fields[0x164 / 4];
    g_calculatedData.m_offlineTakedowns += fields[0x168 / 4];
    g_calculatedData.m_offlineTakedowns += fields[0x16C / 4];
    g_calculatedData.m_offlineTakedowns -= fields[0x200 / 4];
    if ((unsigned)g_calculatedData.m_offlineTakedowns == fields[0x204 / 4])
        g_calculatedData.m_offlineSlamPercent = 50;
    else
        g_calculatedData.m_offlineSlamPercent = (int)((float)fields[0x204 / 4] / (float)(fields[0x204 / 4] + g_calculatedData.m_offlineTakedowns) * g_k3A2928);
    g_calculatedData.m_numSignatures = 0;
    for (int goal = 0; goal < 20; goal++) {
        if (record->goalDone[goal])
            g_calculatedData.m_numSignatures++;
    }
}

// FUNCTION: 0x0001dfc0 ?SetChallengeMedalPending@@YAXHPAUSProfileRecord@@@Z
// Notes the medal `level` of the race or crash event chosen in the front end, and that it is a new best if so. `event`,
// `vehicle` and `index` must stay three variables.
void SetChallengeMedalPending(int level, SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    CgsID id = ((SFeSelectView *)g_fe_463C08)->info->id;
    int index;
    int event = FindEvent(id);
    char isEvent;
    int current;
    if (event == -1) {
        int vehicle = FindCrashEventIndex(id);
        if (vehicle == -1)
            return;
        isEvent = 0;
        r->lastWasRace = 0;
        r->lastCrashMedal = (char)level;
        r->lastCrashEvent = (char)vehicle;
        if (level == 0)
            return;
        current = r->crashMedal[vehicle];
        index = vehicle;
    } else {
        isEvent = 1;
        r->lastWasRace = 1;
        r->lastRaceMedal = (char)level;
        r->lastRace = (char)event;
        if (level == 0)
            return;
        current = r->raceMedal[event];
        index = event;
    }
    if (current < level) {
        r->pendingIndex = index;
        r->pendingMedal = (char)level;
        r->pendingIsRace = isEvent;
    }
}

// FUNCTION: 0x0001e050
// Returns the highest rank among the unlocked crash events (-1 when none are unlocked).
// A crash event's rank is its rank-table entry (by slot within a group of 20) plus 13 per group.
int HighestCrashEventRank()
{
    int bestRank = -1;
    {
        int vehicle = 0;
        while (vehicle < kNumCrashEventIds) {
            if (g_calculatedData.m_crashUnlocked[vehicle]) {
                if ((g_rankTable[vehicle % 20] + vehicle / 20 * 13) > bestRank) {
                    bestRank = g_rankTable[vehicle % 20] + vehicle / 20 * 13;
                }
            }
            vehicle++;
        }
    }
    {
        return bestRank;
    }
}

// FUNCTION: 0x0001e180
int __stdcall HighestCrashEventGroup(SProfileArg unused)
{
    return HighestCrashEventRank() / 13;
}

// A vehicle record as 0x1E1A0 sees it: a flag mask at +0x1C and four member keys at +0x24.
struct SVehicleFlagView
{
    char          pad00[0x1C];
    unsigned      flags;                // +0x1C
    char          pad20[4];
    unsigned char members[4];           // +0x24
};
// SVehicleFlagView::flags bits
enum
{
    kVehFlagNeedsPrevEvent = 0x01,      // only after the preceding event
    kVehFlagBonusPick      = 0x04,      // needs a level-3 pick
    kVehFlagLinkedMembers  = 0x08,      // unlocked through one of members[]
    kVehFlagSameClass      = 0x20       // unlocked by an event of the same class
};
enum { kNoMember = 0xFF };

// FUNCTION: 0x0001e1a0 IsNewRace
// Whether race `event` is new for the player: unlocked, not yet done, and either of the highest rank or opened by the race
// just driven. The last statement must be `return true`, with every `return false` before it.
bool __stdcall IsNewRace(int bestRank, SProfileRecord *profile, int event)
{
    const SSelectView *p = (const SSelectView *)profile;
    if (!g_calculatedData.m_eventUnlocked[event])
        return false;
    if (p->raceMedal[event] > 0)
        return false;
    if (g_eventRank[event] == bestRank)
        return true;
    char picked = p->lastRaceMedal;
    if (picked <= 0)
        return false;
    const SVehicleFlagView *vehicle = (const SVehicleFlagView *)FindEventVehicle(event);
    unsigned flags = vehicle->flags;
    if (flags & kVehFlagBonusPick) {
        if (picked != 3 || p->prevRaceMedal == picked)
            return false;
    } else if (p->prevRaceMedal > 0) {
        return false;
    }
    if ((flags & kVehFlagNeedsPrevEvent) && p->lastRace != event - 1)
        return false;
    if (flags & kVehFlagLinkedMembers) {
        for (int k = 0; k < 4; k++) {
            if (vehicle->members[k] != kNoMember) {
                CgsID id = FindVehicleIdByKey(vehicle->members[k]);
                if (id != 0) {
                    int memberEvent = FindEvent(id);
                    if (memberEvent != -1 && memberEvent == p->lastRace)
                        goto linked;
                }
            }
        }
    }
    if (!(flags & kVehFlagSameClass))
        return false;
    if (FindEventClass(p->lastRace) != FindEventClass(event))
        return false;
linked:
    return true;
}

struct SVehKeys { char pad00[0x1C]; unsigned flags; char pad20[4]; unsigned char keys[4]; };
// FUNCTION: 0x0001e2b0 IsNewCrashEvent
// The same for the crash event `vehicle`.
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int vehicle, int bestRank)
{
    const SSelectView *view = (const SSelectView *)profile;
    if (!g_calculatedData.m_crashUnlocked[vehicle])
        return false;
    if (view->crashMedal[vehicle] > 0)
        return false;
    if (vehicle / 20 * 13 + g_rankTable[vehicle % 20] == bestRank)
        return true;
    signed char picked = view->lastCrashMedal;
    if (picked <= 0)
        return false;
    const SVehKeys *veh = (const SVehKeys *)FindVehicle(vehicle);
    unsigned flags = veh->flags;
    if (flags & 4) {
        if (picked != 3)
            return false;
        if (view->prevCrashMedal == picked)
            return false;
    } else {
        if (view->prevCrashMedal > 0)
            return false;
    }
    if (flags & 1) {
        if (view->lastCrashEvent != vehicle - 1)
            return false;
    }
    if (flags & 8) {
        for (int k = 0; k < 4; k++) {
            if (veh->keys[k] != 0xFF) {
                CgsID id = FindVehicleIdByKey(veh->keys[k]);
                if (id != 0) {
                    int index = FindCrashEventIndex(id);
                    if (index != -1 && index == view->lastCrashEvent)
                        goto linked;
                }
            }
        }
    }
    if (!(flags & 0x20))
        return false;
    if (FindVehicleClass(view->lastCrashEvent) != FindVehicleClass(vehicle))
        return false;
linked:
    return true;
}

// FUNCTION: 0x0001e3d0 RegionHasNewEvent
// Whether `region` has a crash event (flag) or a race that is new for the player.
bool __stdcall RegionHasNewEvent(bool flag, SProfileRecord *record, int region)
{
    if (flag) {
        int rank = HighestCrashEventRank();
        for (int i = 0; i < kNumCrashEventIds; i++) {
            if (IsNewCrashEvent(record, i, rank) && IsInRegion(i, region))
                return true;
        }
        return false;
    }
    int best = -1;
    for (int i = 0; i < kNumEvents; i++) {
        if (g_calculatedData.m_eventUnlocked[i] && g_eventRank[i] > best)
            best = g_eventRank[i];
    }
    for (int i = 0; i < kNumEvents; i++) {
        if (IsNewRace(best, record, i)) {
            CgsID id = g_events[i];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            if (region == GetTrackRegion(TrackIndexOf(GetEventTrack(id))))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x0001e4c0 RegionHasJustUnlockedEvent
// As RegionHasNewEvent, but only for what was still locked when g_profileCopyB was taken. `carMode` means crash events.
bool __stdcall RegionHasJustUnlockedEvent(bool carMode, SProfileRecord *record, int region)
{
    if (carMode) {
        int rank = HighestCrashEventRank();
        for (int vehicle = 0; vehicle < kNumCrashEventIds; vehicle++) {
            if (IsNewCrashEvent(record, vehicle, rank) && IsInRegion(vehicle, region) && !g_profileCopyB.m_crashUnlocked[vehicle])
                return true;
        }
        return false;
    }
    int bestRank = -1;
    for (int ev = 0; ev < kNumEvents; ev++) {
        if (g_calculatedData.m_eventUnlocked[ev] && g_eventRank[ev] > bestRank)
            bestRank = g_eventRank[ev];
    }
    for (int ev = 0; ev < kNumEvents; ev++) {
        if (IsNewRace(bestRank, record, ev)) {
            CgsID id = g_events[ev];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            if (region == GetTrackRegion(TrackIndexOf(GetEventTrack(id))) && !g_profileCopyB.m_eventUnlocked[ev])
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x0001e5c0
// Whether another region than `skip` has something new for the player.
bool OtherRegionHasNewEvent(SProfileRecord *record, int skip)
{
    for (int i = 0; i < 3; i++) {
        if (i != skip) {
            bool flag = !record->lastWasRace;
            if (RegionHasNewEvent(flag, record, i))
                return true;
        }
    }
    return false;
}

// ==== data this file owns (order from the XBE) ====
CB3ProfileCalculatedData g_calculatedData;               // 0x0044CFC8
CB3ProfileCalculatedData g_profileCopyA;                 // 0x0044D240
SProfileUnlocks g_profileCopyB;                          // 0x0044D4B8
CRaceStats g_raceStats;                                  // 0x0044D620
// ==== end of data ====
