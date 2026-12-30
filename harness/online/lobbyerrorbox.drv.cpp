// Harness driver for src/online/lobbyerrorbox.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession.h"
#include "online/lobbyerrorbox.h"
#include "common/pin.h"
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/progressiondata.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "game/savegame.h"
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_ERRORTEXT
#include "../frontend/online/online_standins.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

// 0xB4B10 callees and globals.
static void (*volatile g_statClob)(int);
#include "cg1/online/lobbystubs.h"          // Tag*, LobbyApiRequest ... and the lobby virtuals
char        *g_lobbyRecord;
#include "eaonline/lobbygame.h"
LobbyApiGameT g_lobbyPlayInfo;          // 0x49F550 (p8x)
void *volatile g_lobbyStateAddr[] = { &g_lobbyPlayInfo.uWhen, g_lobbyPlayInfo.aAuth, &g_lobbyPlayInfo.iCount, g_lobbyPlayInfo.aOpp, &g_lobbyRecord };
// esc189: 0x158A60 / 0x157720 are leaves that write nothing: LEAF_CLOBBER, no opaque call.
#include "common/leafclob.h"
int FindCarIndex(CgsID id) { int r = (int)id; LEAF_CLOBBER(); return r; }
// esc372: a read-only FindTrackIndex (the real loop over a track table) was neutral for 0xB4B10 (3: EBX vs EAX
// for a count read after an unrelated call); kept the old form.
int FindTrackIndex(CgsID id) { g_statClob(21); return (int)id + 1; }
int FindCrashEventIndex(CgsID id) { int r = (int)id + 2; LEAF_CLOBBER(); return r; }
PIN_FUNC(FindCarIndex);
PIN_FUNC(FindTrackIndex);
PIN_FUNC(FindCrashEventIndex);
#include "../frontend/online/messagereply.unicode.cpp"
// 0x1BD420 CLobbyClient::SubmitRanking: the body of src/cg1/online/lobbyclient.cpp (this=EBX, record=EDI).
int CLobbyClient::SubmitRanking(char *record, const char *results, int size)
{
    *record = 0;
    TagFieldSetDate(record, size, "WHEN", g_lobbyPlayInfo.uWhen);
    TagFieldSetString(record, size, "REPT", m_userName);
    TagFieldSetString(record, size, "AUTH", g_lobbyPlayInfo.aAuth);
    TagFieldSetNumber(record, size, "VENUE", 0);
    for (int i = 0; i < g_lobbyPlayInfo.iCount; i++) {
        char tag[32];
        sprintf(tag, "NAME%d", i);
        TagFieldSetString(record, size, tag, g_lobbyPlayInfo.aOpp[i].aName);
        sprintf(tag, "TEAM%d", i);
        TagFieldSetNumber(record, size, tag, i);
        sprintf(tag, "WEIGHT%d", i);
        TagFieldSetNumber(record, size, tag, 0);
    }
    strncat(record, results, size);
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_RANK, record, LobbyCallback, this);
    return GetLobbyStatus();
}
static void *AllocImpl(int size, int flags) { g_statClob(1); return (void *)(size + flags); }
static void FreeImpl(void *p) { g_statClob((int)p); }
void *(*g_onlineAlloc)(int size, int flags) = AllocImpl;
void (*g_onlineFree)(void *mem) = FreeImpl;
CB3Game g_game;
SProfileRecord *g_profile;
// (esc682: the full table is src/camera/carids.inc, written by tools/gentables.py; see cartables.cpp)
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
#define g_onlinePartnerCarId IN_OBJECT(g_eventRequest, 0x88, CgsID *)  // 0x00463B78
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_regionSplit
// (0x44D1C4; its `total` fields were g_fe_44D1D0 .. g_fe_44D234 before), g_44D1BC, g_numGoalsDoneB, g_numGoalsDone,
// g_profileCar, g_profileCompletion
// esc329: re-escaped g_onlinePartnerCarId (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_tourTrack, g_profile, g_onlineRaceType, g_tourEvent (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_onlineAlloc, &g_onlineFree, &g_onlineCarId,
    &g_game, &g_raceState, &g_tourTrack, &g_profile, &g_onlineRaceType, &g_tourEvent, &g_onlinePartnerCarId };

// 0xB4B10: this=EAX.
static __declspec(noinline) void CallB4B10(CB3OnlineUploadResultsPage *s) { s->SubmitRanking(); }

extern "C" __declspec(dllexport) void HarnessEntry(int code, CB3OnlineUploadResultsPage *s)
{
    ShowLobbyError(code);
    CallB4B10(s);
}
