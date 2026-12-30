// What the race that just ended hands to the results and award screens: texts, medals, rounds, what became open.
// ONE object of 0x3A0 bytes in the game (0x00463C78, up to g_carSlots 0x00464018). ResetFrontEndRequest 0x61B20, ResetAwardState,
// CacheSessionFlags and FindNewAwards 0x62470 reach +0x00..+0x39D through one pointer, OnRaceFinished fills it at the end of a race.
// The flow states and widgets read the same bytes: never declare one of them as a global of its own.
// Names follow the use; m_<offset> where the use does not tell.
#ifndef FRONTEND_FRONTENDREQUEST_H
#define FRONTEND_FRONTENDREQUEST_H

// m_recordRows: the figures that can be a record, one row of the results each.
enum ERecordRow
{
    RECORDROW_BEST_LAP      = 0x01,
    RECORDROW_TAKEDOWNS     = 0x02,
    RECORDROW_DRIFT         = 0x04,     // the longest drift
    RECORDROW_ONCOMING      = 0x08,     // the longest way in the oncoming lanes
    RECORDROW_CRASH_CASH    = 0x10,
    RECORDROW_COMBINED_CASH = 0x20      // both players' crash cash
};

// m_statRows: the other figures of the event.
enum EStatRow
{
    STATROW_POINTS          = 0x001,    // Burnout points
    STATROW_POSITION        = 0x002,
    STATROW_TIME            = 0x004,
    STATROW_TAKEDOWNS       = 0x008,
    STATROW_VEHICLE_DAMAGE  = 0x010,
    STATROW_CASH_BONUSES    = 0x020,
    STATROW_MULTIPLIER      = 0x040,
    STATROW_CRASH_CASH      = 0x080,
    STATROW_COMBINED_CASH   = 0x100,    // both players' crash cash
    STATROW_CARS_CRASHED    = 0x200     // "vehicles totaled"
};

// m_crashFactor, the answer of MultiplierKind (fx/crashcount.cpp): what a crash event's money is multiplied by.
enum ECrashFactor
{
    CRASHFACTOR_HALF   = 4,
    CRASHFACTOR_DOUBLE = 5,
    CRASHFACTOR_FOUR   = 6,
    CRASHFACTOR_NONE   = 9
};

// The lists of what became open: the index of m_count and m_used.
enum ENewList
{
    NEWLIST_TARGETS        = 0,
    NEWLIST_TARGET_GROUPS  = 1,
    NEWLIST_SIGNATURES     = 2,
    NEWLIST_SPECIAL_EVENTS = 3,
    NEWLIST_SPECIAL_GOLDS  = 4,
    NEWLIST_HEADLINES      = 5,
    NEWLIST_SERIES         = 6,
    NEWLIST_CARS           = 7,
    NEWLIST_VIDEOS         = 8
};

// m_promptRows: the rows of the menu after the event.
enum EPromptRow
{
    PROMPTROW_NONE     = 0,             // of one bit of m_promptRows: the row is not asked for
    PROMPTROW_CONTINUE = 1,             // or the next race of a Grand Prix
    PROMPTROW_RETRY    = 2,
    PROMPTROW_RESTART  = 4,
    PROMPTROW_QUIT     = 8              // online: leave the game
};

// m_medal and m_seriesMedal: as the heading's styles HEADING_GOLD .. (frontend/widgetmgr.h).
enum ERequestMedal
{
    REQUESTMEDAL_GOLD   = 0,
    REQUESTMEDAL_SILVER = 1,
    REQUESTMEDAL_BRONZE = 2,
    REQUESTMEDAL_NONE   = 3
};

// m_headingStyle: the colour of the two lines m_heading and m_caption.
enum ERequestHeading
{
    REQUESTHEADING_GOLD   = 1,
    REQUESTHEADING_SILVER = 2,
    REQUESTHEADING_BRONZE = 3,
    REQUESTHEADING_PLAIN  = 4           // no medal
};

struct CFrontEndRequest
{
    void CacheSessionFlags();                  // 0x61E40 (this ESI: caches session-dependent flags in the block)

