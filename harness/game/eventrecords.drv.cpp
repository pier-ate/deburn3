// Harness driver for src/game/eventrecords.cpp.
#include "game/eventrequest.h"
#include "game/raceobj.h"
#include "frontend/menuflow.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

CEventRequest g_eventRequest;
CCarSlots     g_carSlots;
SEventList   *g_eventList;
CRaceSetup    g_tracker;
CRaceSetup    g_setups[5];
int  g_735540, g_73553C;
bool g_73554B, g_752D32;
char g_raceSetupPlayer;
// The game takes these globals' addresses elsewhere (store order in Start).
void *volatile g_addrs[] = { &g_735540, &g_73553C, &g_73554B, &g_752D32 };
int  g_netCars[8];
int  g_netNumPlayers;
struct CFrontEndRequest { int m_data[0x34]; };
CFrontEndRequest g_frontEndRequest;

// 0x62DE0: this and everything on the stack, ret 0x14.
void CCarSlots::Set(int index, SCarId car, int colour)
{
    CONV_STACK_THIS();
    CONV_STACK(index);
    CONV_STACK(car);
    CONV_STACK(colour);
    g_fp();
    g_sink = index + car.lo + colour;
}

// 0x61B20 (request=EAX, a leaf).
void ResetFrontEndRequest(CFrontEndRequest *request)
{
    request->m_data[0x31] = 3;
    request->m_data[0] = 0;
}

// The handlers: 0x5F0A0 (request=EBX, player on the stack, ret 4) and four with request=EAX.
volatile int g_s1, g_s2;
CRaceSetup *__stdcall SetupSingleRace(CEventRequest *request, int player)
{
    CONV_STACK(player);
    int a = g_s1;
    int b = g_s2;
    g_fp();
    g_setups[0].m_id = request->m_mode + a;
    g_setups[0].m_08 = request->m_numCars + player + b;
    g_setups[0].m_0C = a + b;
    return &g_setups[0];
}
CRaceSetup *SetupMultiRace(CEventRequest *request)
{
    g_sink = request->m_mode;
    g_fp();
    return &g_setups[1];
}
CRaceSetup *SetupTeamRace(CEventRequest *request)
{
    g_sink = request->m_numCars;
    g_fp();
    return &g_setups[2];
}
CRaceSetup *SetupTeamCrash(CEventRequest *request)
{
    g_sink = request->m_used;
    g_fp();
    return &g_setups[3];
}
CRaceSetup *SetupOnlineRace(CEventRequest *request)
{
    g_sink = request->m_state;
    g_fp();
    return &g_setups[4];
}

CRaceObj g_race;
SEventKey g_key;
SEventEntry *volatile g_found;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_eventRequest.Start();                 // 0x2816b: mov eax,0x463af0
    if (IsTeamEvent())                      // 0x66b4d
        g_sink = 1;
    g_found = FindEvent(&g_key);            // 0x66de1 (key=ESI)
}
