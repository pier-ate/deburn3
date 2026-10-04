// Harness driver for src/profile/profile_002.cpp.
#include "profile/records.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

struct SResultRowV { char pad00[0x18]; int value; char pad1C[0x30 - 0x1C]; };
struct SResultTableV { SResultRowV rows[5]; };
void __stdcall InsertRecord(SRecordTable *table, int value, int player, int mode);
void __stdcall InsertResult(SResultTableV *table, int value, int player, int mode);
void FillRecordRow(int player, SRecordRow *row);
void FillResultRow(int player, SResultRowV *row);
bool HasResultFor(const SResultTable *table, int player);
bool ResetRecords(SRecords *records);
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track);
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event);
void ClearRecordPlayers(SRecords *records);
void __stdcall MergeRecords(SRecords *saved, const SRecords *live);

int g_45B9B0, g_45B9B4, g_44D678, g_44D67C, g_44D670;
int FindTrackIndex(CgsID id) { g_fp(); return (int)id; }
PIN_FUNC(FindTrackIndex);
int FindVehicleIndex(CgsID id) { g_fp(); return (int)id + 1; }
PIN_FUNC(FindVehicleIndex);

// src in EDX: the second argument of a pinned __fastcall.
void __fastcall TouchEdx(int a, const void *b) { g_sink = a + (int)b; g_fp(); }
PIN_FUNC(TouchEdx);
void __stdcall MergeTimes(SRecordTable *dst, int mode, const SRecordTable *src)
{
    CONV_STACK(dst); CONV_STACK(mode);
    TouchEdx(0, src);
    g_sink = (int)dst + mode;
}
void __stdcall MergeScores(SRecordTable *dst, int mode, const SRecordTable *src)
{
    CONV_STACK(dst); CONV_STACK(mode);
    TouchEdx(1, src);
    g_sink = (int)dst + mode;
}
void __stdcall MergeResults(SResultTable *dst, int mode, const SResultTable *src)
{
    CONV_STACK(dst); CONV_STACK(mode);
    TouchEdx(2, src);
    g_sink = (int)dst + mode;
}
void __stdcall ResetTrackRecords(SRecords *records) { CONV_STACK(records); g_fp(); g_sink = (int)records; }
void __stdcall ResetEventRecords(SRecords *records) { CONV_STACK(records); g_fp(); g_sink = (int)records + 1; }

// 0x1E5F0 (EBX = player, ESI = row) and 0x1E6B0 (EAX = player, ECX = row): not decompiled yet.
volatile int g_sA, g_sB, g_sC, g_sD;
volatile int g_sE;
__declspec(noinline) void FillRecordRow(int player, SRecordRow *row)
{
    int n = g_sE;
    g_fp();
    g_sA = player; g_sB = (int)row; g_sC = player; g_sD = (int)row;
    g_sE = n; g_sA = (int)row; g_sB = n; g_sC = (int)row; g_sD = n;
}
__declspec(noinline) void FillResultRow(int player, SResultRowV *row)
{
    g_sA = player; g_sB = (int)row;
    g_fp();
}

SEventRecords g_ev;
#include "game/racers.h"
CRaceState g_raceState;
int g_73B938;
bool g_fe_463D4E;
void *volatile harness_escape[] = { &g_raceState, &g_73B938, &g_fe_463D4E };
bool SubmitEventResult(int mode, int player, SEventRecords *ev);
SRecords g_records[2];
SResultTable g_table;
volatile void *g_out;

extern "C" __declspec(dllexport) void HarnessEntry(int player, CgsID id)
{
    if (HasResultFor(&g_table, player))        // 0xe5160: lea ecx,[...]; xor edx,edx
        g_sink = 1;
    if (ResetRecords(&g_records[0]))           // esi = 0x44d680
        g_sink = 2;
    g_out = TrackRecords(&g_records[1], id);
    g_out = EventRecords(&g_records[1], id);
    ClearRecordPlayers(&g_records[1]);
    InsertRecord(&g_ev.times, g_sink, player, 3);
    InsertResult((SResultTableV *)&g_ev.results, g_sink, player, 3);
    g_sink = SubmitEventResult(g_sink, player, &g_ev);
    MergeRecords(&g_records[1], &g_records[0]);
}