    const unsigned short *m_title;      // +0x00 three lines of the results heading (0 = none)
    const unsigned short *m_heading;    // +0x04
    const unsigned short *m_caption;    // +0x08
    int  m_headingStyle;                // +0x0C 1..3 = the medal, 4 = none
    int  m_resultTextId;                // +0x10 title of the series event screen (0x87AD0)
    int  m_statsTextId;                 // +0x14 title of the prompt screens (0x87B40, 0x87C30)
    int  m_placeTextId;                 // +0x18 the place in the whole Grand Prix ("1st PLACE"), which 0x87DE0 passes to ShowMedal
    unsigned m_recordRows;              // +0x1C bits of the record rows shown and submitted (0xE5270 walks 1..0x20)
    unsigned m_statRows;                // +0x20 bits of the rows of this race (0xE6200 walks 1..0x200)
    unsigned m_promptRows;              // +0x24 rows of the prompt list (0x87600 tests 1/2/4/8)
    int  m_totals[7];                   // +0x28 of a match of several races: [0..3] burnout points by source, [4..6] aftertouch, signature, other takedowns
    int  m_prevTotals[7];               // +0x44 the totals before the last race
    int  m_vehicleDamage;                          // +0x60 crash event: two amounts and what they are multiplied by
    int  m_cashBonuses;                          // +0x64
    int  m_crashFactor;                 // +0x68 4 = half, 5 = twice, 6 = four times, 9 = as it is
    signed char m_totalsRound;          // +0x6C the round m_totals were last updated in
    bool m_countsForProfile;            // +0x6D the race was credited to the profile
    bool m_newRecord;                   // +0x6E a record was submitted
    bool m_totalsOnly;                  // +0x6F no race behind the screen: show the totals alone
    bool m_onlineRaceDone;              // +0x70 an online race ended (kept until the awards were shown)
    bool m_onlineCrashDone;             // +0x71 the same for a crash event
    bool m_pointRows[4];                // +0x72 which of m_totals[0..3] this kind of race has (0xE6F60 shows and adds them)
    char pad076[2];
    int  m_prevPoints;                  // +0x78 the profile's counts before the race (profile +0x40, takedowns, +0x44)
    int  m_prevTakedowns;               // +0x7C
    int  m_prevCrashTotal;              // +0x80
    unsigned short m_headingText[32];   // +0x84 the heading with a name filled in
    int  m_medal;                       // +0xC4 0 gold, 1 silver, 2 bronze, 3 none
    int  m_seriesMedal;                 // +0xC8 the same for the whole Grand Prix (0x87DE0 shows it)
    int  m_recordResult;                // +0xCC which records the event could set (g_recordsKind, RECORDSKIND_)
    bool m_inSeries;                    // +0xD0 the race belongs to g_game.series
    bool m_grandPrix;                   // +0xD1 series event of several races: show the series totals
    bool m_moreRounds;                  // +0xD2 another round follows
    bool m_onlinePending;               // +0xD3 m_online, cleared when the flow leaves the results
    bool m_canReplay;                   // +0xD4 a crash event, also a crash party or one for two players: the crash is shown again behind its results
    bool m_twoPlayers;                  // +0xD5 two players' results side by side
    bool m_online;                      // +0xD6
    bool m_crashParty;                  // +0xD7 players take turns (m_round, m_player)
    bool m_crashEvent;                  // +0xD8 crash event, else a race
    bool m_teams;                       // +0xD9 two players per side
    bool m_roundOver;                   // +0xDA all have had their turn in this round (always in a Grand Prix)
    signed char m_round;                // +0xDB 1..m_numRounds
    signed char m_numRounds;            // +0xDC
    signed char m_player;               // +0xDD whose turn it was
    signed char m_numNewEvents;         // +0xDE events the race opened
    signed char m_titleStyle;           // +0xDF the picture beside the heading, HEADING_ (frontend/widgetmgr.h): draw, who won ..
    char m_carColour;                   // +0xE0 Face-Off: the colour of the rival's car, for showing that car when it is won
    unsigned char m_wins[2];            // +0xE1 round won by side 1 / 2 (both on a draw)
    char pad0E3;

    // What became open, per kind: entries ending with -1, counts in m_count (index = the numbers in front).
    int  m_newTargets[21];                   // +0xE4  0: takedown targets
    int  m_newTargetGroups[5];                    // +0x138 1: completed groups of takedown targets
    int  m_newSignatures[21];                   // +0x14C 2: signature takedowns
    int  m_newSpecialEvents[11];                   // +0x1A0 3: special events
    int  m_newSpecialGolds[11];                   // +0x1CC 4: special events won with gold
    int  m_newCars[0x44];                 // +0x1F8 7: cars
    int  m_newHeadlines[11];                   // +0x308 5: headlines
    int  m_newSeries[6];                    // +0x334 6: car-class series
    int  m_newVideos[4];                    // +0x34C 8: videos
    signed char m_count[12];            // +0x35C one entry count per list
    int  m_used[12];                    // +0x368 the counts before this race: more in m_count means that the race opened something
    int  m_regionMovie;                         // +0x398 another region that has a new event, for its movie (-1 = none)
    bool m_creditPending;                       // +0x39C online crash for two: the money is still to be credited to the profile
    bool m_awardsShown;                 // +0x39D the award flow has run (CB3FrontEnd::Construct sets it, ResetAwardState clears)
    char pad39E[2];
};
typedef char CheckSize_CFrontEndRequest[sizeof(CFrontEndRequest) == 0x3A0 ? 1 : -1];
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78

#endif
