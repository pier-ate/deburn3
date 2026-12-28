// Best times and scores kept in the career progress block (g_progress 0x44D680; src/profile/records.cpp).
#ifndef PROFILE_RECORDS_H
#define PROFILE_RECORDS_H

#include "core/defs.h"

// One leaderboard row (0x1C bytes).
struct SRecordRow
{
    unsigned short name[9];             // +0x00
    char           car;                 // +0x12
    char           colour;              // +0x13
    char           player;              // +0x14 -1 = empty
    unsigned char  date;                // +0x15 minute * 3 + second (up to 236), 0xFF = empty (must stay unsigned, for 0x1EFE0 and 0x1F450)
    char           pad16[2];
    int            value;               // +0x18 a count or a sum of money; in the tables of times and distances a float
};
// The five best of one kind of record, the best first.
struct SRecordTable                     // 0x8C
{
    SRecordRow rows[5];
};
// A row (0x30 bytes) of a crash event's table for teams of two.
struct SResultRow
{
    unsigned short name[9];             // +0x00 (BuildPage 0xEAC60 mode 2: first column)
    char           car;                 // +0x12
    char           colour;              // +0x13
    char           player;              // +0x14 -1 = empty
    unsigned char  date;                // +0x15 as in SRecordRow
    char           pad16[2];
    int            value;               // +0x18 score
    unsigned short name2[9];            // +0x1C the other player of the team: the text of the second column,
    char           car2;                // +0x2E and that player's car
    char           colour2;             // +0x2F
};
typedef char CheckSize_SResultRow[sizeof(SResultRow) == 0x30 ? 1 : -1];
// The five best teams of a crash event.
struct SResultTable                     // 0xF0
{
    SResultRow rows[5];
};

struct STrackRecords                    // 0x230: four tables per track
{
    SRecordTable tables[4];             // best lap time, takedowns, longest drift, longest drive in the oncoming lane
};
// The records of a crash event.
struct SEventRecords                    // 0x17C
{
    SRecordTable crashTotals;                 // the crash totals of single players
    SResultTable results;               // the crash totals of teams of two
};

enum { kNumRecordTracks = 0x24, kNumRecordEvents = 100 };

// All records of the career: per track variant and per crash event.
struct SRecords
{
    STrackRecords tracks[kNumRecordTracks];     // +0x0000
    SEventRecords events[kNumRecordEvents];     // +0x4EC0
};

// 0x0001F6F0 (both on the stack, ret 8): merges the live leaderboards into a saved copy.
void __stdcall MergeRecords(SRecords *saved, const SRecords *live);

#endif
