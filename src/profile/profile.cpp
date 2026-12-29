// The player's progress: which races, crash events, cars and tracks a profile has unlocked, its medals and its goals. All of it
// is worked out anew from the saved record (ApplyProfile) into g_calculatedData. An "event" with an index of 0 to 72 is a race, a
// crash event has 0 to 99; a level is the best medal (PROFILEMEDAL_). A "goal" is one of the 20 takedown targets, except in
// SProfileRecord::signatureDone and MarkSignatureTakedowns, which are about the 20 signature takedowns.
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
#include "assets/progressiondata.h"
#include "core/conv.h"
#include "frontend/flowscreens.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "cg1/cgsid.h"


// Track and car lookups elsewhere.
// g_game.trackList (0x004D3000) and CIdList::Find (0x1575F0, this=ECX, ret 8): assets/idlist.h.
#include "assets/idlist.h"
#include "core/maths.h"
#include <math.h>
#include <string.h>
#include "gamemodes/racestats.h"
#include "game/b3game.h"                // g_game.trackList
#include "assets/trackregion.h"         // TrackRegionAt
int FindTrackIndex(CgsID id);                                   // 0x158640 (cdecl)
bool IsCarEarned(const SProfileRecord *record, int car);        // 0x1CBC0 (car=EAX, record=ECX)
bool IsGoalDone(const SProfileRecord *record, int goal);        // 0x1D1D0 (record=EDX, goal=EDI)

// What ResetProfile (0x1B5C0) needs (profile block 0x44CB20).
void ResetProfileRecord(SProfileRecord *record);         // 0x1AF70 (record=EDX)
bool ClearUnlocks(SProfileUnlocks *dst);           // 0x1B2B0 (dst=EDX)
extern int  g_profileResets;                        // 0x0044CFC0 (g_profile+4)
extern const int g_targetGroup[20];                // 0x0039FB00
bool ResetCalculatedData(CB3ProfileCalculatedData *data); // 0x1B3A0 (data=EDX)
void UpdateSeriesOpen();                              // 0x1CED0

static inline int FindCarIdx(CgsID id)       // inlined copy of FindCarIndex (0x158A60)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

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
// Resets a profile record to a fresh profile: default name ("BURNOUT"), the names "P1" and "P2" of the two players, all
// counters and best distances cleared, every medal -1, record marked empty.
void ResetProfileRecord(SProfileRecord *record)
{
    record->playTime = 0.0f;
    ProfileCopyName(record->name, g_textBank->strings[TEXT_BURNOUT], 8);
    ProfileCopyName(record->playerNames[0], g_textBank->strings[TEXT_P1], 8);
    ProfileCopyName(record->playerNames[1], g_textBank->strings[TEXT_P2], 8);
    for (int i = 0; i < 2; i++)
        record->counters[i] = 0;
    for (int i = 0; i < NUM_CARS; i++)
        record->carUses[i] = 0;
    record->takedownsPerClass[0] = 0;
    record->takedownsPerClass[1] = 0;
    record->takedownsPerClass[2] = 0;
    record->takedownsPerClass[3] = 0;
    record->takedownsPerClass[4] = 0;
    record->takedownsPerClass[5] = 0;
    record->takedownsPerClass[6] = 0;
    for (int i = 0; i < kNumTrackVariants; i++)
        record->takedownsPerTrack[i] = 0;
    record->onlineTakedowns = 0;
    record->offlineSlams = 0;
    record->onlineSlams = 0;
    for (int i = 0; i < kNumTrackVariants; i++) {
        record->oncomingBest[i] = 0.0f;
        record->driftBest[i] = 0.0f;
    }
    record->oncomingCar = 0;
    record->driftCar = 0;
    record->onlineRaces = 0;
    record->onlineCrashes = 0;
    record->offlineRaces = 0;
    record->offlineCrashes = 0;
    record->goalCounts[TDCOUNT_BUS] = 0;
    record->goalCounts[TDCOUNT_TRAM] = 0;
    record->goalCounts[TDCOUNT_TRAILER] = 0;
    record->goalCounts[TDCOUNT_WALL] = 0;
    record->goalCounts[TDCOUNT_AFTERTOUCH] = 0;
    record->goalCounts[TDCOUNT_PSYCHE_OUT] = 0;
    record->goalCounts[TDCOUNT_TRAFFIC] = 0;
    record->goalCounts[TDCOUNT_RACE] = 0;
    record->goalCounts[TDCOUNT_RAMPAGE] = 0;
    record->goalCounts[TDCOUNT_REVENGE] = 0;
    record->goalCounts[TDCOUNT_CAR] = 0;
    record->goalCounts[TDCOUNT_BIG_RIG] = 0;
    record->goalCounts[TDCOUNT_DOUBLE] = 0;
    record->goalCounts[TDCOUNT_TRIPLE] = 0;
    record->goalCounts[TDCOUNT_ROAD_RAGE] = 0;
    for (int i = 0; i < kNumEvents; i++)
        record->raceMedal[i] = -1;
    for (int i = 0; i < kNumCrashEventIds; i++)
        record->crashMedal[i] = -1;
    for (int i = 0; i < 20; i++)
        record->signatureDone[i] = false;
    for (int i = 0; i < 10; i++)
        record->headlineDone[i] = false;
    for (int i = 0; i < NUM_CARS; i++)
        record->carOwned[i] = false;
    record->pendingMedal = 0;
    record->pendingIndex = -1;
    record->empty = true;
    record->lastRace = -1;
    record->lastCrashEvent = -1;
    record->lastRaceMedal = -1;
    record->lastCrashMedal = -1;
    record->prevRaceMedal = -1;
    record->prevCrashMedal = -1;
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
        data->m_medals[i].byLevel[PROFILEMEDAL_NONE] = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[PROFILEMEDAL_BRONZE] = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[PROFILEMEDAL_SILVER] = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].byLevel[PROFILEMEDAL_GOLD] = 0;
    data->m_numCompleted = 0;
    for (int i = 0; i < 4; i++)
        data->m_medals[i].total = 0;
    data->m_numHeadlines = 0;
    return true;
}

extern const signed char g_rankTable[20];       // 0x0039DD20 (rank within a block of 20 unlockables)
CChallengeInfo  *FindCrashEventChallenge(int index);        // 0x157760 (cdecl)
CChallengeGroup *FindCrashEventChallengeGroup(int index);     // 0x157850 (cdecl)

