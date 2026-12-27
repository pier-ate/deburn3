// The tables of records: the five best of each track (four tables: one time and three scores or distances) and of each crash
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
#include "gamemodes/modec.h"
#include "frontend/posteventpage.h"
#include "app/racetask.h"
#include "vehicle/netsnapshot.h"
#include "camera/cartables.h"
#include "cg1/wstring.h"
#include <xtl.h>
#include "core/conv.h"

int FindTrackIndex(CgsID id);                   // 0x158640 (cdecl)
#include "assets/vehicledb.h"           // FindCrashEventIndex (0x157720, cdecl): indexes the event records too

// `mode` in this file says which comparison puts a new entry in front of an old one: 3 greater, 0 less, 1 equal.
void __stdcall MergeTimes(SRecordTable *dst, int mode, const SRecordTable *src);    // 0x1E9E0
void __stdcall MergeScores(SRecordTable *dst, int mode, const SRecordTable *src);   // 0x1E8D0
void __stdcall MergeResults(SResultTable *dst, int mode, const SResultTable *src);  // 0x1EBD0
void __stdcall ResetTrackRecords(SRecords *records);    // 0x1F450
void __stdcall ResetEventRecords(SRecords *records);    // 0x1EFE0

bool SubmitEventResult(int mode, int player, SEventRecords *ev);
void ClearRecordPlayers(SRecords *records);
bool __stdcall SubmitTrackResult(STrackRecords *tracks, int player, unsigned char flags);

CgsID g_45B9B0;                                          // 0x0045B9B0
CgsID g_44D678;                                          // 0x0044D678
#define g_45B9B0 (*(int *)&g_45B9B0)
#define g_recordsTrackIdHi (((int *)&g_45B9B0)[1])
#define g_44D678 (*(int *)&g_44D678)
#define g_recordsCrashEventIdHi (((int *)&g_44D678)[1])
extern int g_44D670;                    // 0x0044D670

// A wide result row (0x30 bytes) with its ranking value at +0x18.
struct SResultRowV
{
    char           pad00[0x18];
    int            value;               // +0x18
    unsigned short name[9];             // +0x1C
    char           car;                 // +0x2E
    char           colour;              // +0x2F
};
struct SResultTableV
{
    SResultRowV rows[5];
};

// The net session as the row fillers see it: car ids at +0x10 (8 bytes per player), +0x48 (the
// one the front end picked), colours at +0x78 (4 bytes per player) and +0x94.
struct SSessionView
{
    char    pad00[0x10];
    CgsID   car[2];                     // +0x10
    char    pad20[0x48 - 0x20];
    CgsID   pickedCar;                  // +0x48
    char    pad50[0x78 - 0x50];
    char    colour[2][4];               // +0x78
    char    pad80[0x94 - 0x80];
    char    pickedColour;               // +0x94
};
// The session from +8 on: car ids at +8, colours at +0x70 (4 bytes per player). FillRecordRow must read
// both through one pointer to session+8.
struct SSessionBase8 { char pad00[8]; CgsID car[2]; char pad18[0x70 - 0x18]; char colour[2][4]; };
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
        WStrNCpy(row->name, (const UTF16 *)((char *)&g_raceState.racerPool[0] + 0x1984), 9);
    } else {
        CopyName(row->name, g_playerNames[player]);
    }
    SSessionBase8 *session = (SSessionBase8 *)((char *)g_session + 8);
    row->car = (char)FindCarIndex(session->car[player]);
    row->colour = session->colour[player][0];
    row->player = (char)player;
    SYSTEMTIME st;
    GetSystemTime(&st);
    row->date = (char)(st.wMinute * 3 + st.wSecond);
}

