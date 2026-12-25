// Best times and scores kept in the career progress block (g_progress 0x44D680, profile_002).
// Placeholder names.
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
    unsigned char  date;                // +0x15 minute * 3 + second (up to 236), 0xFF = empty (m32x: unsigned, 0x1EFE0 / 0x1F450)
    char           pad16[2];
    int            value;               // +0x18 time (float for some tables) or score
};
struct SRecordTable                     // 0x8C
{
    SRecordRow rows[5];
};
// A wider row (0x30 bytes) for event results.
struct SResultRow
{
    unsigned short name[9];             // +0x00 (FeListScroll 0xEAC60 mode 2: first column)
    char           car;                 // +0x12
    char           colour;              // +0x13
    char           player;              // +0x14 -1 = empty
    unsigned char  date;                // +0x15 as in SRecordRow
    char           pad16[2];
    int            value;               // +0x18 score
    unsigned short name2[9];            // +0x1C second column text (esc402)
    char           pad2E[2];
};
typedef char CheckSize_SResultRow[sizeof(SResultRow) == 0x30 ? 1 : -1];
struct SResultTable                     // 0xF0
{
    SResultRow rows[5];
};

struct STrackRecords                    // 0x230: four tables per track
{
    SRecordTable tables[4];
};
struct SEventRecords                    // 0x17C
{
    SRecordTable times;
    SResultTable results;
};

enum { kNumRecordTracks = 0x24, kNumRecordEvents = 100 };

struct SRecords
{
    STrackRecords tracks[kNumRecordTracks];     // +0x0000
    SEventRecords events[kNumRecordEvents];     // +0x4EC0
};

// 0x0001F6F0 (profile_002; both on the stack, ret 8): merges the live leaderboards into a saved copy.
void __stdcall MergeRecords(SRecords *saved, const SRecords *live);

#endif
