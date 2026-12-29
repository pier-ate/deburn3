// The tables of records: the five best of each track (four tables: lap time, takedowns and two distances) and of each crash
// event (one table for a single player, one for a team of two).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/inobject.h"
#include "profile/records.h"
#include "game/racers.h"
#include "gamemodes/onlinemodeglobals.h"
#include "frontend/posteventpage.h"
#include "app/racetask.h"
#include "vehicle/snapshotbuffer.h"
#include "camera/cartables.h"
#include "game/b3game.h"
#include "track/series.h"
#include "cg1/wstring.h"
#include <xtl.h>
#include "core/conv.h"

int FindTrackIndex(CgsID id);                   // 0x158640 (cdecl)
#include "assets/progressiondata.h"     // FindCrashEventIndex (0x157720, cdecl): indexes the event records too

// How a new value compares with that of a row. `mode` in this file says which answer puts the new entry in front of the old one.
enum ERecordOrder
{
    RECORDORDER_LESS       = 0,
    RECORDORDER_EQUAL      = 1,
    RECORDORDER_SAME_ENTRY = 2,         // the very same entry, not only the same value
    RECORDORDER_GREATER    = 3
};
void __stdcall MergeFloatRecords(SRecordTable *dst, int mode, const SRecordTable *src);    // 0x1E9E0
void __stdcall MergeScores(SRecordTable *dst, int mode, const SRecordTable *src);   // 0x1E8D0
void __stdcall MergeResults(SResultTable *dst, int mode, const SResultTable *src);  // 0x1EBD0
void __stdcall ResetTrackRecords(SRecords *records);    // 0x1F450
void __stdcall ResetEventRecords(SRecords *records);    // 0x1EFE0

bool SubmitEventResult(int asTeam, int player, SEventRecords *ev);
void ClearRecordPlayers(SRecords *records);
bool __stdcall SubmitTrackResult(STrackRecords *tracks, int player, unsigned char flags);

CgsID g_recordsTrackId;                                          // 0x0045B9B0
CgsID g_recordsCrashEventId;                                          // 0x0044D678
#define g_recordsTrackId (*(int *)&g_recordsTrackId)
#define g_recordsTrackIdHi (((int *)&g_recordsTrackId)[1])
#define g_recordsCrashEventId (*(int *)&g_recordsCrashEventId)
#define g_recordsCrashEventIdHi (((int *)&g_recordsCrashEventId)[1])
extern int g_recordsKind;                    // 0x0044D670 ERecordsKind

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player

// Copies a name of at most 8 characters.
static __forceinline void CopyName(UTF16 *dst, const UTF16 *src)
{
    UTF16 *last = dst + 8;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *last = 0;
}

extern UTF16 g_defaultRecordName[];     // 0x003C83D4 L"#@|^" (the placeholder name of an empty row)

// FUNCTION: 0x0001e5f0
// Fill a row with the player's name, car, colour, slot and a stamp of the time, by which MergeRecords knows equal entries.
void FillRecordRow(int player, SRecordRow *row)
{
    if (g_frontEndRequest.m_online && g_frontEndRequest.m_teams) {
        WStrNCpy(row->name, g_raceState.racerPool[0].progress.name, 9);
    } else {
        CopyName(row->name, g_playerNames[player]);
    }
    SRaceSetupData *setup = &g_session->setup;
    row->car = (char)FindCarIndex(setup->CarId(player));
    row->colour = (char)setup->colours[player];
    row->player = (char)player;
    SYSTEMTIME st;
    GetSystemTime(&st);
    row->date = (char)(st.wMinute * 3 + st.wSecond);
}

// FUNCTION: 0x0001e6b0
// As FillRecordRow, for a row of a team: also the name and the car of the other player. (The online case is never needed:
// SubmitEventResult leaves out the online teams.)
void FillResultRow(SResultRow *row, int player)
{
    FillRecordRow(player, (SRecordRow *)row);
    int other = g_raceState.racerPool[player].progress.slot == 0;
    CopyName(row->name2, g_raceState.racers[other]->progress.name);
    CStageBase *session = g_session;
    if (g_onlineStage) {
        CgsID id = session->setup.CarId(7);
        row->colour2 = (char)session->setup.colours[7];
        row->car2 = (char)FindCarIndex(id);
    } else {
        CgsID id = session->setup.CarId(other);
        row->colour2 = (char)session->setup.colours[other];
        row->car2 = (char)FindCarIndex(id);
    }
}

