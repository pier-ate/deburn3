// Harness driver for src/game/eventrecords.cpp.
// HARNESS-ORDER: drv-first
// (n16x: the order of two loads in 0x5F4A0, 0x5F0A0 and 0x5FD30 hangs on the symbol numbers of g_game, g_world and the TU's strings modulo 64;
// the driver gives them the places of the whole-program link, see g_state.. below. The set-ups, the rules objects and the race task are places
// in g_game, as in the game: no objects of their own here.)
#include "core/inobject.h"
#include "game/eventrequest.h"
#include "game/b3game.h"
#include "frontend/menuflow.h"
#include "common/conv.h"
#include "common/pin.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include <string.h>
#include "core/random.h"

static void (*volatile g_fp)();
// n16x, o4x: names that nothing reads, for the numbers above only. How many depends on the globals the headers declare: since p8x joined
// g_frontEndShared and others, 9 to 21 names gave 11 of 11. q27x: 45 to 63 since the event ids are tables of the TU, not literals (swept 0 to 63 in
// steps of 2), so 54. If the three functions turn again, sweep again.
#define NINE_NAMES(k) g_state##k##1, g_state##k##2, g_state##k##3, g_state##k##4, g_state##k##5, g_state##k##6, g_state##k##7, g_state##k##8, g_state##k##9
int NINE_NAMES(a), NINE_NAMES(b), NINE_NAMES(c), NINE_NAMES(d), NINE_NAMES(e), NINE_NAMES(f);
volatile int g_sink;

CCarSlots     g_carSlots;
#define g_gameDataValue IN_OBJECT(g_world, 0x126b40, int *)  // 0x00735540
#define g_gameDataKind IN_OBJECT(g_world, 0x126b3c, int *)  // 0x0073553C
#define g_sharedTraffic IN_OBJECT(g_world, 0x126b4b, bool *)  // 0x0073554B
// The game takes these globals' addresses elsewhere (store order in Start).
void *volatile g_addrs[] = { &g_gameDataValue, &g_gameDataKind, &g_sharedTraffic };
struct CFrontEndRequest { int m_data[0x34]; };

// 0x62DE0: this and everything on the stack, ret 0x14.
bool CCarSlots::Set(int index, SCarId car, int colour)
{
    CONV_STACK_THIS();
    CONV_STACK(index);
    CONV_STACK(car);
    CONV_STACK(colour);
    g_fp();
    g_sink = index + car.lo + colour;
    return true;
}

// 0x61B20 (request=EAX, a leaf).
void ResetFrontEndRequest(CFrontEndRequest *request)
{
    request->m_data[0x31] = 3;
    request->m_data[0] = 0;
}

CB3Game g_game;

// ---- SetupSingleEvent (0x5F4A0) / SetupSplitScreen (0x5F7B0).
CStageBase *SetupSingleEvent(CEventRequest *request);
CStageBase *SetupSplitScreen(CEventRequest *request);
#include "camera/cartables.h"
#include "frontend/online/gameoptions.h"
#include "world/eventdata.h"
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
const int g_vehicleCategory[ONL_NUM_VEHICLES] = { 1 };
int FindCarIndex(CgsID id)              // 0x158A60 (camera/cartables)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
void CB3GameData::Configure(int kind, int value, bool flag)   // 0x18BED0 (this=EAX, kind=ECX, value=EDX)
{
    m_value = value;
    m_sharedTraffic = flag;
    switch (kind) {                     // copy of src/world/eventdata.cpp
    case 0: m_rivalSet = 1; return;
    case 1: m_rivalSet = 4; return;
    case 2: m_rivalSet = 3; return;
    case 3: m_rivalSet = 2; return;
    case 4: m_rivalSet = 5; return;
    default: m_rivalSet = 0; return;
    }
}

// ---- SetupCrashParty (0x5FB20) / SetupOnlineRace (0x5FD30).
extern const char *g_gameDataFile;
void *volatile g_trackListAddr = &g_game.trackList;     // the game takes its address (loader)
// n16x: the request's address is taken all over the game; without it here 0x5FD30 (which reads m_firstEvent past its parameter) is 2 at every pad.
void *volatile g_onlineAddrs[] = { &g_eventRequest };
// 0x1AEAA0 CgsIDFromString: name=EAX.
// (real body in eventrecords.cgsid.cpp since h14c)
// 0x1582D0: cdecl (the __int64 is on the stack), preserves EBX/EDI.
CgsID GetEventTrack(CgsID event)
{
    g_fp();
    return event + 1;
}
// 0x1574F0: out=EAX, id on the stack, ret 8 (`this` unused).
char *volatile g_pathOut;
void CIdList::GetTrackPath(char *out, CgsID id)
{
    CONV_STACK(id);
    g_pathOut = out;
    out[0] = 't';
    g_fp();
    g_sink = (int)id;
}
// CRT strcat is an intrinsic; nothing to stub.
SEventKey g_key;
SEventEntry *volatile g_found;

// ---- PickEventCar (0x5EC40): picks=EAX, stage=ECX, request and slot on the stack, ret 8.
struct SCarPick;
CgsID __stdcall PickEventCar(const SCarPick *picks, int stage, CEventRequest *request, int slot);     // n12x: the 64-bit id (was SCarId)
bool CIdList::Contains(CgsID id)       // 0x1571C0 (this=EAX, ret 8): the real body
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}
#define g_feRandom IN_OBJECT(g_game, 0x2ae38, CRandom *)  // 0x004D1FD8
extern "C" int __cdecl _strnicmp(const char *a, const char *b, size_t n)    // 0x244BB1
{
    g_fp();
    return a[n] - *b;
}
PIN_FUNC(_strnicmp);
const SCarPick *volatile g_picks;
volatile int g_stage, g_slot;
// esc312: re-escaped g_feRandom (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_pickAddrs[] = { &g_vehicleList, &g_calculatedData, &g_feRandom };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_sink = (int)PickEventCar(g_picks, 0, &g_eventRequest, g_slot);       // 0x5F1EE: push 0; push ebx; xor ecx,ecx; mov eax,esi
    g_eventRequest.Start();                 // 0x2816b: mov eax,0x463af0
    g_sink = SetupSingleEvent(&g_eventRequest)->m_id;
    g_sink = SetupSplitScreen(&g_eventRequest)->m_id;
    g_sink = SetupCrashParty(&g_eventRequest)->m_id;
    g_sink = SetupOnlineRace(&g_eventRequest)->m_id;
    if (IsCrashEventRequested())                      // 0x66b4d
        g_sink = 1;
    g_found = FindEvent(&g_key);            // 0x66de1 (key=ESI)
}

// PickEventCar 0x5EC40 is the real body in src since h14c (its stub is gone).
