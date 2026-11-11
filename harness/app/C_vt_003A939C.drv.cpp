// Harness driver for src/app/C_vt_003A939C.cpp (split-screen race task). The race-task stand-ins
// are shared with worldtime (C_vt_003A939C.standins.cpp includes them).
#include "core/maths.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")

CB3Game   g_game;
CAppState  g_app;
CB3HUDManager       g_hudManager;
CRaceState g_raceState;
bool  g_fe_5A3759;
int   g_localOwnerId;
int   g_raceStartDelay;
bool  g_raceOver;
bool  g_hudHidden;
CgsID g_raceMusicId;
CPad *g_racePad, *g_racePad2;
char  g_raceLocalPlayer, g_raceLocalPlayer2;
float g_raceStartTime, g_raceStartTime2;
bool  g_raceViewReset, g_raceViewFlag;
bool  g_race2E1ED, g_race2E1EE;
int   g_race2E1F0;
int   g_40E128;
volatile float g_timeNow;
float g_audioTime; // 0x004AE200
float g_timeStep;
void *g_feCurrentScreen;
bool  g_noFrontEndReturn;
unsigned int g_2dBatchCount;
float g_invViewWidth, g_invViewWidth2;
CTextBank *g_textBank, *g_textBank2;

CB3TwoPlayerSplitScreenStage g_splitTask;             // g_game+0x2D5F8
CTaskLink *volatile g_task = &g_splitTask;
char *g_blocks[2];

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x1609C: mov eax,[ebp+0x2e1fc]; lea ecx,[ebp+0x2e18c]; call (result unused)
    LoadTextBank((CTextBank *)g_blocks[0], &g_textBank);
    LoadTextBank((CTextBank *)g_blocks[1], &g_textBank2);
    CTaskLink *t = g_task;
    t->Reset();
    if (t->Start())
        t->Update();
    t->Render();
    t->Stop();
    t->Slot7();
}
