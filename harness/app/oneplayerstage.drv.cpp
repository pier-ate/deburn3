// Harness driver for src/app/oneplayerstage.cpp (the race tasks). Stand-in callees are in
// oneplayerstage.standins.cpp.
#include "core/inobject.h"
#include "core/maths.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
extern const float g_k396EB0 = 320.0f;
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "hud/racestate.h"              // g_carMgr
#include "gamemodes/memorymanagerxbox.h"

// Globals owned by other TUs.
extern "C" char g_saveGameStorage[4];                     // 0x00420C88 (q31x: g_slotData in oneplayerstage.cpp points to it)
char g_saveGameStorage[4];
#pragma comment(linker, "/alternatename:?g_saveGame@@3VCSaveGame@@A=_g_saveGameStorage")
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (p8x)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CB3Game   g_game;
CAppState  g_app;
CB3HUDManager       g_hudManager;
// g_netSession (CLobbyClient inside has virtuals) and g_buddyClient as raw storage.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
void *volatile harness_escape_net[] = { g_netSessionStorage, g_buddyClientStorage };
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
struct CNetRaceCar { char pad[0x1A98]; void *m_player; char pad1a9c[0x1AB0 - 0x1A9C]; };
#define g_netRaceCars IN_OBJECT(g_world, 0x13bdc0, CNetRaceCar (*)[8])  // 0x0074A7C0
void *volatile harness_escape_start[] = { g_menuFlowStorage, g_netRaceCars };
float g_hudSafeBottom, g_hudSafeRight;
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
unsigned int g_2dBatchCount;

CB3OnePlayerStage    g_raceTask;                // g_game+0x2D430
CB3OnlineStage g_netRaceTask;             // g_game+0x2D7C8
CRaceStage   *volatile g_task = &g_raceTask;
CRaceStage   *volatile g_task2 = &g_netRaceTask;

float g_f[4];
volatile bool g_b;
CVehicle *volatile g_car;

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x104BA5: movss xmm0,[eax+0x23dc]; call; test al,al
    if (IsNearZero(g_f[i]))
        g_b = true;
    // 0x18C62E: mov eax,[esi+0x27d0]; mov ecx,0x64b310; call
    g_car = g_carMgr.GetPlayerCar(i);
    CRaceStage *t = i ? g_task : g_task2;
    t->Construct();
    if (t->Prepare())
        t->Update();
    t->Render();
    t->Release();
    if (t->StartReplay())
        g_b = true;
    g_f[1] = (float)t->GetNumLaps();
    t->Destruct();
}
#pragma inline_depth()
