// Harness driver for src/app/splitscreenstage.cpp (split-screen race task). The race-task stand-ins
// are shared with worldtime (splitscreenstage.standins.cpp includes them).
#include "core/inobject.h"
#include "core/maths.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "gamemodes/memorymanagerxbox.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")

CB3Game   g_game;
CAppState  g_app;
CB3HUDManager       g_hudManager;
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
unsigned int g_2dBatchCount;
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330

CB3TwoPlayerSplitScreenStage g_splitTask;             // g_game+0x2D5F8
CRaceStage *volatile g_task = &g_splitTask;
char *g_blocks[2];

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x1609C: mov eax,[ebp+0x2e1fc]; lea ecx,[ebp+0x2e18c]; call (result unused)
    LoadTextBank((CTextBank *)g_blocks[0], &g_textBank);
    LoadTextBank((CTextBank *)g_blocks[1], &g_textBank2);
    CRaceStage *t = g_task;
    t->Construct();
    if (t->Prepare())
        t->Update();
    t->Render();
    t->Release();
    t->Destruct();
}
