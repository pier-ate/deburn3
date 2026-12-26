// Harness driver for src/profile/profile_002.cpp.
#include "core/inobject.h"
#include "profile/records.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

struct SResultRowV { char pad00[0x18]; int value; unsigned short name[9]; char car, colour; };
struct SResultTableV { SResultRowV rows[5]; };
void __stdcall InsertTime(SRecordTable *table, int mode, float value, int player);
void __stdcall InsertRecord(SRecordTable *table, int value, int player, int mode);
void __stdcall InsertResult(SResultTableV *table, int value, int player, int mode);
bool HasResultFor(const SResultTable *table, int player);
bool ResetRecords(SRecords *records);
bool __stdcall SubmitTrackResult(STrackRecords *tracks, int player, unsigned char flags);
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track);
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event);
void ClearRecordPlayers(SRecords *records);
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers);
void __stdcall MergeRecords(SRecords *saved, const SRecords *live);
extern CgsID g_45B9B0, g_44D678; extern int g_44D670;
int FindTrackIndex(CgsID id) { g_fp(); return (int)id + (int)(id >> 32); }   // w49r: both halves (cdecl, id on the stack)
PIN_FUNC(FindTrackIndex);
int FindVehicleIndex(CgsID id) { g_fp(); return (int)id + (int)(id >> 32) + 1; }
PIN_FUNC(FindVehicleIndex);

unsigned short g_defaultRecordName[9] = { '#', '@', '|', '^', 0, 0, '-', 0 };   // 0x3C83D4 (real ResetTrackRecords is in src)

// Externals of the row fillers.
#include "vehicle/netsnapshot.h"
#include <xtl.h>
volatile int g_sA;
int FindCarIndex(CgsID id) { g_fp(); return (int)id + (int)(id >> 32); }
PIN_FUNC(FindCarIndex);
#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#define g_playerNames IN_OBJECT(g_game, 0x28934, unsigned short (*)[2][18])  // 0x004CFAD4
void WINAPI GetSystemTime(SYSTEMTIME *t)
{
    const void *volatile esc = t;
    (void)esc;
    t->wYear = (WORD)g_sA; t->wMonth = (WORD)g_sA; t->wDayOfWeek = 0; t->wDay = (WORD)g_sA;
    t->wHour = (WORD)g_sA; t->wMinute = (WORD)g_sA; t->wSecond = (WORD)g_sA; t->wMilliseconds = 0;
    g_fp();
}
PIN_FUNC(GetSystemTime);

SEventRecords g_ev;
#include "game/racers.h"
#define g_73B938 IN_OBJECT(g_world, 0x12cf38, int *)  // 0x0073B938
#include "frontend/frontendrequest.h"
CFrontEndRequest g_frontEndRequest;
// esc312: re-escaped g_73B938 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_raceState, &g_frontEndRequest, &g_session, g_playerNames, &g_fe_5A3759, &g_73B938 };
bool SubmitEventResult(int mode, int player, SEventRecords *ev);
SRecords g_records[2];                  // o5x: [0] 0x0044D680 the saved records, [1] the live ones
void *volatile g_escRecords[] = { g_records };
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
    InsertTime(&g_ev.times, 3, *(volatile float *)&g_sink, player);
    InsertRecord(&g_ev.times, g_sink, player, 3);
    InsertResult((SResultTableV *)&g_ev.results, g_sink, player, 3);
    g_sink = SubmitEventResult(g_sink, player, &g_ev);
    g_sink = SubmitTrackResult(&g_records[1].tracks[0], player, (unsigned char)g_sink);
    MergeRecords(&g_records[1], &g_records[0]);
    g_sink = SubmitRaceRecords(&g_records[1], g_sink, g_sink != 0);
}
