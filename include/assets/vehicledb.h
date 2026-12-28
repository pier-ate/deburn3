// The progression data, Data/PrgData.bin (loaded by 0x15F10): the challenges in the order in which they open. A challenge is one race
// or crash event, or a series of races; the sets hold groups, and the groups hold challenges. Also the table of the crash events.
// Nothing here is about cars, whatever the file's name says (those are in assets/idlist.h). Events are named by 64-bit ids (CgsID)
// such as "1G0000USC3V1", which ends in the track.
#ifndef ASSETS_VEHICLEDB_H
#define ASSETS_VEHICLEDB_H

#include "core/inobject.h"
#include "core/defs.h"                // CgsID

struct CChallengeStage                  // track/series.h's CSeriesStage is the same record
{
    CgsID track;                        // +0x00
    CgsID id;                           // +0x08 the event: one of g_events or g_crashEventIds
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
    kChallengeSameGroup     = 0x20,     // looks at the earlier events of the same group
    kChallengeGivenGold     = 0x1C00    // the profile gets its gold medal as a present
};
enum { kNoChallengeKey = 0xFF };        // an unused entry of CChallengeInfo::keys

struct CChallengeInfo                   // 0x40 bytes; track/series.h's CSeriesInfo is the same record
{
    char          pad00[0x10];
    CgsID         m_carToWin;           // +0x10 0 = this event wins no car (probably the car's id; only tested against 0)
    char          pad18[0x1C - 0x18];
    unsigned      flags;                // +0x1C 0 = always open; 1 = the previous one played; 2 = the
                                        //       record's burnoutPoints reach `need`; 8 = by keys (0x10: any, else all); 4 = "played"
                                        //       means won with gold; 0x20 = by the earlier challenges of its group: with 4 all must
                                        //       be won with gold, without 4 none may have a medal (probably a mistake of the
                                        //       original); 0x1C00 = mark won with gold
    unsigned      need;                 // +0x20
    unsigned char keys[4];              // +0x24 the keys of other challenges (0xFF = none)
    int           key;                  // +0x28 its own key (FindEventIdByKey)
    char          pad2C[0x30 - 0x2C];
    int           kind;                 // +0x30 2 = a series for points
    CChallengeStage *stages;              // +0x34
    char          pad38[0x40 - 0x38];
};

// Challenges that open depending on each other (flag 0x20 of CChallengeInfo::flags looks at the earlier ones of the group).
struct CChallengeGroup                  // 0x18 bytes
{
    char      pad00[0x10];
    CChallengeInfo *challenges;           // +0x10
    int       numChallenges;              // +0x14
};

// All challenges of one kind; set 1 has the crash events.
struct CChallengeSet                    // 8 bytes
{
    CChallengeGroup *groups;           // +0x00
    int            numGroups;          // +0x04

    void Relocate(char *base);         // 0x1596B0 (this=EBX, base=EDI; src/audio/engineslew.cpp)
};

// The head of PrgData.bin; g_progressionData points at the loaded file. In the file all pointers are offsets from its start;
// Relocate turns them into pointers, once, right after loading (CB3Game::LoadStep).
struct CB3ProgressionDataStruct
{
    int            f00;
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
inline int VehicleNameText(int index)
{
    if (index >= 0)
        return index + 0x549;
    return 0x47B;
}

#endif