// How a new time or distance compares with a row's (ERecordOrder).
static inline int CompareFloat(float value, const float *rowValue)
{
    if (value > *rowValue)
        return RECORDORDER_GREATER;
    if (*rowValue > value)
        return RECORDORDER_LESS;
    return RECORDORDER_EQUAL;
}

// FUNCTION: 0x0001e760
// Insert a new row into a table of times or distances (values are floats) at the first row whose comparison equals mode.
void __stdcall InsertFloatRecord(SRecordTable *table, int mode, float value, int player)
{
    unsigned i = 0;
    while (CompareFloat(value, (float *)&table->rows[i].value) != mode) {
        if (++i >= 5)
            return;
    }
    SRecordRow *row = &table->rows[i];
    if (row) {
        for (unsigned k = 4; k > i; k--)
            table->rows[k] = table->rows[k - 1];
        if (CompareFloat(value, (float *)&row->value) == mode) {
            FillRecordRow(player, row);
            *(float *)&row->value = value;
        }
    }
}

// The same for a count; the last line gives RECORDORDER_EQUAL or RECORDORDER_LESS.
static inline int CompareValue(int value, int rowValue)
{
    if (value > rowValue)
        return RECORDORDER_GREATER;
    return value >= rowValue;
}

// FUNCTION: 0x0001e820
// Insert a new row into a ranked table at the first row whose comparison equals mode.
void __stdcall InsertRecord(SRecordTable *table, int value, int player, int mode)
{
    unsigned i = 0;
    while (CompareValue(value, table->rows[i].value) != mode) {
        if (++i >= 5)
            return;
    }
    SRecordRow *row = &table->rows[i];
    if (row) {
        for (unsigned k = 4; k > i; k--)
            table->rows[k] = table->rows[k - 1];
        if (CompareValue(value, row->value) == mode) {
            FillRecordRow(player, row);
            row->value = value;
        }
    }
}

template <class ROW>
static __forceinline bool SameEntry(const ROW *dst, const ROW *src)
{
    for (int i = 0; dst->name[i]; i++) {
        if (dst->name[i] != src->name[i])
            return false;
    }
    return dst->car == src->car && dst->colour == src->colour && dst->date == src->date;
}
// Row comparison of the table mergers (ERecordOrder). "Greater" and "less" must share one return, the other two have their own.
template <class ROW, class V>
static __forceinline int CompareEntry(V value, const ROW *dst, const ROW *src)
{
    int result;
    if (value > *(const V *)&dst->value)
        result = RECORDORDER_GREATER;
    else if (value < *(const V *)&dst->value)
        result = RECORDORDER_LESS;
    else if (SameEntry(dst, src))
        return RECORDORDER_SAME_ENTRY;
    else
        return RECORDORDER_EQUAL;
    return result;
}

// FUNCTION: 0x0001e8d0
// Merge the entries of the table `src` into `dst`.
void __stdcall MergeScores(SRecordTable *dst, int mode, const SRecordTable *src)
{
    for (int n = 0; n < 5; n++) {
        const SRecordRow *newRow = &src->rows[n];
        if ((unsigned char)newRow->date == 0xff)
            continue;
        for (int j = 0; j < 5; j++) {
            SRecordRow *row = &dst->rows[j];
            int order = CompareEntry<SRecordRow, int>(newRow->value, row, newRow);
            if (order == RECORDORDER_SAME_ENTRY)
                break;
            if (order == mode) {
                for (int k = 4; k > j; k--)
                    dst->rows[k] = dst->rows[k - 1];
                *row = *newRow;
                break;
            }
        }
    }
}

// FUNCTION: 0x0001e9e0
// As MergeScores, for the float tables.
void __stdcall MergeFloatRecords(SRecordTable *dst, int mode, const SRecordTable *src)
{
    for (int n = 0; n < 5; n++) {
        const SRecordRow *newRow = &src->rows[n];
        if ((unsigned char)newRow->date == 0xff)
            continue;
        for (int j = 0; j < 5; j++) {
            SRecordRow *row = &dst->rows[j];
            int order = CompareEntry<SRecordRow, float>(*(const float *)&newRow->value, row, newRow);
            if (order == RECORDORDER_SAME_ENTRY)
                break;
            if (order == mode) {
                for (int k = 4; k > j; k--)
                    dst->rows[k] = dst->rows[k - 1];
                *row = *newRow;
                break;
            }
        }
    }
}

// FUNCTION: 0x0001eb00
// Whether the player's result of the last event is in the table: the results screen then writes "RECORD" beside it.
bool HasResultFor(const SResultTable *table, int player)
{
    for (int i = 0; i < 5; i++) {
        if (table->rows[i].player == player)
            return true;
    }
    return false;
}