// FUNCTION: 0x0001b4a0
// Counts a takedown by the local player into the stats counters: `event` is the racer taken down, and the player's combo tells
// what kind of takedown it was. In a road rage only some of the counters go up.
void CRaceStats::Record(const CRaceEvent *event, bool roadRage)
{
    if (event->progress.takenDownBy != g_raceState.racerPool)
        return;
    if (roadRage)
        counts[TDCOUNT_ROAD_RAGE]++;
    else
        counts[TDCOUNT_RACE]++;
    if (event->progress.lastHit.m_byTraffic && event->progress.lastHit.m_hitter) {
        counts[TDCOUNT_TRAFFIC]++;
        switch (((const CB3TrafficVehicle *)event->progress.lastHit.m_hitter)->m_type) {
        case TRAFFICTYPE_CAR:
            counts[TDCOUNT_CAR]++;
            break;
        case TRAFFICTYPE_BUS:
            if (!roadRage)
                counts[TDCOUNT_BUS]++;
            break;
        case TRAFFICTYPE_TRAM:
            if (!roadRage)
                counts[TDCOUNT_TRAM]++;
            break;
        case TRAFFICTYPE_BIG_RIG:
            counts[TDCOUNT_BIG_RIG]++;
            // no break: a big rig is a trailer too
        case TRAFFICTYPE_TRAILER:
            if (!roadRage)
                counts[TDCOUNT_TRAILER]++;
            break;
        }
    }
    if (event->progress.lastHit.m_hitWall && !roadRage)
        counts[TDCOUNT_WALL]++;
    const CScoreCombo &combo = g_raceState.racerPool[0].progress.combo;
    if (combo.m_psycheOut)
        counts[TDCOUNT_PSYCHE_OUT]++;
    if (combo.m_aftertouch && !roadRage)
        counts[TDCOUNT_AFTERTOUCH]++;
    if (combo.m_doubleCount == 2 || combo.m_numAftertouch == 2)
        counts[TDCOUNT_DOUBLE]++;
    if (combo.m_doubleCount == 3 || combo.m_numAftertouch == 3)
        counts[TDCOUNT_TRIPLE]++;
    if (combo.m_spreeCount == 5)
        counts[TDCOUNT_RAMPAGE]++;
    if (combo.m_revenge)
        counts[TDCOUNT_REVENGE]++;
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

// FUNCTION: 0x0001b640
// The event id of the first challenge whose key matches (0 = none).
CgsID __stdcall FindEventIdByKey(int key)
{
    for (int g = 0; g < g_progressionData->numSets; g++) {
        CChallengeSet *challengeSet = &g_progressionData->sets[g];
        for (int c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *challengeGroup = &challengeSet->groups[c];
            int count = challengeGroup->numChallenges;
            for (int i = 0; i < count; i++) {
                CChallengeInfo *challenge = &challengeGroup->challenges[i];
                if (challenge->key == key)
                    return challenge->stages->event;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x0001b6f0
// Adds Burnout Points to a profile (this=EAX, amount=ECX).
void IncreaseBurnoutPointTotal(SProfileRecord *record, int amount)
{
    record->burnoutPoints += amount;
    int total = record->burnoutPoints;
    total = Max(total, 0);
    total = Min(total, 1999999999);
    record->burnoutPoints = total;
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

extern const signed char g_headlineTracks[10];  // 0x0039DE40 track index of each headline
extern const unsigned g_headlineCrashDamage[10];      // 0x0039DE4C total needed

// FUNCTION: 0x0001b760
// Adds the result of a crash event (CB3FinishedScore::crashTotal, dollars) to the profile's total and marks the headline that this
// one result earns on this track, in either of its two variants. The track's id comes in two halves.
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int trackIdLo, int trackIdHi)
{
    CONV_STACK(trackIdLo);
    CONV_STACK(trackIdHi);
    profile->crashDamage += delta;
    int total = profile->crashDamage;
    total = MaxI(total, 0);
    total = MinI(total, 1999999999);
    profile->crashDamage = total;
    union { CgsID q; struct { int lo, hi; } d; } id;
    id.d.lo = trackIdLo;
    id.d.hi = trackIdHi;
    int track = FindTrackIndex(id.q);
    for (int i = 0; i < 10; i++) {
        int headlineTrack = g_headlineTracks[i];
        if (track == headlineTrack || track == headlineTrack + 1) {
            if ((unsigned)delta >= g_headlineCrashDamage[i]) {
                profile->headlineDone[i] = true;
                return;
            }
        }
    }
}

extern const int g_vehicleCategory[0x43];       // 0x0039FEA8 (frontend/online/gameoptions.h)

// FUNCTION: 0x0001b820
// Adds `amount` takedowns to a record's counters per car class and per track, raises its best counts per race to those of this
// race, and adds the takedowns to the total of the online ones if `addToTotal`.
void __stdcall IncreaseTakeDownTotal(int amount, SProfileRecord *record, CgsID car, CgsID track, bool addToTotal)
{
    int carIndex = FindCarIndex(car);
    if (carIndex != -1)
    {
        int category = g_vehicleCategory[carIndex];
        record->takedownsPerClass[category] += amount;
    }
    int trackIndex = FindTrackIndex(track);
    if (trackIndex != -1)
        record->takedownsPerTrack[trackIndex] += amount;
    const unsigned *stats = g_raceStats.counts;
    unsigned *goal = record->goalCounts;
    if (stats[TDCOUNT_CAR] > goal[TDCOUNT_CAR])
        goal[TDCOUNT_CAR] = stats[TDCOUNT_CAR];
    if (stats[TDCOUNT_BUS] > goal[TDCOUNT_BUS])
        goal[TDCOUNT_BUS] = stats[TDCOUNT_BUS];
    if (stats[TDCOUNT_TRAM] > goal[TDCOUNT_TRAM])
        goal[TDCOUNT_TRAM] = stats[TDCOUNT_TRAM];
    if (stats[TDCOUNT_BIG_RIG] > goal[TDCOUNT_BIG_RIG])
        goal[TDCOUNT_BIG_RIG] = stats[TDCOUNT_BIG_RIG];
    if (stats[TDCOUNT_TRAILER] > goal[TDCOUNT_TRAILER])
        goal[TDCOUNT_TRAILER] = stats[TDCOUNT_TRAILER];
    if (stats[TDCOUNT_WALL] > goal[TDCOUNT_WALL])
        goal[TDCOUNT_WALL] = stats[TDCOUNT_WALL];
    if (stats[TDCOUNT_AFTERTOUCH] > goal[TDCOUNT_AFTERTOUCH])
        goal[TDCOUNT_AFTERTOUCH] = stats[TDCOUNT_AFTERTOUCH];
    if (stats[TDCOUNT_PSYCHE_OUT] > goal[TDCOUNT_PSYCHE_OUT])
        goal[TDCOUNT_PSYCHE_OUT] = stats[TDCOUNT_PSYCHE_OUT];
    if (stats[TDCOUNT_TRAFFIC] > goal[TDCOUNT_TRAFFIC])
        goal[TDCOUNT_TRAFFIC] = stats[TDCOUNT_TRAFFIC];
    if (stats[TDCOUNT_RACE] > goal[TDCOUNT_RACE])
        goal[TDCOUNT_RACE] = stats[TDCOUNT_RACE];
    if (stats[TDCOUNT_ROAD_RAGE] > goal[TDCOUNT_ROAD_RAGE])
        goal[TDCOUNT_ROAD_RAGE] = stats[TDCOUNT_ROAD_RAGE];
    if (stats[TDCOUNT_DOUBLE] > goal[TDCOUNT_DOUBLE])
        goal[TDCOUNT_DOUBLE] = stats[TDCOUNT_DOUBLE];
    if (stats[TDCOUNT_TRIPLE] > goal[TDCOUNT_TRIPLE])
        goal[TDCOUNT_TRIPLE] = stats[TDCOUNT_TRIPLE];
    if (stats[TDCOUNT_RAMPAGE] > goal[TDCOUNT_RAMPAGE])
        goal[TDCOUNT_RAMPAGE] = stats[TDCOUNT_RAMPAGE];
    if (stats[TDCOUNT_REVENGE] > goal[TDCOUNT_REVENGE])
        goal[TDCOUNT_REVENGE] = stats[TDCOUNT_REVENGE];
    if (addToTotal) {
        int *totalPtr = (int *)&record->onlineTakedowns;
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
    int t = FindTrackIndex(track);
    if (value > oncomingBest[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (oncomingBest[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = FindCarIdx(car);
            if (c != -1)
                oncomingCar = c;
        }
        oncomingBest[t] = value;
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
    int t = FindTrackIndex(track);
    if (value > driftBest[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (driftBest[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = FindCarIdx(car);
            if (c != -1)
                driftCar = c;
        }
        driftBest[t] = value;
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
    int index = record->pendingIndex;
    if (index == -1)
        return;
    char zero = 0;
    char prev;
    if (record->pendingIsRace != zero) {
        prev = record->raceMedal[index];
        record->prevRaceMedal = prev;
        record->raceMedal[index] = record->pendingMedal;
        record->lastRace = (char)record->pendingIndex;
        record->lastWasRace = true;
        record->lastRaceMedal = record->pendingMedal;
    } else {
        prev = record->raceMedal[index];
        record->prevCrashMedal = prev;
        record->crashMedal[index] = record->pendingMedal;
        record->lastCrashEvent = (char)record->pendingIndex;
        *(char *)&record->lastWasRace = zero;
        record->lastCrashMedal = record->pendingMedal;
    }
    record->pendingIndex = -1;
    record->pendingMedal = zero;
}

// FUNCTION: 0x0001bc90
// Marks the signature takedowns of a race as done. `mask` is the race's CB3FinishedScore; its word 0x2A (+0xA8) has one bit for each.
void MarkSignatureTakedowns(SProfileRecord *record, const unsigned *mask)
{
    for (int i = 0; i < 20; i++) {
        if (mask[0x2A] & (1 << i))
            record->signatureDone[i] = true;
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
// The next group of takedown targets (0 to 3, five targets each) after `group` that has been completed since g_profileCopyB was
// taken, or -1: the awards to show after an event. The second argument is unused.
int __fastcall FindNewTargetGroup(int group, int unusedEdx, int unusedStack)
{
    CONV_STACK(unusedStack);
    for (group++; group < 4; group++) {
        if (!AllGoalsDoneFor(group))
            continue;
        int count = 0;
        for (int i = 0; i < 20; i++) {
            if (g_targetGroup[i] == group && g_profileCopyB.m_targetMet[i])
                count++;
        }
        if (count < 5)
            return group;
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
void UpdateSeriesOpen();
void UpdateGoals(const SProfileRecord *record);

// FUNCTION: 0x0001be60
// Works out from the record what is open and done (g_calculatedData), then the "game complete" percentage: one step for each of the
// 173 events with a medal and each car beyond the first three, 237 in all, on a curve (100 * (2^(steps / 237) - 1)) that rises
// a little faster towards the end.
void ApplyProfile(SProfileRecord *record)
{
    ResetCalculatedData(&g_calculatedData);
    CommitPendingMedal(record);
    EvaluateChallengeUnlocking(record);
    EvaluateMedals(record);
    EvaluateFavourites(record);
    EvaluateGameCounts(record);
    for (int i = 0; i < 20; i++)
        g_calculatedData.m_signatureDone[i] = record->signatureDone[i];
    EvaluateHeadlines(record);
    UpdateGoals(record);
    UpdateUnlockedCars(record);
    EvaluateTrackUnlocking(record);
    UpdateSeriesOpen();
    EvaluateMovieUnlocking(record);
    float progress = MaxF((float)(g_calculatedData.m_medals[MEDALROW_WORLD].total + g_calculatedData.m_numCarsUnlocked - 3), 0.0f);   // the order of the sum must stay
    float curve = (float)pow(2.0, (double)(progress * 0.00421940908f));
    g_calculatedData.m_percentComplete = (int)Floor(curve * kHundred - kHundred + 0.5f);
    int score = MaxI(g_calculatedData.m_percentComplete, 0);
    g_calculatedData.m_percentComplete = MinI(score, 100);
}


// FUNCTION: 0x0001bfd0
// Unlocks everything (for testing): all medals gold, every car, goal and headline, all bests 10000, all counters 1000.
void UnlockEverything(SProfileRecord *record)
{
    for (int i = 0; i < kNumEvents; i++) {
        g_calculatedData.m_eventUnlocked[i] = 1;
        record->raceMedal[i] = PROFILEMEDAL_GOLD;
    }
    g_calculatedData.m_numEventsUnlocked = kNumEvents;
    record->lastRace = kNumEvents - 1;
    for (int i = 0; i < kNumCrashEventIds; i++) {
        g_calculatedData.m_crashUnlocked[i] = 1;
        record->crashMedal[i] = PROFILEMEDAL_GOLD;
    }
    g_calculatedData.m_numCrashesUnlocked = kNumCrashEventIds;
    record->lastCrashEvent = kNumCrashEventIds - 1;
    for (int i = 0; i < NUM_CARS; i++) {
        g_calculatedData.m_carUnlocked[i] = true;
        record->carOwned[i] = true;
    }
    g_calculatedData.m_numCarsUnlocked = NUM_CARS;
    for (int i = 0; i < 10; i++)
        record->headlineDone[i] = true;
    for (int i = 0; i < 20; i++)
        g_calculatedData.m_targetMet[i] = true;
    g_calculatedData.m_numHeadlines = 10;
    g_calculatedData.m_numTargetsMet = 20;
    for (int i = 0; i < 20; i++)
        record->signatureDone[i] = true;
    g_calculatedData.m_numSignatures = 20;
    for (int i = 0; i < 20; i++)
        g_calculatedData.m_targetMet[i] = true;
    for (int i = 0; i < 36; i++) {
        record->takedownsPerTrack[i] = 1000;
        record->oncomingBest[i] = k10000;
        record->driftBest[i] = k10000;
    }
    for (int i = 0; i < 7; i++)
        record->takedownsPerClass[i] = 1000;
    record->oncomingCar = 0;
    record->driftCar = 0;
    record->onlineTakedowns = 1000;
    record->goalCounts[TDCOUNT_CAR] = 1000;
    record->goalCounts[TDCOUNT_BUS] = 1000;
    record->goalCounts[TDCOUNT_TRAM] = 1000;
    record->goalCounts[TDCOUNT_BIG_RIG] = 1000;
    record->goalCounts[TDCOUNT_TRAILER] = 1000;
    record->goalCounts[TDCOUNT_WALL] = 1000;
    record->goalCounts[TDCOUNT_AFTERTOUCH] = 1000;
    record->goalCounts[TDCOUNT_PSYCHE_OUT] = 1000;
    record->goalCounts[TDCOUNT_TRAFFIC] = 1000;
    record->goalCounts[TDCOUNT_RACE] = 1000;
    record->goalCounts[TDCOUNT_ROAD_RAGE] = 1000;
    record->goalCounts[TDCOUNT_DOUBLE] = 1000;
    record->goalCounts[TDCOUNT_TRIPLE] = 1000;
    record->goalCounts[TDCOUNT_RAMPAGE] = 1000;
    record->goalCounts[TDCOUNT_REVENGE] = 1000;
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
}

// FUNCTION: 0x0001c1d0
// The opposite of UnlockEverything, for the same screen (frontend/screens/awarddebug.cpp): restore the live block from copy A, take all
// medals of races and crash events away and zero the record's goals, owned cars, per-track counters and bests, then snapshot the
// block into copy B.
void LockEverything(SProfileRecord *record)
{
    memcpy(&g_calculatedData, &g_profileCopyA, sizeof(g_calculatedData));
    for (int i = 0; i < kNumEvents; i++)
        record->raceMedal[i] = -1;
    record->lastRace = -1;
    for (int i = 0; i < kNumCrashEventIds; i++)
        record->crashMedal[i] = -1;
    record->lastCrashEvent = -1;
    for (int i = 0; i < 10; i++)
        record->headlineDone[i] = false;
    for (int i = 0; i < 20; i++)
        record->signatureDone[i] = false;
    for (int i = 0; i < 67; i++)
        record->carOwned[i] = false;
    memset(g_calculatedData.m_targetMet, 0, 20);
    for (int i = 0; i < 36; i++) {
        record->takedownsPerTrack[i] = 0;
        record->oncomingBest[i] = 0.0f;
        record->driftBest[i] = 0.0f;
    }
    for (int i = 0; i < 7; i++)
        record->takedownsPerClass[i] = 0;
    record->onlineTakedowns = 0;
    record->goalCounts[TDCOUNT_CAR] = 0;
    record->goalCounts[TDCOUNT_BUS] = 0;
    record->goalCounts[TDCOUNT_TRAM] = 0;
    record->goalCounts[TDCOUNT_BIG_RIG] = 0;
    record->goalCounts[TDCOUNT_TRAILER] = 0;
    record->goalCounts[TDCOUNT_WALL] = 0;
    record->goalCounts[TDCOUNT_AFTERTOUCH] = 0;
    record->goalCounts[TDCOUNT_PSYCHE_OUT] = 0;
    record->goalCounts[TDCOUNT_TRAFFIC] = 0;
    record->goalCounts[TDCOUNT_RACE] = 0;
    record->goalCounts[TDCOUNT_ROAD_RAGE] = 0;
    record->goalCounts[TDCOUNT_DOUBLE] = 0;
    record->goalCounts[TDCOUNT_TRIPLE] = 0;
    record->goalCounts[TDCOUNT_RAMPAGE] = 0;
    record->goalCounts[TDCOUNT_REVENGE] = 0;
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
}

// ---- what ApplyProfile unlocks ----

static inline int CrashEventSlot(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}
// FUNCTION: 0x0001c340
// Which races (m_eventUnlocked) and crash junctions (m_crashUnlocked) a profile has unlocked, from the rules of the
// challenges (CChallengeInfo::flags, assets/progressiondata.h). The first pass handles the races, the second the crash junctions
// by the same rules. A later rule overwrites an earlier one.
// Must stay: one set of variables for both passes, and the arrays cleared by loops.
void __stdcall EvaluateChallengeUnlocking(SProfileRecord *record)
{
    unsigned flags;
    bool result;
    unsigned anyKey;
    bool played;
    CgsID id;
    int level;
    int g, i, c;
    CChallengeSet *challengeSet;
    CChallengeGroup *challengeGroup;
    CChallengeInfo *challenge;
    for (i = 0; i < kNumEvents; i++)
        g_calculatedData.m_eventUnlocked[i] = 0;
    for (i = 0; i < kNumCrashEventIds; i++)
        g_calculatedData.m_crashUnlocked[i] = 0;
    g_calculatedData.m_numEventsUnlocked = 0;
    g_calculatedData.m_numCrashesUnlocked = 0;
    // the races
    for (g = 0; g < g_progressionData->numSets; g++) {
        challengeSet = &g_progressionData->sets[g];
        for (c = 0; c < challengeSet->numGroups; c++) {
            challengeGroup = &challengeSet->groups[c];
            for (i = 0; i < challengeGroup->numChallenges; i++) {
                challenge = &challengeGroup->challenges[i];
                int race = FindEvent(challenge->stages->event);
                if (race == -1)
                    continue;
                if (challenge->flags & kChallengeGivenGold)
                    record->raceMedal[race] = PROFILEMEDAL_GOLD;
                if (challenge->flags == 0)
                    g_calculatedData.m_eventUnlocked[race] = 1;
                if (challenge->flags & kChallengeAfterPrevious) {
                    if (race != 0) {
                        if (record->raceMedal[race - 1] > 0)
                            g_calculatedData.m_eventUnlocked[race] = 1;
                    } else
                        g_calculatedData.m_eventUnlocked[0] = 1;
                }
                if ((challenge->flags & kChallengeNeedsPoints) && (unsigned)record->burnoutPoints >= challenge->need)
                    g_calculatedData.m_eventUnlocked[race] = 1;
                // the events its keys name have a medal: all of them, or any one with kChallengeAnyKey; a key that names no event
                // counts as done
                if (challenge->flags & kChallengeByKeys) {
                    flags = challenge->flags;
                    result = true;
                    anyKey = flags & kChallengeAnyKey;
                    if (anyKey)
                        result = false;
                    for (int k = 0; k < 4; k++) {
                        if (challenge->keys[k] != kNoChallengeKey) {
                            played = false;
                            id = FindEventIdByKey(challenge->keys[k]);
                            if (id == 0) {
                                if (anyKey) {
                                    result = true;
                                    break;
                                }
                            } else {
                                level = 0;
                                int otherRace = FindEvent(id);
                                if (otherRace == -1) {
                                    int otherCrashEvent = CrashEventSlot(id);
                                    if (otherCrashEvent != -1)
                                        level = record->crashMedal[otherCrashEvent];
                                } else {
                                    level = record->raceMedal[otherRace];
                                }
                                if (flags & kChallengeNeedsGold) {
                                    if (level == PROFILEMEDAL_GOLD)
                                        played = true;
                                } else if (level > PROFILEMEDAL_NONE) {
                                    played = true;
                                }
                                if (anyKey) {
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
                    g_calculatedData.m_eventUnlocked[race] = result;
                }
                // The earlier events of the group: with kChallengeNeedsGold all must be won with gold, without it none may have
                // a medal (probably a mistake of the original).
                if (challenge->flags & kChallengeSameGroup) {
                    flags = challenge->flags;
                    result = true;
                    for (int j = 0; j < i; j++) {
                        int otherRace = FindEvent(challengeGroup->challenges[j].stages->event);
                        if (otherRace == -1)
                            continue;
                        level = record->raceMedal[otherRace];
                        if (flags & kChallengeNeedsGold) {
                            if (level != PROFILEMEDAL_GOLD) {
                                result = false;
                                break;
                            }
                        } else if (level > PROFILEMEDAL_NONE) {
                            result = false;
                            break;
                        }
                    }
                    g_calculatedData.m_eventUnlocked[race] = result;
                }
                if (g_calculatedData.m_eventUnlocked[race])
                    g_calculatedData.m_numEventsUnlocked++;
            }
        }
    }
    // the crash events, by the same rules
    for (g = 0; g < g_progressionData->numSets; g++) {
        challengeSet = &g_progressionData->sets[g];
        for (c = 0; c < challengeSet->numGroups; c++) {
            challengeGroup = &challengeSet->groups[c];
            for (i = 0; i < challengeGroup->numChallenges; i++) {
                challenge = &challengeGroup->challenges[i];
                int crashEvent = CrashEventSlot(challenge->stages->event);
                if (crashEvent == -1)
                    continue;
                if (challenge->flags & kChallengeGivenGold)
                    record->crashMedal[crashEvent] = PROFILEMEDAL_GOLD;
                if (challenge->flags == 0)
                    g_calculatedData.m_crashUnlocked[crashEvent] = 1;
                if (challenge->flags & kChallengeAfterPrevious) {
                    if (crashEvent != 0) {
                        if (record->crashMedal[crashEvent - 1] > 0 && g_calculatedData.m_crashUnlocked[crashEvent - 1])
                            g_calculatedData.m_crashUnlocked[crashEvent] = 1;
                    } else
                        g_calculatedData.m_crashUnlocked[0] = 1;
                }
                if ((challenge->flags & kChallengeNeedsPoints) && (unsigned)record->burnoutPoints >= challenge->need)
                    g_calculatedData.m_crashUnlocked[crashEvent] = 1;
                if (challenge->flags & kChallengeByKeys) {
                    flags = challenge->flags;
                    result = true;
                    anyKey = flags & kChallengeAnyKey;
                    if (anyKey)
                        result = false;
                    for (int k = 0; k < 4; k++) {
                        if (challenge->keys[k] != kNoChallengeKey) {
                            played = false;
                            id = FindEventIdByKey(challenge->keys[k]);
                            if (id == 0) {
                                if (anyKey) {
                                    result = true;
                                    break;
                                }
                            } else {
                                level = 0;
                                int otherRace = FindEvent(id);
                                if (otherRace == -1) {
                                    int otherCrashEvent = CrashEventSlot(id);
                                    if (otherCrashEvent != -1)
                                        level = record->crashMedal[otherCrashEvent];
                                } else {
                                    level = record->raceMedal[otherRace];
                                }
                                if (flags & kChallengeNeedsGold) {
                                    if (level == PROFILEMEDAL_GOLD)
                                        played = true;
                                } else if (level > PROFILEMEDAL_NONE) {
                                    played = true;
                                }
                                if (anyKey) {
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
                    g_calculatedData.m_crashUnlocked[crashEvent] = result;
                }
                // The earlier events of the group: with kChallengeNeedsGold all must be won with gold, without it none may have
                // a medal (probably a mistake of the original).
                if (challenge->flags & kChallengeSameGroup) {
                    flags = challenge->flags;
                    result = true;
                    for (int j = 0; j < i; j++) {
                        int otherCrashEvent = CrashEventSlot(challengeGroup->challenges[j].stages->event);
                        if (otherCrashEvent == -1)
                            continue;
                        level = record->crashMedal[otherCrashEvent];
                        if (flags & kChallengeNeedsGold) {
                            if (level != PROFILEMEDAL_GOLD) {
                                result = false;
                                break;
                            }
                        } else if (level > PROFILEMEDAL_NONE) {
                            result = false;
                            break;
                        }
                    }
                    g_calculatedData.m_crashUnlocked[crashEvent] = result;
                }
                if (g_calculatedData.m_crashUnlocked[crashEvent])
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
        } else if (0 >= record->raceMedal[i]) {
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

extern const CgsID g_carUnlockEvents[]; // 0x003A0620 the races that unlock a car; g_carUnlockArg is the place in it

// The unlock argument of car `car`: the race's index for CARUNLOCK_RACE_OPEN and _GOLD, else its g_carUnlockArg value (0 for no car).
static inline int CarUnlockArg(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    int kind = g_carUnlockKind[car];
    int arg = (kind == CARUNLOCK_RACE_GOLD || kind == CARUNLOCK_RACE_OPEN) ? FindEvent(g_carUnlockEvents[g_carUnlockArg[car]]) : g_carUnlockArg[car];
    return arg;
}

// The unlock kind of car `car` (0 = always earned, also for no car).
static inline unsigned CarUnlockKind(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    return g_carUnlockKind[car];
}

// FUNCTION: 0x0001cbc0 IsCarEarned
// Whether car `car` (0..66) is earned under `record`, by its unlock kind (ECarUnlock).
// Every kind must set `earned` and `break` to the one return; the two loops with `goto` must keep it.
bool IsCarEarned(const SProfileRecord *record, int car)
{
    int arg = CarUnlockArg(car);
    bool earned = false;
    switch (CarUnlockKind(car)) {
    case CARUNLOCK_ALWAYS:
        earned = true;
        break;
    case CARUNLOCK_RACE_GOLD:
        if (record->raceMedal[arg] != PROFILEMEDAL_GOLD)
            break;
        // no break: and it must be unlocked
    case CARUNLOCK_RACE_OPEN:
        if (g_calculatedData.m_eventUnlocked[arg])
            earned = true;
        break;
    case CARUNLOCK_SERIES_GOLD: {
        int lo, hi;                     // the first and the last race of the series
        switch (arg) {
        case VCLASS_COMP: lo = 0; hi = 10; break;
        case VCLASS_MSCL: lo = 11; hi = 23; break;
        case VCLASS_CUPE: lo = 24; hi = 37; break;
        case VCLASS_SPRT: lo = 38; hi = 54; break;
        case VCLASS_SUPR: lo = 55; hi = 72; break;
        default: lo = 0; hi = 10; break;
        }
        earned = true;
        for (int i = lo; i <= hi; i++) {
            if (record->raceMedal[i] != PROFILEMEDAL_GOLD) {
                earned = false;
                break;
            }
        }
        break;
    }
    case CARUNLOCK_POINTS:
        if ((unsigned)record->burnoutPoints >= (unsigned)arg)
            earned = true;
        break;
    case CARUNLOCK_TAKEDOWNS:
        if ((unsigned)(record->onlineTakedowns + g_calculatedData.m_offlineTakedowns) >= (unsigned)arg)
            earned = true;
        break;
    case CARUNLOCK_GOLD_RACES:
        // the order of the sum must stay
        if (g_calculatedData.m_medalsByKind[MEDALKIND_US_RACE].byLevel[PROFILEMEDAL_GOLD]
            + g_calculatedData.m_medalsByKind[MEDALKIND_EU_RACE].byLevel[PROFILEMEDAL_GOLD]
            + g_calculatedData.m_medalsByKind[MEDALKIND_AS_RACE].byLevel[PROFILEMEDAL_GOLD] >= arg)
            earned = true;
        break;
    case CARUNLOCK_ALL_RACES_GOLD:
        earned = true;
        for (int i = 0; i < kNumEvents; i++) {
            if (record->raceMedal[i] != PROFILEMEDAL_GOLD) {
                earned = false;
                break;
            }
        }
        break;
    case CARUNLOCK_ALL_CRASH_GOLD:
        earned = true;
        for (int i = 0; i < kNumCrashEventIds; i++) {
            if (record->crashMedal[i] != PROFILEMEDAL_GOLD) {
                earned = false;
                break;
            }
        }
        break;
    case CARUNLOCK_ALL_GOLD:
        if (g_calculatedData.m_numGold >= kNumEvents + kNumCrashEventIds)
            earned = true;
        break;
    case CARUNLOCK_CRASH_DAMAGE:
        if ((unsigned)record->crashDamage >= (unsigned)arg)
            earned = true;
        break;
    case CARUNLOCK_ALL_SIGNATURES:
        earned = true;
        for (int i = 0; i < 20; i++) {
            if (!record->signatureDone[i]) {
                earned = false;
                break;
            }
        }
        break;
    // The next two kinds only ever succeed through the counter: when every flag is set the game still leaves
    // `earned` false (0x1CDC1, 0x1CDF1).
    case CARUNLOCK_ALL_TARGETS:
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
    case CARUNLOCK_ALL_SPECIAL:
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
    case CARUNLOCK_ALL_HEADLINES:
        earned = true;
        for (int i = 0; i < 10; i++) {
            if (!record->headlineDone[i]) {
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
// Opens the series of muscle cars, coupes, sports and super cars (g_calculatedData.m_seriesOpen, by EVehicleClass) whose first
// race is unlocked.
void UpdateSeriesOpen()
{
    for (int i = 0; i < kNumEvents; i++) {
        if (g_calculatedData.m_eventUnlocked[i]) {
            CgsID id = g_events[i];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            int slot;
            switch (GetCupType(id)) {
            case VCLASS_MSCL:
                slot = VCLASS_MSCL;
                break;
            case VCLASS_CUPE:
                slot = VCLASS_CUPE;
                break;
            case VCLASS_SPRT:
                slot = VCLASS_SPRT;
                break;
            case VCLASS_SUPR:
                slot = VCLASS_SUPR;
                break;
            default:
                continue;
            }
            g_calculatedData.m_seriesOpen[slot] = true;
        }
    }
}

// FUNCTION: 0x0001cf50
// The three films a profile may watch: two for one race and one crash event done, the third for gold everywhere.
__declspec(noinline) void EvaluateMovieUnlocking(SProfileRecord *record)
{
    bool allRacesGold = true;
    bool allCrashesGold = true;
    for (int i = 0; i < kNumEvents; i++) {
        if (record->raceMedal[i] != PROFILEMEDAL_GOLD) {
            allRacesGold = false;
            break;
        }
    }
    for (int i = 0; i < kNumCrashEventIds; i++) {
        if (record->crashMedal[i] != PROFILEMEDAL_GOLD) {
            allCrashesGold = false;
            break;
        }
    }
    g_calculatedData.m_videoOpen[0] = record->raceMedal[FindEvent(0x11E910E5664BF854ui64)] > PROFILEMEDAL_NONE;
    g_calculatedData.m_videoOpen[1] = record->crashMedal[CrashEventIndexOf(0x1A0F3A891F1A3A94ui64)] > PROFILEMEDAL_NONE;
    if (allCrashesGold && allRacesGold)
        g_calculatedData.m_videoOpen[2] = true;
    else
        g_calculatedData.m_videoOpen[2] = false;
}

// FUNCTION: 0x0001d010
// Whether all five takedown targets of the group `key` (0 to 3) are met.
bool AllGoalsDoneFor(int key)
{
    int count = 0;
    for (int i = 0; i < 20; i++) {
        if (g_targetGroup[i] == key && g_calculatedData.m_targetMet[i])
            count++;
    }
    if (count >= 5)
        return true;
    return false;
}

// FUNCTION: 0x0001d090
// Copies the ten headline flags of the profile record to the live table and counts the set ones.
void EvaluateHeadlines(SProfileRecord *record)
{
    const bool *savedFlags = record->headlineDone;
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
// Whether goal `goal` is done: a counter of the record (chosen by the goal's type) against its target.
bool IsGoalDone(const SProfileRecord *record, int goal)
{
    bool done = false;
    int value = 0;
    switch (g_goalTypes[goal]) {
    case GOALTYPE_WALL:       value = record->goalCounts[TDCOUNT_WALL]; break;
    case GOALTYPE_CAR:        value = record->goalCounts[TDCOUNT_CAR]; break;
    case GOALTYPE_BIG_RIG:    value = record->goalCounts[TDCOUNT_BIG_RIG]; break;
    case GOALTYPE_BUS:        value = record->goalCounts[TDCOUNT_BUS]; break;
    case GOALTYPE_TRAM:       value = record->goalCounts[TDCOUNT_TRAM]; break;
    case GOALTYPE_TRAILER:    value = record->goalCounts[TDCOUNT_TRAILER]; break;
    case GOALTYPE_RACE:       value = record->goalCounts[TDCOUNT_RACE]; break;
    case GOALTYPE_ROAD_RAGE:  value = record->goalCounts[TDCOUNT_ROAD_RAGE]; break;
    case GOALTYPE_DOUBLE:     value = record->goalCounts[TDCOUNT_DOUBLE]; break;
    case GOALTYPE_TRIPLE:     value = record->goalCounts[TDCOUNT_TRIPLE]; break;
    case GOALTYPE_AFTERTOUCH: value = record->goalCounts[TDCOUNT_AFTERTOUCH]; break;
    case GOALTYPE_RAMPAGE:    value = record->goalCounts[TDCOUNT_RAMPAGE]; break;
    case GOALTYPE_REVENGE:    value = record->goalCounts[TDCOUNT_REVENGE]; break;
    case GOALTYPE_PSYCHE_OUT: value = record->goalCounts[TDCOUNT_PSYCHE_OUT]; break;
    case GOALTYPE_TOTAL:      value = record->onlineTakedowns + g_calculatedData.m_offlineTakedowns; break;
    }
    if (value >= g_goalTargets[goal])
        done = true;
    return done;
}

// FUNCTION: 0x0001d2c0 IsGoalMet
// Whether goal `goal` is done: the larger of the record's counter and the live race counter (by the goal's type) against its target.
bool IsGoalMet(const CGoalSet *set, int goal)
{
    bool met = false;
    unsigned value = 0;
    const unsigned *live = g_raceStats.counts;
    switch (g_goalTypes[goal]) {
    case GOALTYPE_WALL:
        value = live[TDCOUNT_WALL] > set->values[TDCOUNT_WALL] ? live[TDCOUNT_WALL] : set->values[TDCOUNT_WALL];
        break;
    case GOALTYPE_CAR:
        value = live[TDCOUNT_CAR] > set->values[TDCOUNT_CAR] ? live[TDCOUNT_CAR] : set->values[TDCOUNT_CAR];
        break;
    case GOALTYPE_BIG_RIG:
        value = live[TDCOUNT_BIG_RIG] > set->values[TDCOUNT_BIG_RIG] ? live[TDCOUNT_BIG_RIG] : set->values[TDCOUNT_BIG_RIG];
        break;
    case GOALTYPE_BUS:
        value = live[TDCOUNT_BUS] > set->values[TDCOUNT_BUS] ? live[TDCOUNT_BUS] : set->values[TDCOUNT_BUS];
        break;
    case GOALTYPE_TRAM:
        value = live[TDCOUNT_TRAM] > set->values[TDCOUNT_TRAM] ? live[TDCOUNT_TRAM] : set->values[TDCOUNT_TRAM];
        break;
    case GOALTYPE_TRAILER:
        value = live[TDCOUNT_TRAILER] > set->values[TDCOUNT_TRAILER] ? live[TDCOUNT_TRAILER] : set->values[TDCOUNT_TRAILER];
        break;
    case GOALTYPE_RACE:
        value = live[TDCOUNT_RACE] > set->values[TDCOUNT_RACE] ? live[TDCOUNT_RACE] : set->values[TDCOUNT_RACE];
        break;
    case GOALTYPE_ROAD_RAGE:
        value = live[TDCOUNT_ROAD_RAGE] > set->values[TDCOUNT_ROAD_RAGE] ? live[TDCOUNT_ROAD_RAGE]
                                                                          : set->values[TDCOUNT_ROAD_RAGE];
        break;
    case GOALTYPE_DOUBLE:
        value = live[TDCOUNT_DOUBLE] > set->values[TDCOUNT_DOUBLE] ? live[TDCOUNT_DOUBLE] : set->values[TDCOUNT_DOUBLE];
        break;
    case GOALTYPE_TRIPLE:
        value = live[TDCOUNT_TRIPLE] > set->values[TDCOUNT_TRIPLE] ? live[TDCOUNT_TRIPLE] : set->values[TDCOUNT_TRIPLE];
        break;
    case GOALTYPE_AFTERTOUCH:
        value = live[TDCOUNT_AFTERTOUCH] > set->values[TDCOUNT_AFTERTOUCH] ? live[TDCOUNT_AFTERTOUCH]
                                                                            : set->values[TDCOUNT_AFTERTOUCH];
        break;
    case GOALTYPE_RAMPAGE:
        value = live[TDCOUNT_RAMPAGE] > set->values[TDCOUNT_RAMPAGE] ? live[TDCOUNT_RAMPAGE] : set->values[TDCOUNT_RAMPAGE];
        break;
    case GOALTYPE_REVENGE:
        value = live[TDCOUNT_REVENGE] > set->values[TDCOUNT_REVENGE] ? live[TDCOUNT_REVENGE] : set->values[TDCOUNT_REVENGE];
        break;
    case GOALTYPE_PSYCHE_OUT:
        value = live[TDCOUNT_PSYCHE_OUT] > set->values[TDCOUNT_PSYCHE_OUT] ? live[TDCOUNT_PSYCHE_OUT]
                                                                            : set->values[TDCOUNT_PSYCHE_OUT];
        break;
    case GOALTYPE_TOTAL:
        value = set->onlineTakedowns + g_calculatedData.m_offlineTakedowns + g_raceState.racerPool[0].progress.takedowns;
        break;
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

// Counts one medal: for its region, for the world and by kind (0 race, 1 crash event).
static __forceinline void CountLevel(int region, int kind, int level)
{
    g_calculatedData.m_medals[region].byLevel[level]++;
    g_calculatedData.m_medals[MEDALROW_WORLD].byLevel[level]++;
    g_calculatedData.m_medals[MEDALROW_WORLD].total++;
    g_calculatedData.m_numCompleted++;
    g_calculatedData.m_medalsByKind[region * 2 + kind].byLevel[level]++;
}

// FUNCTION: 0x0001d4c0
// Counts the medals of the races and of the crash events per region, and sets the flags of the special events. m_medals has a
// row per region (US, Europe, Asia) and one for all; m_medalsByKind two per region, races and crash events. `total` counts the
// events there are, unlocked or not (in the row for all: those with a medal). `challenge->info` must be read anew at each use.
void __stdcall EvaluateMedals(SProfileRecord *record)
{
    CB3ProfileCalculatedData &s = g_calculatedData;
    int g, i, c;
    CChallengeSet *challengeSet;
    s.m_medals[MEDALROW_US].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medals[MEDALROW_EU].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medals[MEDALROW_AS].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medals[MEDALROW_WORLD].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medalsByKind[MEDALKIND_US_RACE].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medalsByKind[MEDALKIND_US_CRASH].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medalsByKind[MEDALKIND_EU_RACE].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medalsByKind[MEDALKIND_EU_CRASH].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medalsByKind[MEDALKIND_AS_RACE].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medalsByKind[MEDALKIND_AS_CRASH].byLevel[PROFILEMEDAL_NONE] = 0;
    s.m_medals[MEDALROW_US].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medals[MEDALROW_EU].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medals[MEDALROW_AS].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medals[MEDALROW_WORLD].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medalsByKind[MEDALKIND_US_RACE].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medalsByKind[MEDALKIND_US_CRASH].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medalsByKind[MEDALKIND_EU_RACE].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medalsByKind[MEDALKIND_EU_CRASH].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medalsByKind[MEDALKIND_AS_RACE].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medalsByKind[MEDALKIND_AS_CRASH].byLevel[PROFILEMEDAL_BRONZE] = 0;
    s.m_medals[MEDALROW_US].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medals[MEDALROW_EU].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medals[MEDALROW_AS].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medals[MEDALROW_WORLD].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medalsByKind[MEDALKIND_US_RACE].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medalsByKind[MEDALKIND_US_CRASH].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medalsByKind[MEDALKIND_EU_RACE].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medalsByKind[MEDALKIND_EU_CRASH].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medalsByKind[MEDALKIND_AS_RACE].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medalsByKind[MEDALKIND_AS_CRASH].byLevel[PROFILEMEDAL_SILVER] = 0;
    s.m_medals[MEDALROW_US].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medals[MEDALROW_EU].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medals[MEDALROW_AS].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medals[MEDALROW_WORLD].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medalsByKind[MEDALKIND_US_RACE].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medalsByKind[MEDALKIND_US_CRASH].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medalsByKind[MEDALKIND_EU_RACE].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medalsByKind[MEDALKIND_EU_CRASH].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medalsByKind[MEDALKIND_AS_RACE].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medalsByKind[MEDALKIND_AS_CRASH].byLevel[PROFILEMEDAL_GOLD] = 0;
    s.m_medals[MEDALROW_US].total = 0;
    s.m_medals[MEDALROW_EU].total = 0;
    s.m_medals[MEDALROW_AS].total = 0;
    s.m_medals[MEDALROW_WORLD].total = 0;
    s.m_numCompleted = 0;
    s.m_numSpecialGold = 0;
    s.m_medalsByKind[MEDALKIND_US_RACE].total = 0;
    s.m_medalsByKind[MEDALKIND_US_CRASH].total = 0;
    s.m_medalsByKind[MEDALKIND_EU_RACE].total = 0;
    s.m_medalsByKind[MEDALKIND_EU_CRASH].total = 0;
    s.m_medalsByKind[MEDALKIND_AS_RACE].total = 0;
    s.m_medalsByKind[MEDALKIND_AS_CRASH].total = 0;
    // the races: each counts for its region; one that is unlocked and has a medal also for that medal
    for (g = 0; g < g_progressionData->numSets; g++) {
        challengeSet = &g_progressionData->sets[g];
        for (c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *challengeGroup = &challengeSet->groups[c];
            for (i = 0; i < challengeGroup->numChallenges; i++) {
                CChallengeInfo *challenge = &challengeGroup->challenges[i];
                int race = FindEvent(challenge->stages->event);
                if (race == -1)
                    continue;
                int t = TrackIndexOf(challenge->stages->track);
                if (t == -1)
                    continue;
                int region = TrackRegionAt(t);
                switch (region) {
                case REGION_US:
                    s.m_medalsByKind[MEDALKIND_US_RACE].total++;
                    s.m_medals[MEDALROW_US].total++;
                    break;
                case REGION_EU:
                    s.m_medalsByKind[MEDALKIND_EU_RACE].total++;
                    s.m_medals[MEDALROW_EU].total++;
                    break;
                case REGION_AS:
                    s.m_medalsByKind[MEDALKIND_AS_RACE].total++;
                    s.m_medals[MEDALROW_AS].total++;
                    break;
                }
                bool unlocked = g_calculatedData.m_eventUnlocked[race] != 0;
                if (!unlocked)
                    continue;
                int k;
                for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                    if (race == FindEvent(g_specialEvents[k])) {
                        s.m_specialUnlocked[k] = 1;
                        break;
                    }
                int level = record->raceMedal[race];
                if (level <= PROFILEMEDAL_NONE)
                    continue;
                switch (region) {
                case REGION_US:
                    CountLevel(REGION_US, 0, level);
                    break;
                case REGION_EU:
                    CountLevel(REGION_EU, 0, level);
                    break;
                case REGION_AS:
                    CountLevel(REGION_AS, 0, level);
                    break;
                default:
                    continue;
                }
                if (level == PROFILEMEDAL_GOLD) {
                    s.m_numGold++;
                    for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                        if (race == FindEvent(g_specialEvents[k])) {
                            s.m_specialGold[k] = 1;
                            s.m_numSpecialGold++;
                            break;
                        }
                }
            }
        }
    }
    // the crash events, the same way
    for (g = 0; g < g_progressionData->numSets; g++) {
        challengeSet = &g_progressionData->sets[g];
        for (c = 0; c < challengeSet->numGroups; c++) {
            CChallengeGroup *challengeGroup = &challengeSet->groups[c];
            for (i = 0; i < challengeGroup->numChallenges; i++) {
                CChallengeInfo *challenge = &challengeGroup->challenges[i];
                int crashEvent = CrashEventSlot(challenge->stages->event);
                if (crashEvent == -1)
                    continue;
                int t = TrackIndexOf(challenge->stages->track);
                if (t == -1)
                    continue;
                int region = TrackRegionAt(t);
                switch (region) {
                case REGION_US:
                    s.m_medalsByKind[MEDALKIND_US_CRASH].total++;
                    s.m_medals[MEDALROW_US].total++;
                    break;
                case REGION_EU:
                    s.m_medalsByKind[MEDALKIND_EU_CRASH].total++;
                    s.m_medals[MEDALROW_EU].total++;
                    break;
                case REGION_AS:
                    s.m_medalsByKind[MEDALKIND_AS_CRASH].total++;
                    s.m_medals[MEDALROW_AS].total++;
                    break;
                }
                bool unlocked = g_calculatedData.m_crashUnlocked[crashEvent] != 0;
                if (!unlocked)
                    continue;
                int level = record->crashMedal[crashEvent];
                if (level <= PROFILEMEDAL_NONE)
                    continue;
                switch (region) {
                case REGION_US:
                    CountLevel(REGION_US, 1, level);
                    break;
                case REGION_EU:
                    CountLevel(REGION_EU, 1, level);
                    break;
                case REGION_AS:
                    CountLevel(REGION_AS, 1, level);
                    break;
                default:
                    continue;
                }
                if (level == PROFILEMEDAL_GOLD)
                    s.m_numGold++;
            }
        }
    }
}


// FUNCTION: 0x0001dbb0
// Scans a profile record for the favourites: the most used car
// and the tracks with the longest drive in the oncoming lane and the longest drift.
void EvaluateFavourites(SProfileRecord *record)
{
    unsigned mostUses = 0;
    g_calculatedData.m_favouriteCar = -1;
    int car = 0;
    const unsigned *carUses = record->carUses;
    for (; car < NUM_CARS; car++, carUses++)
        if (mostUses < *carUses) {
            g_calculatedData.m_favouriteCar = car;
            mostUses = *carUses;
        }
    g_calculatedData.m_oncomingTrack = -1;
    g_calculatedData.m_oncomingDistance = 0.0f;
    g_calculatedData.m_driftTrack = -1;
    g_calculatedData.m_driftDistance = 0.0f;
    for (int track = 0; track < kNumTrackVariants; track++) {
        if (record->oncomingBest[track] > g_calculatedData.m_oncomingDistance) {
            g_calculatedData.m_oncomingDistance = record->oncomingBest[track];
            g_calculatedData.m_oncomingTrack = track;
        }
        if (record->driftBest[track] > g_calculatedData.m_driftDistance) {
            g_calculatedData.m_driftDistance = record->driftBest[track];
            g_calculatedData.m_driftTrack = track;
        }
    }
}

// FUNCTION: 0x0001de50
// Works out the player's slam percentage online and offline (50 when the two counts are equal) and counts the signature
// takedowns done.
void EvaluateGameCounts(SProfileRecord *record)
{
    if (record->onlineTakedowns == record->onlineSlams)
        g_calculatedData.m_onlineSlamPercent = 50;
    else
        g_calculatedData.m_onlineSlamPercent = (int)((float)record->onlineSlams / (float)(record->onlineSlams + record->onlineTakedowns) * kHundred);
    g_calculatedData.m_offlineTakedowns = 0;
    g_calculatedData.m_offlineTakedowns = record->takedownsPerClass[0];
    g_calculatedData.m_offlineTakedowns += record->takedownsPerClass[1];
    g_calculatedData.m_offlineTakedowns += record->takedownsPerClass[2];
    g_calculatedData.m_offlineTakedowns += record->takedownsPerClass[3];
    g_calculatedData.m_offlineTakedowns += record->takedownsPerClass[4];
    g_calculatedData.m_offlineTakedowns += record->takedownsPerClass[5];
    g_calculatedData.m_offlineTakedowns += record->takedownsPerClass[6];
    g_calculatedData.m_offlineTakedowns -= record->onlineTakedowns;
    if ((unsigned)g_calculatedData.m_offlineTakedowns == record->offlineSlams)
        g_calculatedData.m_offlineSlamPercent = 50;
    else
        g_calculatedData.m_offlineSlamPercent = (int)((float)record->offlineSlams / (float)(record->offlineSlams + g_calculatedData.m_offlineTakedowns) * kHundred);
    g_calculatedData.m_numSignatures = 0;
    for (int goal = 0; goal < 20; goal++) {
        if (record->signatureDone[goal])
            g_calculatedData.m_numSignatures++;
    }
}

// FUNCTION: 0x0001dfc0 ?SetChallengeMedalPending@@YAXHPAUSProfileRecord@@@Z
// Notes the medal `level` of the race or crash event chosen in the front end, and that it is a new best if so. `event`,
// `crashEvent` and `index` must stay three variables.
void SetChallengeMedalPending(int level, SProfileRecord *record)
{
    CgsID id = g_eventRequest.m_series->stages->event;
    int index;
    int event = FindEvent(id);
    char isRace;
    int current;
    if (event == -1) {
        int crashEvent = FindCrashEventIndex(id);
        if (crashEvent == -1)
            return;
        isRace = 0;
        record->lastWasRace = false;
        record->lastCrashMedal = (char)level;
        record->lastCrashEvent = (char)crashEvent;
        if (level == 0)
            return;
        current = record->crashMedal[crashEvent];
        index = crashEvent;
    } else {
        isRace = 1;
        record->lastWasRace = true;
        record->lastRaceMedal = (char)level;
        record->lastRace = (char)event;
        if (level == 0)
            return;
        current = record->raceMedal[event];
        index = event;
    }
    if (current < level) {
        record->pendingIndex = index;
        record->pendingMedal = (char)level;
        record->pendingIsRace = isRace;
    }
}

// FUNCTION: 0x0001e050
// Returns the highest rank among the unlocked crash events (-1 when none are unlocked).
// A crash event's rank is its rank-table entry (by slot within a group of 20) plus 13 per group.
int HighestCrashEventRank()
{
    int bestRank = -1;
    {
        int crashEvent = 0;
        while (crashEvent < kNumCrashEventIds) {
            if (g_calculatedData.m_crashUnlocked[crashEvent]) {
                if ((g_rankTable[crashEvent % 20] + crashEvent / 20 * 13) > bestRank) {
                    bestRank = g_rankTable[crashEvent % 20] + crashEvent / 20 * 13;
                }
            }
            crashEvent++;
        }
    }
    {
        return bestRank;
    }
}

// FUNCTION: 0x0001e180
// The highest of the five groups of 20 crash events in which one is unlocked (0 also if none is). The awards after a crash event
// pick their film and text by it.
int __stdcall HighestCrashEventGroup(SProfileArg unused)
{
    return HighestCrashEventRank() / 13;
}

// FUNCTION: 0x0001e1a0 IsNewRace
// Whether race `event` is new for the player: unlocked, not yet done, and either of the highest rank or opened by the race
// just driven (through a key or its group: kChallengeAfterPrevious can only rule it out). The last statement must be `return true`,
// with every `return false` before it.
bool __stdcall IsNewRace(int bestRank, SProfileRecord *profile, int event)
{
    const SProfileRecord *p = profile;
    if (!g_calculatedData.m_eventUnlocked[event])
        return false;
    if (p->raceMedal[event] > 0)
        return false;
    if (g_eventRank[event] == bestRank)
        return true;
    char picked = p->lastRaceMedal;
    if (picked <= PROFILEMEDAL_NONE)
        return false;
    const CChallengeInfo *challenge = FindEventChallenge(event);
    unsigned flags = challenge->flags;
    if (flags & kChallengeNeedsGold) {
        if (picked != PROFILEMEDAL_GOLD || p->prevRaceMedal == picked)
            return false;
    } else if (p->prevRaceMedal > 0) {
        return false;
    }
    if ((flags & kChallengeAfterPrevious) && p->lastRace != event - 1)
        return false;
    if (flags & kChallengeByKeys) {
        for (int k = 0; k < 4; k++) {
            if (challenge->keys[k] != kNoChallengeKey) {
                CgsID id = FindEventIdByKey(challenge->keys[k]);
                if (id != 0) {
                    int memberEvent = FindEvent(id);
                    if (memberEvent != -1 && memberEvent == p->lastRace)
                        goto linked;
                }
            }
        }
    }
    if (!(flags & kChallengeSameGroup))
        return false;
    if (FindEventChallengeGroup(p->lastRace) != FindEventChallengeGroup(event))
        return false;
linked:
    return true;
}

// FUNCTION: 0x0001e2b0 IsNewCrashEvent
// The same for the crash event `crashEvent`.
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int crashEvent, int bestRank)
{
    const SProfileRecord *view = profile;
    if (!g_calculatedData.m_crashUnlocked[crashEvent])
        return false;
    if (view->crashMedal[crashEvent] > 0)
        return false;
    if (crashEvent / 20 * 13 + g_rankTable[crashEvent % 20] == bestRank)
        return true;
    signed char picked = view->lastCrashMedal;
    if (picked <= PROFILEMEDAL_NONE)
        return false;
    const CChallengeInfo *challenge = FindCrashEventChallenge(crashEvent);
    unsigned flags = challenge->flags;
    if (flags & kChallengeNeedsGold) {
        if (picked != PROFILEMEDAL_GOLD)
            return false;
        if (view->prevCrashMedal == picked)
            return false;
    } else {
        if (view->prevCrashMedal > 0)
            return false;
    }
    if (flags & kChallengeAfterPrevious) {
        if (view->lastCrashEvent != crashEvent - 1)
            return false;
    }
    if (flags & kChallengeByKeys) {
        for (int k = 0; k < 4; k++) {
            if (challenge->keys[k] != kNoChallengeKey) {
                CgsID id = FindEventIdByKey(challenge->keys[k]);
                if (id != 0) {
                    int index = FindCrashEventIndex(id);
                    if (index != -1 && index == view->lastCrashEvent)
                        goto linked;
                }
            }
        }
    }
    if (!(flags & kChallengeSameGroup))
        return false;
    if (FindCrashEventChallengeGroup(view->lastCrashEvent) != FindCrashEventChallengeGroup(crashEvent))
        return false;
linked:
    return true;
}

// FUNCTION: 0x0001e3d0 ?RegionHasNewEvent@@
// Whether `region` has a crash event (crashEvents) or a race that is new for the player.
bool __stdcall RegionHasNewEvent(bool crashEvents, SProfileRecord *record, int region)
{
    if (crashEvents) {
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
// As RegionHasNewEvent, but only for what was still locked when g_profileCopyB was taken.
bool __stdcall RegionHasJustUnlockedEvent(bool crashEvents, SProfileRecord *record, int region)
{
    if (crashEvents) {
        int rank = HighestCrashEventRank();
        for (int i = 0; i < kNumCrashEventIds; i++) {
            if (IsNewCrashEvent(record, i, rank) && IsInRegion(i, region) && !g_profileCopyB.m_crashUnlocked[i])
                return true;
        }
        return false;
    }
    int bestRank = -1;
    for (int race = 0; race < kNumEvents; race++) {
        if (g_calculatedData.m_eventUnlocked[race] && g_eventRank[race] > bestRank)
            bestRank = g_eventRank[race];
    }
    for (int race = 0; race < kNumEvents; race++) {
        if (IsNewRace(bestRank, record, race)) {
            CgsID id = g_events[race];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            if (region == GetTrackRegion(TrackIndexOf(GetEventTrack(id))) && !g_profileCopyB.m_eventUnlocked[race])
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
            bool crashEvents = !record->lastWasRace;
            if (RegionHasNewEvent(crashEvents, record, i))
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
