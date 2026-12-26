// Leaderboards: best times and results per track and event (config/tu_split.csv tu 20,
// 0x1E5F0-0x1F7C0, .CRT$XCU segment 14). Only the table walkers are decompiled so far.
// Placeholder names.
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
#include "frontend/screens_026.h"
#include "app/racetask.h"
#include "vehicle/netsnapshot.h"
#include "camera/cartables.h"
#include "cg1/wstring.h"
#include <xtl.h>
#include "core/conv.h"

int FindTrackIndex(CgsID id);                   // 0x158640 (cdecl)
#include "assets/vehicledb.h"           // FindVehicleIndex (0x157720, cdecl): indexes the event records too

// The table mergers (dst and mode on the stack, src in EDX; ret 8).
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
#define g_45B9B4 (((int *)&g_45B9B0)[1])
#define g_44D678 (*(int *)&g_44D678)
#define g_44D67C (((int *)&g_44D678)[1])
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
// The session from +8 on: car ids at +8, colours at +0x70 (4 bytes per player). FillRecordRow reads
// both through one session+8 pointer (the game's `add edi,8` scheduled after the car-id loads).
struct SSessionBase8 { char pad00[8]; CgsID car[2]; char pad18[0x70 - 0x18]; char colour[2][4]; };
#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player

