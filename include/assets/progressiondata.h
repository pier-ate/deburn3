// The progression data, Data/PrgData.bin (loaded by CB3Game::LoadStep 0x15F10): the challenges of the World Tour and what opens each. A
// challenge is one race or crash event, or a series of races; the sets hold groups, and the groups hold challenges. Also the table of
// the crash events (src/assets/vehiclelist.cpp). Events are named by 64-bit ids (CgsID) such as "1G0000USC3V1", which ends in the track
// (assets/events.h).
#ifndef ASSETS_PROGRESSIONDATA_H
#define ASSETS_PROGRESSIONDATA_H

#include "core/inobject.h"
#include "core/defs.h"                // CgsID

// One race or crash event of a challenge.
struct CChallengeStage                  // 0x20 bytes
{
    CgsID track;                        // +0x00
    CgsID event;                        // +0x08 one of g_events or g_crashEventIds
    char  pad10[4];
    int   kind;                         // +0x14 OFFLINETYPE_CRASH (game/gamemodes.h) = a crash event
    char  pad18[8];
};

enum { CHALLENGEKIND_SERIES = 2 };      // CChallengeInfo::kind: a series for points

// CChallengeInfo::flags, what opens an event (EvaluateChallengeUnlocking, profile/profile.cpp). 0 = always open.
enum
{
    kChallengeAfterPrevious = 0x01,     // the event before it has a medal
    kChallengeNeedsPoints   = 0x02,     // the profile has `need` Burnout Points
    kChallengeNeedsGold     = 0x04,     // for the next three: only a gold medal of the other events counts (not for kChallengeAfterPrevious)
    kChallengeByKeys        = 0x08,     // all the events of keys[] have a medal ..
    kChallengeAnyKey        = 0x10,     // .. or any one of them
    kChallengeSameGroup     = 0x20,     // by the earlier events of its group: with kChallengeNeedsGold all must be won with gold,
                                        // without it none may have a medal (probably a mistake of the original)
    kChallengeGivenGold     = 0x1C00    // the profile gets its gold medal as a present
};
enum { kNoChallengeKey = 0xFF };        // an unused entry of CChallengeInfo::keys

struct CChallengeInfo                   // 0x40 bytes
{
    CgsID         id;                   // +0x00 not the event's: the class of cars it is driven with, "COMP", or the one car; 0 = none named
    int           type;                 // +0x08 how many names the id is made of. The map writes both when the event is picked (0x66C40)
    char          pad0C[0x10 - 0x0C];
    CgsID         m_carToWin;           // +0x10 the car that a gold medal wins, "COMPCAR4"; 0 = none. The code only asks whether there is one
    char          pad18[0x1C - 0x18];
    unsigned      flags;                // +0x1C what opens it, kChallengeAfterPrevious .. above
    unsigned      need;                 // +0x20 Burnout Points
    unsigned char keys[4];              // +0x24 the keys of other challenges (0xFF = none)
    int           key;                  // +0x28 its own key (FindEventIdByKey)
    char          pad2C[0x30 - 0x2C];
    int           kind;                 // +0x30 EVENTTYPE_ (assets/events.h), 11 = a crash event; 2 = a Grand Prix, a series for points
    CChallengeStage *stages;            // +0x34
    int           numStages;            // +0x38
    char          pad3C[0x40 - 0x3C];
};

// Challenges that belong together: kChallengeSameGroup looks at the earlier ones of the group.
struct CChallengeGroup                  // 0x18 bytes
{
    char      pad00[0x10];
    CChallengeInfo *challenges;           // +0x10
    int       numChallenges;              // +0x14
};

// Set 0 has the races in seven groups: one for each of the five series of cars, one for the special events and preview laps, and one of
// five races that the game never offers: their events are not in g_events. Set 1 has the crash events in five groups of 20.
struct CChallengeSet                    // 8 bytes
{
    CChallengeGroup *groups;           // +0x00
    int            numGroups;          // +0x04

    void Relocate(char *base);         // 0x1596B0 (this=EBX, base=EDI; src/audio/engineparamlimit.cpp)
};

// The head of PrgData.bin; g_progressionData points at the loaded file. In the file all pointers are offsets from its start;
// Relocate turns them into pointers, once, right after loading (CB3Game::LoadStep).
struct CB3ProgressionDataStruct
{
    int            f00;               // probably the version of the file; no reader found
    CChallengeSet *sets;              // +0x04 [1]: the crash events
    int            numSets;           // +0x08
    char          *extra;             // +0x0C what it points to is unknown

    void Relocate(char *base);        // 0x159710 (this=ESI, base=EAX)
};

enum
{
    kNumCrashEventIds = 100,
};

#define g_progressionData IN_OBJECT(g_game, 0x2ae48, CB3ProgressionDataStruct **)  // 0x004D1FE8
extern const CgsID g_crashEventIds[kNumCrashEventIds];    // 0x0039D870 (index = save/unlock slot)

// The id search: the index of id in g_crashEventIds, -1 = unknown. FindCrashEventChallenge 0x157760 and
// FindCrashEventChallengeGroup 0x157850 expand it; everything else calls FindCrashEventIndex.
inline int CrashEventIndexOf(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}

// 0x00157720 (cdecl; src/assets/vehiclelist.cpp). Must stay a plain function next to CrashEventIndexOf, which
// does the same: its callers rely on the registers it leaves alone.
int FindCrashEventIndex(CgsID id);

// 0x157940 (src/assets/vehiclelist.cpp, `inline` there): whether g_crashEventIds[entry] belongs
// to a region (entry=EAX, region on the stack, char result).
char IsInRegion(int entry, int region);

// The text id of a crash event's name (index into g_crashEventIds; -1 = unknown). Written out inline
// by its users (0xCB257, 0x73AE0, online/crashrankings).
inline int CrashEventNameText(int index)
{
    if (index >= 0)
        return index + 0x549;           // TEXT_CRASH_EVENT_NAME_CAPITALS, the first of 100 names
    return 0x47B;                       // TEXT_LOBBY_INVALID_GAME_ID, "Invalid game ID."
}

#endif
