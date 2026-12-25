// Harness driver for src/app/worldtime.cpp (the race tasks). Stand-in callees are in
// worldtime.standins.cpp.
#include "core/maths.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
extern const float g_k396EB0 = 320.0f;
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"

// Globals owned by other TUs.
CB3Game   g_game;
CAppState  g_app;
CB3HUDManager       g_hudManager;
CRaceState g_raceState;
CCarMgr    g_carMgr;
bool  g_fe_5A3759;
bool  g_fe_5A375A;
float g_audioTime;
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
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
float g_5A3718;
struct CNetRaceCar { char pad[0x1A98]; void *ai; char pad1a9c[0x1AB0 - 0x1A9C]; };
CNetRaceCar g_netRaceCars[8];
void *volatile harness_escape_start[] = { g_menuFlowStorage, g_netRaceCars };
extern int g_localOwnerId;
extern int g_raceStartDelay;
bool  g_raceOver;
bool  g_hudHidden;
CgsID g_raceMusicId;
CPad *g_racePad;
char  g_raceLocalPlayer;
float g_raceStartTime, g_raceStartTime2;
bool  g_raceViewReset, g_raceViewFlag;
bool  g_race2E1ED, g_race2E1EE;
int   g_race2E1F0;
int   g_40E128;
int   g_735520;
CLapSource *g_735524;
char  g_modeA[0x74], g_modeB[0x74];
volatile float g_timeNow;
float g_timeStep;
float g_hudSafeBottom, g_hudSafeRight;
void *g_feCurrentScreen;
bool  g_noFrontEndReturn;
unsigned int g_2dBatchCount;
float g_invViewWidth;

CB3OnePlayerStage    g_raceTask;                // g_game+0x2D430
CB3OnlineStage g_netRaceTask;             // g_game+0x2D7C8
CTaskLink   *volatile g_task = &g_raceTask;
CTaskLink   *volatile g_task2 = &g_netRaceTask;

float g_f[4];
volatile bool g_b;
CPlayerCar *volatile g_car;

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x104BA5: movss xmm0,[eax+0x23dc]; call; test al,al
    if (IsNearZero(g_f[i]))
        g_b = true;
    // 0x18C62E: mov eax,[esi+0x27d0]; mov ecx,0x64b310; call
    g_car = g_carMgr.GetPlayerCar(i);
    CTaskLink *t = i ? g_task : g_task2;
    t->Reset();
    if (t->Start())
        t->Update();
    t->Render();
    t->Stop();
    if (t->IsFinished())
        g_b = true;
    g_f[1] = (float)t->GetLapCount();
    t->Slot7();
}
#pragma inline_depth()
