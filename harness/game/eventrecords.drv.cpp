// Harness driver for src/game/eventrecords.cpp.
#include "game/eventrequest.h"
#include "game/raceobj.h"
#include "frontend/menuflow.h"
#include "common/conv.h"
#include "common/pin.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include <string.h>
#include "core/random.h"

static void (*volatile g_fp)();
volatile int g_sink;

CEventRequest g_eventRequest;
CCarSlots     g_carSlots;
SEventList   *g_eventList;
CRaceSetup    g_tracker;
CRaceSetup    g_setups[5];
int  g_735540, g_73553C;
bool g_73554B, g_raceOver;
char g_raceSetupPlayer;
// The game takes these globals' addresses elsewhere (store order in Start).
void *volatile g_addrs[] = { &g_735540, &g_73553C, &g_73554B, &g_raceOver };
int  g_netCars[8];
int  g_netNumPlayers;
struct CFrontEndRequest { int m_data[0x34]; };
CFrontEndRequest g_frontEndRequest;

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

// ---- SetupMultiRace (0x5F4A0) / SetupTeamRace (0x5F7B0).
CRaceSetup *SetupMultiRace(CEventRequest *request);
CRaceSetup *SetupTeamRace(CEventRequest *request);
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "world/worldenv.h"
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES] = { 1 };
int FindCarIndex(CgsID id)              // 0x158A60 (camera_005)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
CB3GameData g_gameData;
void CB3GameData::Configure(int kind, int value, bool flag)   // 0x18BED0 (this=EAX, kind=ECX, value=EDX)
{
    m_580 = value;
    m_58B = flag;
    switch (kind) {                     // copy of src/world/pickups.cpp
    case 0: m_kind = 1; return;
    case 1: m_kind = 4; return;
    case 2: m_kind = 3; return;
    case 3: m_kind = 2; return;
    case 4: m_kind = 5; return;
    default: m_kind = 0; return;
    }
}
#define RULES_STORAGE(name)     __declspec(align(16)) char name##Storage[0x80];     __pragma(comment(linker, "/ALTERNATENAME:?" #name "@@3VCB3GameMode@@A=?" #name "Storage@@3PADA"))
RULES_STORAGE(g_multiRules0)
RULES_STORAGE(g_mode4D4BD8)
RULES_STORAGE(g_multiRules1)
RULES_STORAGE(g_multiRules2)
RULES_STORAGE(g_multiRules3)
RULES_STORAGE(g_teamRules0)
RULES_STORAGE(g_teamRules1)
RULES_STORAGE(g_teamRules2)
RULES_STORAGE(g_teamRules3)

// ---- SetupTeamCrash (0x5FB20) / SetupOnlineRace (0x5FD30).
CRaceSetup g_crashSetup1P, g_onlineSetup;
const char *g_gameDataFile = "Gamedata.bgd";
void *volatile g_trackListAddr = &g_game.trackList;     // the game takes its address (loader)
__declspec(align(16)) char g_crashRulesStorage1[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_modeNoGoalsB@@3VCB3GameMode@@A=?g_crashRulesStorage1@@3PADA")
__declspec(align(16)) char g_crashRulesStorage2[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_crashRules2P@@3VCB3GameMode@@A=?g_crashRulesStorage2@@3PADA")
// Distinct storage per rules object (one shared block makes the case arms identical).
__declspec(align(16)) char g_onlineRulesStorage0[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_onlineRules0@@3VCB3GameMode@@A=?g_onlineRulesStorage0@@3PADA")
__declspec(align(16)) char g_onlineRulesStorage1[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_onlineRules1@@3VCB3GameMode@@A=?g_onlineRulesStorage1@@3PADA")
__declspec(align(16)) char g_onlineRulesStorage2[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_onlineRules2@@3VCB3GameMode@@A=?g_onlineRulesStorage2@@3PADA")
__declspec(align(16)) char g_onlineRulesStorage3[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_onlineRules3@@3VCB3GameMode@@A=?g_onlineRulesStorage3@@3PADA")
__declspec(align(16)) char g_onlineRulesStorage4[0x80];
#pragma comment(linker, "/ALTERNATENAME:?g_onlineRules4@@3VCB3GameMode@@A=?g_onlineRulesStorage4@@3PADA")
char g_onlineOwner[0x10];
CgsID g_tourEvent;
// esc312: re-escaped g_tourEvent (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_onlineAddrs[] = { g_onlineOwner, &g_tourEvent };
// 0x1AEAA0 CgsIDFromString: name=EAX.
CgsID CgsIDFromString(const char *name)
{
    CgsID id = (unsigned char)*name;
    g_fp();
    return id * 3;
}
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
SCarId __stdcall PickEventCar(const SCarPick *picks, int stage, CEventRequest *request, int slot);
bool CIdList::Contains(CgsID id)       // 0x1571C0 (this=EAX, ret 8): the real body
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}
CIdList g_vehicleList;                  // 0x004D2000
bool    g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];     // 0x0044CFC8
CRandom g_feRandom;                     // 0x004D1FD8
extern "C" int __cdecl _strnicmp(const char *a, const char *b, size_t n)    // 0x244BB1
{
    g_fp();
    return a[n] - *b;
}
PIN_FUNC(_strnicmp);
const SCarPick *volatile g_picks;
volatile int g_stage, g_slot;
// esc312: re-escaped g_feRandom (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_pickAddrs[] = { &g_vehicleList, g_vehicleUnlocked, &g_feRandom };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_sink = (int)PickEventCar(g_picks, 0, &g_eventRequest, g_slot).lo;    // 0x5F1EE: push 0; push ebx; xor ecx,ecx; mov eax,esi
    g_eventRequest.Start();                 // 0x2816b: mov eax,0x463af0
    g_sink = SetupMultiRace(&g_eventRequest)->m_id;
    g_sink = SetupTeamRace(&g_eventRequest)->m_id;
    g_sink = SetupTeamCrash(&g_eventRequest)->m_id;
    g_sink = SetupOnlineRace(&g_eventRequest)->m_id;
    if (IsTeamEvent())                      // 0x66b4d
        g_sink = 1;
    g_found = FindEvent(&g_key);            // 0x66de1 (key=ESI)
}

// PickEventCar 0x5EC40: body disabled in src (see the note there); a stub keeps SetupMultiRace's shape.
#ifndef B3_FINAL_DRAFTS
SCarId __stdcall PickEventCar(const SCarPick *picks, int stage, CEventRequest *request, int slot)
{ CONV_STACK(request); SCarId r; *(volatile int *)&r = (int)picks - stage; *(volatile int *)&r = (int)request + slot; return r; }   // h2k: `picks - stage` first gives the game's picks=EAX, stage=ECX (122 -> 118). esc411: request on the stack as in the game (was EDX). f12b: the game has picks=EAX, stage=ECX, this stub the reverse; `stage + (int)picks + ..` changes nothing, the esc224 order (request, slot, stage, picks) scores SetupSingleRace 142 (was 122)
#endif