// FUNCTION: 0x0001eb20
// As InsertRecord, for the table of the teams.
void __stdcall InsertResult(SResultTable *table, int value, int player, int mode)
{
    unsigned i = 0;
    while (CompareValue(value, table->rows[i].value) != mode) {
        if (++i >= 5)
            return;
    }
    SResultRow *row = &table->rows[i];
    if (row) {
        for (unsigned k = 4; k > i; k--)
            table->rows[k] = table->rows[k - 1];
        if (CompareValue(value, row->value) == mode) {
            FillResultRow(row, player);
            row->value = value;
        }
    }
}

// FUNCTION: 0x0001ebd0
// As MergeScores, for the event result table (0x30-byte rows).
void __stdcall MergeResults(SResultTable *dstTable, int mode, const SResultTable *srcTable)
{
    SResultTable *dst = dstTable;       // both copies must stay (the whole-program link)
    const SResultTable *src = srcTable;
    for (int n = 0; n < 5; n++) {
        const SResultRow *newRow = &src->rows[n];
        if ((unsigned char)newRow->date == 0xff)
            continue;
        for (int j = 0; j < 5; j++) {
            SResultRow *row = &dst->rows[j];
            int order = CompareEntry<SResultRow, int>(newRow->value, row, newRow);
            if (order == RECORDORDER_SAME_ENTRY)
                break;
            if (order == mode) {
                for (int k = 4; k > j; k--)
                    dst->rows[k] = dst->rows[k - 1];
                *row = *newRow;
                break;
            }
        }
    }
}

// FUNCTION: 0x0001ece0
// Submit a player's results to those of a track's four tables that `flags` (ERecordFlags) names; true if the player
// ended up listed in any of them.
bool __stdcall SubmitTrackResult(STrackRecords *tracks, int player, unsigned char flags)
{
    CONV_STACK(player);
    CONV_STACK(flags);
    const CRacer *racer = &g_raceState.racerPool[player];
    if (flags & RECORDFLAG_LAP_TIME)
        InsertFloatRecord(&tracks->tables[RECORDTABLE_LAP_TIME], RECORDORDER_LESS, racer->progress.finalScore.bestLapTime, player);
    if (flags & RECORDFLAG_TAKEDOWNS)
        InsertRecord(&tracks->tables[RECORDTABLE_TAKEDOWNS], racer->progress.finalScore.takedowns, player, RECORDORDER_GREATER);
    if (flags & RECORDFLAG_DRIFT)
        InsertFloatRecord(&tracks->tables[RECORDTABLE_DRIFT], RECORDORDER_GREATER, racer->progress.finalScore.driftBest, player);
    if (flags & RECORDFLAG_ONCOMING)
        InsertFloatRecord(&tracks->tables[RECORDTABLE_ONCOMING], RECORDORDER_GREATER, racer->progress.finalScore.oncomingBest, player);
    for (int t = 0; t < 4; t++) {
        for (int i = 0; i < 5; i++) {
            if (tracks->tables[t].rows[i].player == player)
                return true;
        }
    }
    return false;
}

// Points of the player plus the other racer's (team events).
static inline int TeamScore(int player)
{
    CRacer *me = &g_raceState.racerPool[player];
    return me->progress.finalScore.crashTotal + g_raceState.racers[me->progress.slot == 0]->progress.finalScore.crashTotal;
}

// A racer of the pool by its byte offset. SubmitEventResult must reach the pool this way.
static __forceinline CRacer *RacerAtOffset(int offset)
{
    return (CRacer *)((char *)g_raceState.racerPool + offset);
}

// FUNCTION: 0x0001edb0
// Submit this player's result for a crash event; true if it ranked. `asTeam` 1 is a team of two. Their racers must be in an array.
bool SubmitEventResult(int asTeam, int player, SEventRecords *ev)
{
    int offset = player * sizeof(CRacer);
    if (asTeam == 1) {
        if (g_frontEndRequest.m_online)
            return false;
        // The team score: this player's racer and the one in the other slot.
        CRacer *team[2] = { RacerAtOffset(offset), g_raceState.racers[RacerAtOffset(offset)->progress.slot == 0] };
        InsertResult(&ev->results, team[1]->progress.finalScore.crashTotal + team[0]->progress.finalScore.crashTotal, player, RECORDORDER_GREATER);
        for (int i = 0; i < 5; i++)
            if (ev->results.rows[i].player == player)
                return true;
        return false;
    }
    InsertRecord(&ev->crashTotals, RacerAtOffset(offset)->progress.finalScore.crashTotal, player, RECORDORDER_GREATER);
    for (int i = 0; i < 5; i++)
        if (ev->crashTotals.rows[i].player == player)
            return true;
    return false;
}
void __stdcall ResetTrackRecords(SRecords *records);
void __stdcall ResetEventRecords(SRecords *records);

