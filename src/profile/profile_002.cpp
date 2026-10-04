// Leaderboards: best times and results per track and event (config/tu_split.csv tu 20,
// 0x1E5F0-0x1F7C0, .CRT$XCU segment 14). Only the table walkers are decompiled so far.
// Placeholder names.
#include "profile/records.h"

int FindTrackIndex(CgsID id);                   // 0x158640 (cdecl)
#include "assets/vehicledb.h"           // FindVehicleIndex (0x157720, cdecl): indexes the event records too

// The table mergers (dst and mode on the stack, src in EDX; ret 8).
void __stdcall MergeTimes(SRecordTable *dst, int mode, const SRecordTable *src);    // 0x1E9E0
void __stdcall MergeScores(SRecordTable *dst, int mode, const SRecordTable *src);   // 0x1E8D0
void __stdcall MergeResults(SResultTable *dst, int mode, const SResultTable *src);  // 0x1EBD0
void __stdcall ResetTrackRecords(SRecords *records);    // 0x1F450
void __stdcall ResetEventRecords(SRecords *records);    // 0x1EFE0

extern int g_45B9B0;                    // 0x0045B9B0
extern int g_45B9B4;                    // 0x0045B9B4
extern int g_44D678;                    // 0x0044D678
extern int g_44D67C;                    // 0x0044D67C
extern int g_44D670;                    // 0x0044D670

// FUNCTION: 0x0001eb00
bool HasResultFor(const SResultTable *table, int player)
{
    for (int i = 0; i < 5; i++) {
        if (table->rows[i].player == player)
            return true;
    }
    return false;
}

// FUNCTION: 0x0001ee50
bool ResetRecords(SRecords *records)
{
    ResetTrackRecords(records);
    ResetEventRecords(records);
    g_45B9B0 = 0;
    g_45B9B4 = 0;
    g_44D678 = 0;
    g_44D67C = 0;
    g_44D670 = 3;
    return true;
}

// FUNCTION: 0x0001ef80
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track)
{
    return &records->tracks[FindTrackIndex(track)];
}

// FUNCTION: 0x0001efb0
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event)
{
    return &records->events[FindVehicleIndex(event)];
}

// FUNCTION: 0x0001f680
// Mark every row of every table empty.
void ClearRecordPlayers(SRecords *records)
{
    for (int t = 0; t < kNumRecordTracks; t++)
        for (int k = 0; k < 4; k++)
            for (int i = 0; i < 5; i++)
                records->tracks[t].tables[k].rows[i].player = -1;
    for (int e = 0; e < kNumRecordEvents; e++)
        for (int i = 0; i < 5; i++) {
            records->events[e].times.rows[i].player = -1;
            records->events[e].results.rows[i].player = -1;
        }
}

// FUNCTION: 0x0001f6f0
// Merge the live leaderboards into a saved copy.
void __stdcall MergeRecords(SRecords *saved, const SRecords *live)
{
    for (int t = 0; t < kNumRecordTracks; t++) {
        MergeTimes(&saved->tracks[t].tables[0], 0, &live->tracks[t].tables[0]);
        MergeScores(&saved->tracks[t].tables[1], 3, &live->tracks[t].tables[1]);
        MergeTimes(&saved->tracks[t].tables[2], 3, &live->tracks[t].tables[2]);
        MergeTimes(&saved->tracks[t].tables[3], 3, &live->tracks[t].tables[3]);
    }
    for (int e = 0; e < kNumRecordEvents; e++) {
        const SEventRecords *l = &live->events[e];
        SEventRecords *s = &saved->events[e];
        MergeScores(&s->times, 3, &l->times);
        MergeResults(&s->results, 3, &l->results);
    }
}
