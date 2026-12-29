// What the game works out from a profile record (game/savegame.h): which cars, events and tracks are open, and the
// counts the profile screens and the online ranking show. ApplyProfile 0x1BE60 fills it.
// ONE object of 0x278 bytes in the game (0x0044CFC8; the PS2 build calls it gCalculatedData): 0x1B5C0 copies it whole and
// its first 0x162 bytes once more. Must stay one object, for EvaluateChallengeUnlocking, 0x1B3A0 and
// these copies.
#ifndef PROFILE_CALCULATEDDATA_H
#define PROFILE_CALCULATEDDATA_H

// The rows of CB3ProfileCalculatedData::m_medals. The first three are ETrackRegion's (assets/idlist.h).
enum EMedalRow
{
    MEDALROW_US    = 0,
    MEDALROW_EU    = 1,
    MEDALROW_AS    = 2,
    MEDALROW_WORLD = 3
};

// The rows of CB3ProfileCalculatedData::m_medalsByKind.
enum EMedalKindRow
{
    MEDALKIND_US_RACE  = 0,
    MEDALKIND_US_CRASH = 1,
    MEDALKIND_EU_RACE  = 2,
    MEDALKIND_EU_CRASH = 3,
    MEDALKIND_AS_RACE  = 4,
    MEDALKIND_AS_CRASH = 5
};

// g_carUnlockKind (camera/cartables.h), what a car is earned with. Its g_carUnlockArg says how much of it, or which.
enum ECarUnlock
{
    CARUNLOCK_ALWAYS          = 0,
    CARUNLOCK_RACE_OPEN       = 1,      // a race is unlocked
    CARUNLOCK_RACE_GOLD       = 2,      // a race is won with gold
    CARUNLOCK_SERIES_GOLD     = 3,      // all races of a class of cars
    CARUNLOCK_POINTS          = 4,      // Burnout Points
    CARUNLOCK_TAKEDOWNS       = 5,
    CARUNLOCK_GOLD_RACES      = 6,      // so many gold medals in races
    CARUNLOCK_ALL_RACES_GOLD  = 7,
    CARUNLOCK_ALL_CRASH_GOLD  = 8,
    CARUNLOCK_ALL_GOLD        = 9,      // 173 gold medals: every race and every crash event
    CARUNLOCK_CRASH_DAMAGE    = 10,
    CARUNLOCK_ALL_SIGNATURES  = 11,     // signature takedowns
    CARUNLOCK_ALL_TARGETS     = 12,     // takedown targets
    CARUNLOCK_ALL_SPECIAL     = 13,     // special events in gold
    CARUNLOCK_ALL_HEADLINES   = 14
};

// Events of one region by best medal (PROFILEMEDAL_, game/savegame.h), and all of them.
struct SRegionCount { int byLevel[4]; int total; };

// What is open or done.
struct SProfileUnlocks
{
    bool m_carUnlocked[67];             // +0x000 per car (g_carIds)
    bool m_targetMet[20];               // +0x043 takedown targets (g_goalTypes, g_goalTargets), "trophies" online
    char m_eventUnlocked[73];           // +0x057 race events (g_events)
    char m_crashUnlocked[100];          // +0x0A0 crash events (g_crashEventIds)
    bool m_trackOpen[36];               // +0x104 track variants (g_trackVariants)
    bool m_specialUnlocked[10];         // +0x128 special events (g_specialEvents)
    bool m_specialGold[10];             // +0x132 the same, won with gold
    bool m_signatureDone[20];           // +0x13C signature takedowns (the record's signatureDone)
    bool m_headlineDone[10];            // +0x150 headlines (the record's +0x447)
    bool m_seriesOpen[5];               // +0x15A car-class series [1..4]
    bool m_videoOpen[3];                // +0x15F race events video, crash events video, credits
};
typedef char CheckSize_SProfileUnlocks[sizeof(SProfileUnlocks) == 0x162 ? 1 : -1];

// The unlocks, and the counts and percentages for the statistics (the one object is g_calculatedData).
struct CB3ProfileCalculatedData : SProfileUnlocks
{
    int   m_favouriteCar;               // +0x164 car index, -1 = none
    int   m_oncomingTrack;              // +0x168 track variant of the longest oncoming run, -1 = none
    float m_oncomingDistance;           // +0x16C
    int   m_driftTrack;                 // +0x170 and of the longest drift
    float m_driftDistance;              // +0x174
    int   m_onlineSlamPercent;          // +0x178 the slams' share of slams and takedowns together, in per cent (50 if equal)
    int   m_offlineSlamPercent;         // +0x17C
    int   m_numSignatures;              // +0x180 set flags of m_signatureDone
    int   m_offlineTakedowns;           // +0x184
    int   m_percentComplete;            // +0x188 "game complete" 0..100
    int   m_numCarsUnlocked;            // +0x18C
    int   m_numTargetsMet;              // +0x190
    int   m_numEventsUnlocked;          // +0x194
    int   m_numCrashesUnlocked;         // +0x198
    int   m_numTracksOpen;              // +0x19C
    int   m_numSpecialGold;             // +0x1A0
    SRegionCount m_medals[4];           // +0x1A4 US, EU, Asia, all (m_medals[3].total = events with a medal)
    int   m_numGold;                    // +0x1F4
    int   m_numCompleted;               // +0x1F8 events with a medal
    SRegionCount m_medalsByKind[6];     // +0x1FC [2 * region] race events, [2 * region + 1] crash events
    int   m_numHeadlines;               // +0x274 set flags of m_headlineDone

    // Open race and crash events together. Must stay a member function: 0xD2020 reads the two in this order.
    int NumAllEventsUnlocked() const { return m_numEventsUnlocked + m_numCrashesUnlocked; }
};
typedef char CheckSize_CB3ProfileCalculatedData[sizeof(CB3ProfileCalculatedData) == 0x278 ? 1 : -1];

extern CB3ProfileCalculatedData g_calculatedData;               // 0x0044CFC8

// Copies made whole (ResetProfile 0x1B5C0), one object each.
extern CB3ProfileCalculatedData g_profileCopyA;                 // 0x0044D240 as a new profile has it
extern SProfileUnlocks          g_profileCopyB;                 // 0x0044D4B8 what the player knows of: what is open now and not here is new.
                                                                // Taken when a profile is loaded or reset, when the awards have been shown,
                                                                // and after an event that does not count for the profile

#endif