// FUNCTION: 0x0001ee50
bool ResetRecords(SRecords *records)
{
    ResetTrackRecords(records);
    ResetEventRecords(records);
    g_recordsTrackId = 0;
    g_recordsTrackIdHi = 0;
    g_recordsCrashEventId = 0;
    g_recordsCrashEventIdHi = 0;
    g_recordsKind = RECORDSKIND_NONE;
    return true;
}

// FUNCTION: 0x0001ee80
// Submit the finished event to the records: a crash event or a race on a track (the second player's too when twoPlayers). `flags`:
// ERecordFlags.
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers)
{
    CONV_STACK(twoPlayers);
    ClearRecordPlayers(records);
    g_recordsKind = RECORDSKIND_NONE;
    if (!flags)
        return false;
    bool ranked = false;
    CStageBase *session = g_session;
    if (flags & (RECORDFLAG_CRASH | RECORDFLAG_CRASH_TEAM)) {
        CgsID id = session->setup.event;
        g_recordsCrashEventId = (int)id;
        g_recordsCrashEventIdHi = (int)(id >> 32);
        SEventRecords *ev = &records->events[FindCrashEventIndex(id)];
        if (flags & RECORDFLAG_CRASH) {
            g_recordsKind = RECORDSKIND_CRASH;
            ranked = SubmitEventResult(0, 0, ev);
        } else {
            g_recordsKind = RECORDSKIND_CRASH_TEAM;
            ranked = SubmitEventResult(1, 0, ev);
        }
    } else {
        CgsID track = session->setup.track;
        g_recordsKind = RECORDSKIND_TRACK;
        g_recordsTrackId = (int)track;
        g_recordsTrackIdHi = (int)(track >> 32);
        STrackRecords *tracks = &records->tracks[FindTrackIndex(track)];
        ranked = SubmitTrackResult(tracks, 0, (unsigned char)flags);
        if (twoPlayers)
            ranked = SubmitTrackResult(tracks, 1, (unsigned char)flags) || ranked;
    }
    return ranked;
}

// FUNCTION: 0x0001ef80
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track)
{
    return &records->tracks[FindTrackIndex(track)];
}

// FUNCTION: 0x0001efb0
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event)
{
    return &records->events[FindCrashEventIndex(event)];
}

static __forceinline void ResetRecordRow(SRecordRow *row)
{
    CopyName(row->name, g_defaultRecordName);
    row->car = 0; row->colour = 0; row->player = -1;
    row->date = 0xFF;
    row->value = 0;
}
static __forceinline void ResetResultRow(SResultRow *row)
{
    CopyName(row->name, g_defaultRecordName);
    row->car = 0; row->colour = 0; row->player = -1; row->date = 0xFF;
    row->value = 0;
    CopyName(row->name2, g_defaultRecordName);
    row->car2 = 0; row->colour2 = 0;
}

// FUNCTION: 0x0001efe0
// Reset both tables of every crash event, five rows for single players and five for teams: they get the placeholder name,
// no car/colour/player and a zero value. The rows must be written out, not looped over.
void __stdcall ResetEventRecords(SRecords *records)
{
    for (int e = 0; e < kNumRecordEvents; e++) {
        // each address must be worked out anew from `records` as an integer
        ResetRecordRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4EC0));
        ResetRecordRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4EDC));
        ResetRecordRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4EF8));
        ResetRecordRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4F14));
        ResetRecordRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4F30));
        ResetResultRow((SResultRow *)(((int)records + e * 0x17C) + 0x4F4C));
        ResetResultRow((SResultRow *)(((int)records + e * 0x17C) + 0x4F7C));
        ResetResultRow((SResultRow *)(((int)records + e * 0x17C) + 0x4FAC));
        ResetResultRow((SResultRow *)(((int)records + e * 0x17C) + 0x4FDC));
        ResetResultRow((SResultRow *)(((int)records + e * 0x17C) + 0x500C));
    }
}