// FUNCTION: 0x0001e6b0
// As FillRecordRow, for a row of a team: also the name and the car of the other player.
void FillResultRow(SResultRowV *row, int player)
{
    FillRecordRow(player, (SRecordRow *)row);
    int local = ((char *)g_raceState.racerPool + 0x19bc)[player * 0x27e0] == 0;
    CopyName(row->name, (const UTF16 *)((char *)g_raceState.racers[local] + 0x1984));
    SSessionView *session = (SSessionView *)g_session;
    if (g_onlineStage) {
        CgsID id = session->pickedCar;
        row->colour = session->pickedColour;
        row->car = (char)FindCarIndex(id);
    } else {
        CgsID id = session->car[local];
        row->colour = session->colour[local][0];
        row->car = (char)FindCarIndex(id);
    }
}

// The float flavour (0x1E760): 3 = greater, 1 = equal, 0 = less.
static inline int CompareFloat(float value, const float *rowValue)
{
    if (value > *rowValue)
        return 3;
    if (*rowValue > value)
        return 0;
    return 1;
}

// FUNCTION: 0x0001e760
// Insert a new row into a time table (values are floats) at the first row whose comparison equals mode.
void __stdcall InsertTime(SRecordTable *table, int mode, float value, int player)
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

// 3 = value greater than the row's, 1 = equal, 0 = less.
static inline int CompareValue(int value, int rowValue)
{
    if (value > rowValue)
        return 3;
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

// Row comparison of the table mergers: 3 = greater, 0 = less, 1 = equal value but a different entry,
// 2 = the very same entry.
template <class ROW>
static __forceinline bool SameEntry(const ROW *dst, const ROW *src)
{
    for (int i = 0; dst->name[i]; i++) {
        if (dst->name[i] != src->name[i])
            return false;
    }
    return dst->car == src->car && dst->colour == src->colour && dst->date == src->date;
}
// 3 and 0 must share one return, 2 and 1 must have their own.
template <class ROW, class V>
static __forceinline int CompareEntry(V value, const ROW *dst, const ROW *src)
{
    int result;
    if (value > *(const V *)&dst->value)
        result = 3;
    else if (value < *(const V *)&dst->value)
        result = 0;
    else if (SameEntry(dst, src))
        return 2;
    else
        return 1;
    return result;
}

// An event result row (0x30 bytes) as the merger sees it: the record row fields, then 0x14 more bytes.
struct SResultEntry
{
    unsigned short name[9];
    char           car, colour, player, date;
    char           pad16[2];
    int            value;
    char           tail[0x30 - 0x1C];
};
struct SResultEntries { SResultEntry rows[5]; };

// FUNCTION: 0x0001e8d0
// Merge the entries of the table `src` into `dst`.
void __stdcall MergeScores(SRecordTable *dst, int mode, const SRecordTable *src)
{
    for (int n = 0; n < 5; n++) {
        const SRecordRow *s = &src->rows[n];
        if ((unsigned char)s->date == 0xff)
            continue;
        for (int j = 0; j < 5; j++) {
            SRecordRow *d = &dst->rows[j];
            int r = CompareEntry<SRecordRow, int>(s->value, d, s);
            if (r == 2)
                break;
            if (r == mode) {
                for (int k = 4; k > j; k--)
                    dst->rows[k] = dst->rows[k - 1];
                *d = *s;
                break;
            }
        }
    }
}

// FUNCTION: 0x0001e9e0
// As MergeScores, for the float tables.
void __stdcall MergeTimes(SRecordTable *dst, int mode, const SRecordTable *src)
{
    for (int n = 0; n < 5; n++) {
        const SRecordRow *s = &src->rows[n];
        if ((unsigned char)s->date == 0xff)
            continue;
        for (int j = 0; j < 5; j++) {
            SRecordRow *d = &dst->rows[j];
            int r = CompareEntry<SRecordRow, float>(*(const float *)&s->value, d, s);
            if (r == 2)
                break;
            if (r == mode) {
                for (int k = 4; k > j; k--)
                    dst->rows[k] = dst->rows[k - 1];
                *d = *s;
                break;
            }
        }
    }
}

// FUNCTION: 0x0001eb00
bool HasResultFor(const SResultTable *table, int player)
{
    for (int i = 0; i < 5; i++) {
        if (table->rows[i].player == player)
            return true;
    }
    return false;
}

// FUNCTION: 0x0001eb20
void __stdcall InsertResult(SResultTableV *table, int value, int player, int mode)
{
    unsigned i = 0;
    while (CompareValue(value, table->rows[i].value) != mode) {
        if (++i >= 5)
            return;
    }
    SResultRowV *row = &table->rows[i];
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
    SResultEntries *dst = (SResultEntries *)dstTable;
    const SResultEntries *src = (const SResultEntries *)srcTable;
    for (int n = 0; n < 5; n++) {
        const SResultEntry *s = &src->rows[n];
        if ((unsigned char)s->date == 0xff)
            continue;
        for (int j = 0; j < 5; j++) {
            SResultEntry *d = &dst->rows[j];
            int r = CompareEntry<SResultEntry, int>(s->value, d, s);
            if (r == 2)
                break;
            if (r == mode) {
                for (int k = 4; k > j; k--)
                    dst->rows[k] = dst->rows[k - 1];
                *d = *s;
                break;
            }
        }
    }
}

// FUNCTION: 0x0001ece0
// Submit a player's results to a track's four tables (flags: 1 = time, 2 = score, 4 and 8 = the other two times);
// true if the player ended up listed in any of them.
bool __stdcall SubmitTrackResult(STrackRecords *tracks, int player, unsigned char flags)
{
    CONV_STACK(player);
    CONV_STACK(flags);
    const CRacer *racer = &g_raceState.racerPool[player];
    if (flags & 1)
        InsertTime(&tracks->tables[0], 0, racer->progress.finalScore.bestLapTime, player);
    if (flags & 2)
        InsertRecord(&tracks->tables[1], racer->progress.finalScore.takedowns, player, 3);
    if (flags & 4)
        InsertTime(&tracks->tables[2], 3, racer->progress.finalScore.driftBest, player);
    if (flags & 8)
        InsertTime(&tracks->tables[3], 3, racer->progress.finalScore.oncomingBest, player);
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
// Submit this player's result for a crash event; true if it ranked. `mode` 1 is a team of two. Their racers must be in an array.
bool SubmitEventResult(int mode, int player, SEventRecords *ev)
{
    int offset = player * sizeof(CRacer);
    if (mode == 1) {
        if (g_frontEndRequest.m_online)
            return false;
        // The team score: this player's racer and the one in the other slot.
        CRacer *team[2] = { RacerAtOffset(offset), g_raceState.racers[RacerAtOffset(offset)->progress.slot == 0] };
        InsertResult((SResultTableV *)&ev->results, team[1]->progress.finalScore.crashTotal + team[0]->progress.finalScore.crashTotal, player, 3);
        for (int i = 0; i < 5; i++)
            if (ev->results.rows[i].player == player)
                return true;
        return false;
    }
    InsertRecord(&ev->times, RacerAtOffset(offset)->progress.finalScore.crashTotal, player, 3);
    for (int i = 0; i < 5; i++)
        if (ev->times.rows[i].player == player)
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
    g_45B9B0 = 0;
    g_recordsTrackIdHi = 0;
    g_44D678 = 0;
    g_recordsCrashEventIdHi = 0;
    g_44D670 = 3;
    return true;
}

// FUNCTION: 0x0001ee80
// Submit the finished race to the records: a crash event (flags 0x10 alone / 0x20 as a team) or a track (the second player
// too when twoPlayers).
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers)
{
    CONV_STACK(twoPlayers);
    ClearRecordPlayers(records);
    g_44D670 = 3;
    if (!flags)
        return false;
    bool ranked = false;
    char *session = (char *)g_session;
    if (flags & 0x30) {
        CgsID id = *(CgsID *)(session + 0x70);
        g_44D678 = (int)id;
        g_recordsCrashEventIdHi = (int)(id >> 32);
        SEventRecords *ev = &records->events[FindCrashEventIndex(id)];
        if (flags & 0x10) {
            g_44D670 = 1;
            ranked = SubmitEventResult(0, 0, ev);
        } else {
            g_44D670 = 2;
            ranked = SubmitEventResult(1, 0, ev);
        }
    } else {
        CgsID track = *(CgsID *)(session + 8);
        g_44D670 = 0;
        g_45B9B0 = (int)track;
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

// An event result row (0x30 bytes): the best row's name/car/colour/player, a value, and a second name.
struct SResultRowR
{
    unsigned short name[9];             // +0x00
    char           car;                 // +0x12
    char           colour;              // +0x13
    char           player;              // +0x14 -1 = empty
    unsigned char  date;                // +0x15 0xFF = empty; must be unsigned
    char           pad16[2];
    int            value;               // +0x18
    unsigned short name2[9];            // +0x1C
    char           car2;                // +0x2E
    char           colour2;             // +0x2F
};

static __forceinline void ResetTimeRow(SRecordRow *row)
{
    CopyName(row->name, g_defaultRecordName);
    row->car = 0; row->colour = 0; row->player = -1;
    row->date = 0xFF;
    row->value = 0;
}
static __forceinline void ResetResultRow(SResultRowR *row)
{
    CopyName(row->name, g_defaultRecordName);
    row->car = 0; row->colour = 0; row->player = -1; row->date = 0xFF;
    row->value = 0;
    CopyName(row->name2, g_defaultRecordName);
    row->car2 = 0; row->colour2 = 0;
}

// FUNCTION: 0x0001efe0
// Reset every event leaderboard: five time rows and five result rows per event get the placeholder
// name, no car/colour/player and a zero value. The rows must be written out, not looped over.
void __stdcall ResetEventRecords(SRecords *records)
{
    for (int e = 0; e < kNumRecordEvents; e++) {
        // each address must be worked out anew from `records` as an integer
        ResetTimeRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4EC0));
        ResetTimeRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4EDC));
        ResetTimeRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4EF8));
        ResetTimeRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4F14));
        ResetTimeRow((SRecordRow *)(((int)records + e * 0x17C) + 0x4F30));
        ResetResultRow((SResultRowR *)(((int)records + e * 0x17C) + 0x4F4C));
        ResetResultRow((SResultRowR *)(((int)records + e * 0x17C) + 0x4F7C));
        ResetResultRow((SResultRowR *)(((int)records + e * 0x17C) + 0x4FAC));
        ResetResultRow((SResultRowR *)(((int)records + e * 0x17C) + 0x4FDC));
        ResetResultRow((SResultRowR *)(((int)records + e * 0x17C) + 0x500C));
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
            case 0:
                for (int i = 0; i < 5; i++) {
                    SRecordRow *row = &tab->rows[i];
                    CopyName(row->name, g_defaultRecordName);
                    row->car = 0; row->colour = 0; row->player = -1; row->date = -1;
                    *(float *)&row->value = 3.402823466e+38f;
                }
                break;
            case 1:
                for (int i = 0; i < 5; i++) {
                    SRecordRow *row = &tab->rows[i];
                    CopyName(row->name, g_defaultRecordName);
                    row->car = 0; row->colour = 0; row->player = -1; row->date = -1;
                    row->value = 0;
                }
                break;
            case 2: {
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
            case 3:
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

// ==== data this file owns (values and order from the XBE) ====
UTF16 g_defaultRecordName[5] = { '#', '@', '|', '^', 0 }; // 0x003C83D4 must not be const
extern UTF16 g_3C83E0[];
UTF16 g_3C83E0[2] = { '-', 0 };                          // 0x003C83E0 (nothing reads it)
int g_44D670;                                            // 0x0044D670
#include "game/savegame.h"
SGameProgress g_progress;                            // 0x0044D680
// Used by profiles.cpp only, but they must be here, with their zeros written out: that decides where they lie in memory.
extern const char *g_slotDefaultName;
const char *g_slotDefaultName = 0;                       // 0x004A1C7C
extern char g_slotNameBuf[32];
char g_slotNameBuf[32] = { 0 };                          // 0x004A1C80
// ==== end of data ====
