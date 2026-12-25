// Harness driver for src/online/statkeys.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"
#include "common/pin.h"
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/vehicledb.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/savegame.h"
CTextBank *g_textBank;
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
extern char g_rankAuth[];
extern SRankPlayer g_rankPlayers[];
void *volatile g_lobbyStateAddr[] = { &g_rankWhen, g_rankAuth, &g_rankNumPlayers, g_rankPlayers, &g_lobbyRecord };
// esc189: 0x158A60 / 0x157720 are leaves that write nothing: LEAF_CLOBBER, no opaque call.
#include "common/leafclob.h"
int FindCarIndex(CgsID id) { int r = (int)id; LEAF_CLOBBER(); return r; }
// esc372: a read-only FindTrackIndex (the real loop over a track table) was neutral for 0xB4B10 (3: EBX vs EAX
// for a count read after an unrelated call); kept the old form.
int FindTrackIndex(CgsID id) { g_statClob(21); return (int)id + 1; }
int FindVehicleIndex(CgsID id) { int r = (int)id + 2; LEAF_CLOBBER(); return r; }
PIN_FUNC(FindCarIndex);
PIN_FUNC(FindTrackIndex);
PIN_FUNC(FindVehicleIndex);
#include "../frontend/online/C_vt_003ABE14.unicode.cpp"
// 0x1BD420 CLobbyClient::SubmitRanking: the real body (this=EBX, record=EDI).
#include "../../src/cg1/online/online_005.cpp"
static void *AllocImpl(int size, int flags) { g_statClob(1); return (void *)(size + flags); }
static void FreeImpl(void *p) { g_statClob((int)p); }
void *(*g_onlineAlloc)(int size, int flags) = AllocImpl;
void (*g_onlineFree)(void *mem) = FreeImpl;
CB3Game g_game;
CRaceState g_raceState;
SProfileRecord *g_profile;
// (esc682: the full table is src/camera/carids.inc, written by tools/gentables.py; see camera_005.cpp)
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
int g_fe_463B00, g_fe_463B70, g_fe_463B74;
CgsID g_tourEvent, g_tourTrack;  extern CgsID g_fe_463B78;
int g_profileCar;
struct SRegionCount { int byLevel[4]; int total; };
SRegionCount g_regionSplit[6];          // 0x0044D1C4
int g_44D1BC, g_numGoalsDoneB, g_numGoalsDone, g_profileCompletion;
extern const char g_lobbyRequestData[];
const char g_lobbyRequestData[] = "";
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_regionSplit
// (0x44D1C4; its `total` fields were g_fe_44D1D0 .. g_fe_44D234 before), g_44D1BC, g_numGoalsDoneB, g_numGoalsDone,
// g_profileCar, g_profileCompletion
// esc329: re-escaped g_fe_463B78 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_tourTrack, g_profile, g_fe_463B00, g_tourEvent (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_onlineAlloc, &g_onlineFree, &g_fe_463B70,
    &g_game, &g_raceState, &g_tourTrack, &g_profile, &g_fe_463B00, &g_tourEvent, &g_fe_463B78 };

// 0xB4B10: this=EAX.
static __declspec(noinline) void CallB4B10(C_vt_003ABE64 *s) { s->Func_B4B10(); }

extern "C" __declspec(dllexport) void HarnessEntry(int code, C_vt_003ABE64 *s)
{
    ShowLobbyError(code);
    CallB4B10(s);
}
