// Harness driver for src/profile/profile_002.cpp.
#include "profile/records.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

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
    MergeRecords(&g_records[1], &g_records[0]);
}