// FUNCTION: 0x0001f450
// Reset every track leaderboard: rows get the placeholder name, no car/colour/player, and the table's
// worst value (the first table counts down from FLT_MAX, the others up from zero).
void __stdcall ResetTrackRecords(SRecords *records)
{
    for (int t = 0; t < kNumRecordTracks; t++) {
        for (int k = 0; k < 4; k++) {
            SRecordTable *tab = &records->tracks[t].tables[k];
            switch (k) {
            case RECORDTABLE_LAP_TIME:
                for (int i = 0; i < 5; i++) {
                    SRecordRow *row = &tab->rows[i];
                    CopyName(row->name, g_defaultRecordName);
                    row->car = 0; row->colour = 0; row->player = -1; row->date = -1;
                    *(float *)&row->value = 3.402823466e+38f;
                }
                break;
            case RECORDTABLE_TAKEDOWNS:
                for (int i = 0; i < 5; i++) {
                    SRecordRow *row = &tab->rows[i];
                    CopyName(row->name, g_defaultRecordName);
                    row->car = 0; row->colour = 0; row->player = -1; row->date = -1;
                    row->value = 0;
                }
                break;
            case RECORDTABLE_DRIFT: {
                int i = 0;
                while (i < 5) {
                    SRecordRow *row = &tab->rows[i];
                    CopyName(row->name, g_defaultRecordName);
                    row->car = 0; row->colour = 0; row->player = -1; row->date = -1;
                    *(float *)&row->value = 0.0f;
                    i++;
                }
                break;
            }
            case RECORDTABLE_ONCOMING:
                for (int i = 0; i < 5; i++) {
                    SRecordRow *row = &tab->rows[i];
                    CopyName(row->name, g_defaultRecordName);
                    row->car = 0; row->colour = 0; row->player = -1; row->date = -1;
                    *(float *)&row->value = 0.0f;
                }
                break;
            }
        }
    }
}

// FUNCTION: 0x0001f680
// Forgets which rows are new: before the results of the next event go in, no row belongs to a player of it.
void ClearRecordPlayers(SRecords *records)
{
    for (int t = 0; t < kNumRecordTracks; t++)
        for (int k = 0; k < 4; k++)
            for (int i = 0; i < 5; i++)
                records->tracks[t].tables[k].rows[i].player = -1;
    for (int e = 0; e < kNumRecordEvents; e++)
        for (int i = 0; i < 5; i++) {
            records->events[e].crashTotals.rows[i].player = -1;
            records->events[e].results.rows[i].player = -1;
        }
}

// FUNCTION: 0x0001f6f0
// Merges the entries of `live` into the leaderboards of `saved`; an entry that is there already is not taken twice.
void __stdcall MergeRecords(SRecords *saved, const SRecords *live)
{
    for (int t = 0; t < kNumRecordTracks; t++) {
        MergeFloatRecords(&saved->tracks[t].tables[RECORDTABLE_LAP_TIME], RECORDORDER_LESS, &live->tracks[t].tables[RECORDTABLE_LAP_TIME]);
        MergeScores(&saved->tracks[t].tables[RECORDTABLE_TAKEDOWNS], RECORDORDER_GREATER, &live->tracks[t].tables[RECORDTABLE_TAKEDOWNS]);
        MergeFloatRecords(&saved->tracks[t].tables[RECORDTABLE_DRIFT], RECORDORDER_GREATER, &live->tracks[t].tables[RECORDTABLE_DRIFT]);
        MergeFloatRecords(&saved->tracks[t].tables[RECORDTABLE_ONCOMING], RECORDORDER_GREATER, &live->tracks[t].tables[RECORDTABLE_ONCOMING]);
    }
    for (int e = 0; e < kNumRecordEvents; e++) {
        const SEventRecords *liveEvent = &live->events[e];
        SEventRecords *savedEvent = &saved->events[e];
        MergeScores(&savedEvent->crashTotals, RECORDORDER_GREATER, &liveEvent->crashTotals);
        MergeResults(&savedEvent->results, RECORDORDER_GREATER, &liveEvent->results);
    }
}

// ==== data this file owns (values and order from the XBE) ====
UTF16 g_defaultRecordName[5] = { '#', '@', '|', '^', 0 }; // 0x003C83D4 must not be const
extern UTF16 g_dashText[];
UTF16 g_dashText[2] = { '-', 0 };                          // 0x003C83E0 (nothing reads it)
int g_recordsKind;                                            // 0x0044D670
#include "game/savegame.h"
SGameProgress g_progress;                            // 0x0044D680
// Used by profiles.cpp only, but they must be here, with their zeros written out: that decides where they lie in memory.
extern const char *g_slotDefaultName;
const char *g_slotDefaultName = 0;                       // 0x004A1C7C
extern char g_slotNameBuf[32];
char g_slotNameBuf[32] = { 0 };                          // 0x004A1C80
// ==== end of data ====