// WStrNCpy(dst, src, 9) expanded inline (the game calls the plain function in one place).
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
// Fill a row with the player's name, car, colour, slot and a date stamp (EBX = player, ESI = row).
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
// As FillRecordRow, for a result row: the racer's name and car (EAX = player, ECX = row).
void FillResultRow(SResultRowV *row, int player)
{
    FillRecordRow(player, (SRecordRow *)row);
    int local = ((char *)g_raceState.racerPool + 0x19bc)[player * 0x27e0] == 0;
    CopyName(row->name, (const UTF16 *)((char *)g_raceState.racers[local] + 0x1984));
    SSessionView *session = (SSessionView *)g_session;
    if (g_fe_5A3759) {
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
// (h1l: 3 and 0 share one return, 2 and 1 return on their own: with four plain returns the compiler
// threads 3 and 0 past the caller's `== 2` test, which the game keeps.)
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
// (esc208: the tail was 0x18, a 0x34-byte row; the game's stride and 12-dword copy are 0x30.)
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
// Merge the live ranked table into the saved one (src in EDX, dst and mode on the stack).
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
// true if the player ended up listed in any of them (tracks=EAX).
bool __stdcall SubmitTrackResult(STrackRecords *tracks, int player, unsigned char flags)
{
    CONV_STACK(player);
    CONV_STACK(flags);
    const char *racer = (const char *)&g_raceState.racerPool[player];
    if (flags & 1)
        InsertTime(&tracks->tables[0], 0, *(float *)(racer + 0x170C), player);
    if (flags & 2)
        InsertRecord(&tracks->tables[1], *(int *)(racer + 0x1738), player, 3);
    if (flags & 4)
        InsertTime(&tracks->tables[2], 3, *(float *)(racer + 0x1734), player);
    if (flags & 8)
        InsertTime(&tracks->tables[3], 3, *(float *)(racer + 0x172C), player);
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
    return me->progress.score + g_raceState.racers[me->progress.slot == 0]->progress.score;
}

// A pool racer by its byte offset (the game scales the player once, 0x1EDB2, for both arms).
static __forceinline CRacer *RacerAtOffset(int offset)
{
    return (CRacer *)((char *)g_raceState.racerPool + offset);
}

// FUNCTION: 0x0001edb0
// h18c 4 -> MATCH: the two racers in an array `team[2]` (separate pointer locals stay 4: VC folds them before register
// allocation, an array element only later, so the other racer's pointer reuses ECX), and every read through racerPool.
// Older notes (h10c: 4 after 88 forms of the slot test, the racer and its score as inlines with and without a local; only reg choice, esc317 class: register tie (skip):racer ptr/sum in edx/ecx vs ecx/edx; tried: add order, locals split, idx hoist, byte vs int index, unsigned slot local, other declared first, me before flag check, int index sum split, inverted index (30), sum via me first, raw idx byte/score reads, pool-first split, other-pointer local, non-1 arm first (102), flag loop without early return (59), unsigned loop counter (10: signed jl needed), idx helper (build fail); m35: racer pointer local + racer value first in the sum: unchanged 4 lines; sv40: sum split into two statements, ternary index, named other-index local, two value locals: all score 4; sv64: typed CRaceProgress::score/slot, !slot, other-first sum, TeamScore inline helper: all 4, ternary/if index/bool local/swapped arms worse; esc149: sum through the raw idx, other-racer pointer local, named score local (all 4), racer pointer for both arms (20); suspect: allocator tie or caller SubmitRaceRecords shape; best score 4; esc660, 19 forms: typed `me` pointer, other-index / racer-pointer / racers-base / progress-pointer locals, the sum written directly in the call in either order, unsigned index (all 4), ternary racer (34), bool index (35), aggregate copies (the 0x18510 lever) of the racer pointer (9), the other score (14), the slot byte (5), the sum or the index (4). By esc642's count the game's index value does not advance the ECX/EDX rotation and ours does; f3d: 23 more forms, all 4 unless noted: `&racers[i]` pointer local, byte-scaled racers address, mode reused as the index, progress reference, flag local, index/own-score/other-score locals in every statement order, one score local shared by both arms, inline helpers returning the index (by idx or by player) or the racer pointer; the own score loaded above the mode test 38, a switch on mode 105, a bool-returning index helper 35)
// w49f: the diff is the pair (racer pointer, its score): game ptr ECX (reuses the index's register) + score EDX, ours
// ptr EDX + score ECX; esc642's reading: the game's setcc index does not advance the EAX/ECX/EDX rotation (a cross-
// block or 2+-use value would not), ours does. The index is computed after the g_frontEndRequest.m_online test in the game, so it
// cannot be hoisted into a cross-block value; no second legitimate use of the index exists in the arm.
// f38c (6 forms, all 4 unless noted): a `CRaceState *rs` local for both reads, the index held in the racer pointer
// variable itself (`r = (CRacer *)(slot == 0); r = racers[(int)r]`), the pool pointer or a `score` local shared by
// both mode arms, a `CRacer **` stepped by the slot test 44, typed `me` for both arms 20.
// Submit this player's result for an event; true if it ranked.
bool SubmitEventResult(int mode, int player, SEventRecords *ev)
{
    int offset = player * sizeof(CRacer);
    if (mode == 1) {
        if (g_frontEndRequest.m_online)
            return false;
        // The team score: this player's racer and the one in the other slot.
        CRacer *team[2] = { RacerAtOffset(offset), g_raceState.racers[RacerAtOffset(offset)->progress.slot == 0] };
        InsertResult((SResultTableV *)&ev->results, team[1]->progress.score + team[0]->progress.score, player, 3);
        for (int i = 0; i < 5; i++)
            if (ev->results.rows[i].player == player)
                return true;
        return false;
    }
    InsertRecord(&ev->times, RacerAtOffset(offset)->progress.score, player, 3);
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
    g_45B9B4 = 0;
    g_44D678 = 0;
    g_44D67C = 0;
    g_44D670 = 3;
    return true;
}

// FUNCTION: 0x0001ee80
// Submit the finished race to the records: an event (flags 0x10 / 0x20) or a track (the second player too
// when twoPlayers). EAX = records, EBX = flags.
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
        g_44D67C = (int)(id >> 32);
        SEventRecords *ev = &records->events[FindVehicleIndex(id)];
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
        g_45B9B4 = (int)(track >> 32);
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
    return &records->events[FindVehicleIndex(event)];
}

// An event result row (0x30 bytes): the best row's name/car/colour/player, a value, and a second name.
struct SResultRowR
{
    unsigned short name[9];             // +0x00
    char           car;                 // +0x12
    char           colour;              // +0x13
    char           player;              // +0x14 -1 = empty
    unsigned char  date;                // +0x15 0xFF = empty (m32x: unsigned, see ResetTimeRow)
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
    // m32x: the date is an unsigned char (FillRecordRow stores up to 236, the savegame merge compares it with 0xFF), so its 0xFF is another
    // constant than the player's -1: two constant webs of 10 stores, not one of 20 (0x1EFE0 10 -> 0).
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

// m8v (10 unchanged, 61 forms): the name copy as an explicit dst - src loop for rows 4 and 5 gives the same 10; equal arms are worse.
// m17s (11 forms, 10 holds): copy helper variants for rows 4 / 5 10 or 102-271; real 5-row loops 719-1142.
// m21s (25 forms with m20s, 10 holds): table helpers 283-501, two loops 803, a float zero 295.
// m32x: 10 -> 0 with the unsigned date (tools/regorder.py --costs: EBX was avoided because the one web of -1, saving 100 * 9, could only take it).
// FUNCTION: 0x0001efe0
// Reset every event leaderboard: five time rows and five result rows per event get the placeholder
// name, no car/colour/player and a zero value (the five-row loops are unrolled in the game).
void __stdcall ResetEventRecords(SRecords *records)
{
    for (int e = 0; e < kNumRecordEvents; e++) {
        // integer base: the game recomputes each row from it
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

// h17c: which of cases 1-3 store an int 0 and which a 0.0f, all 8 ways, for / while: 51 is the best (int, float, float).
// m5s (34 forms, 51 holds): what is left is case 2's loop counter (in memory in the game, EBP in ours), a register choice that flips
// after the second loop, not a merge of the case bodies.
// m8v (51 unchanged, 13 forms): case 2 with `while (++i < 5)`, a const int & index, a second countdown: 51; equal arms 108 / 249; a volatile
// countdown with a row pointer 110: case 2 is then right, but cases 0 and 1 put their counters in EBP.
// m13v (51 unchanged, 60 builds; 18 in scratch, volatile, not kept): in cases 0, 1 AND 2 `int i = 0; volatile int left = 5; int n;
// do { row = &tab->rows[i]; ..; i++; n = left - 1; left = n; } while (n);`, case 3 as it is: 162 of 162 instructions and all registers right.
// Left: `left = 5` comes before `sub eax, name` (game after). `d = (int)tab->rows - (int)name; if (d) left = 5; else left = 5;` turns
// that order but keeps tab in a register of its own (134).
// m14v (51 unchanged, 40 builds): which loops spill their counter depends on the NUMBER of equal loops, not on their code: with 4 loops two
// spill, 5 two, 6 three, 8 four (the game: three of 4). Six loops (two more in front) give the last four the game's pattern. Loops behind a
// constant false condition, borders and extra cases vanish too early to count; equal arms in one loop's CopyName change all of them (93-212).
// FUNCTION: 0x0001f450 (MATCH m32x 51 -> 0: SRecordRow::date is unsigned, so its 0xFF is another constant than the player's -1. Older, solved by that: h12c: 51 holds, 376 climbed forms of cases 2 and 3; cases 0 and 1 match; the game's cases 2 and 3 are two separate loops (2: counter on the stack with the bp copy temp, 3: counter in EBP with the bx copy temp and a re-made bx zero) while the compiler merges our identical bodies into one; tried: row-pointer walk, indexed rows, do-while countdown in all cases (218), do-while case 2/3 (186), shared counter local (159), countdown index case 2 and/or 3 (57-101), while-loop case 2 (51 tie); esc340: case 2 for + case 3 while (51, the loop form is canonicalised), an extra `row->value = 0` before case 3's float store (55); class: register-allocation tie between the four case loops' counters (game: cases 0-2 spill the counter and use BP for the copy temp, case 3 counter EBP + BX temp; ours splits after case 1); suspect: the case 2/3 register split comes from the copy temp (bp vs bx) and needs a different CopyName/zero-live shape; best score 51; m9v 51 unchanged, 45 forms: CopyName with equal arms, named zeros or a second tail 51-241, equal arms on case 2 / 3's zero stores 51-62, case 3 as `default` 101, a duplicate fifth case 154, the case bodies in another order 51-73)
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
UTF16 g_defaultRecordName[5] = { '#', '@', '|', '^', 0 }; // 0x003C83D4 (q31x: .data, so not const)
extern UTF16 g_3C83E0[];
UTF16 g_3C83E0[2] = { '-', 0 };                          // 0x003C83E0 (nothing reads it)
int g_44D670;                                            // 0x0044D670
#include "game/savegame.h"
SGameProgress g_progress;                            // 0x0044D680 (q33x: from game/savegame.cpp)
// (q33x) Read by profiles.cpp only; the zeros written out stand between app_002's and rumbletuning's, so in front of its file. Which file of rows
// 6 to 20 is not known; this one has the other profile data there.
extern const char *g_slotDefaultName;
const char *g_slotDefaultName = 0;                       // 0x004A1C7C
extern char g_slotNameBuf[32];
char g_slotNameBuf[32] = { 0 };                          // 0x004A1C80
// ==== end of data ====
