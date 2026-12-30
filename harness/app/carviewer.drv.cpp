// Harness driver for src/app/carviewer.cpp: the car viewer's Construct/Release through its vtable (the
// task base pointer) and the online pad reads.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// (esc525: the game's inline budget; without it LTCG expands Render's `vector constructor iterator` call 0x135FA.)
#include "game/input.h"
#include "core/rdataconst.h"
#include "gamemodes/memorymanagerxbox.h"
extern const float g_k3A7950 = 20.0f;
#include "app/carviewer.h"
#include "frontend/online/lobbypage.h"
#include "world/entitymgr.h"
#include "common/pin.h"

__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
volatile int g_sink;
volatile float g_fsink;

CCarViewer g_bootTask;
CStageBase *volatile g_task = &g_bootTask;

// Stand-ins for the other slots (their bodies are elsewhere in the original).
void CGtCamera::Construct() { g_sink = 0; }
void CGtCamera::Destruct() { g_sink = 1; }
bool CGtCamera::Prepare() { g_sink = 2; return g_sink != 0; }
void CGtCamera::Release() { g_sink = 3; }
void CGtCamera::Update(float dt) { g_sink = (int)dt; }
void CGtCamera::SetBehaviours(CGtCameraBehaviourDef *, int count) { g_sink = count; }
// 0x17450: this=ECX.
static void (*volatile g_fp)();
bool CStageBase::Prepare()                // the base's own virtual slot 1 (esc681): no pin needed
{
    g_fp();
    g_sink = reset;
    g_fp();
    return g_sink + (int)mode != 0;
}

extern int g_viewerKeepView;                     // 0x004A1C70
// g_viewerKeepView not escaped: the game hoists its load above the m_step store in Prepare 0x12790 (esc33)
void *volatile harness_escape[] = { &g_bootTask, &g_memoryManager.mode, &g_player1Active, &g_player2Active, &g_frameTime,
                                    &g_padOfPlayer1 };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    CStageBase *t = g_task;
    t->Construct();
    g_sink = t->Prepare();
    t->Release();
    t->Update();                // slot 2 (virtual only)
    t->Render();                // slot 3 (virtual only)
    g_bootTask.UpdateMovingParts((SCarDefinition *)g_task, (SCarDamage *)g_task);
    // 0x12fa5, 0x12fe1, 0x13035, 0x13051, 0x12937: results used as booleans
    g_fsink = ViewerPadRightStickX();
    if (ViewerPadYHeld())
        g_sink = 1;
    if (ViewerPadBlackHeld())
        g_sink = 2;
    if (ViewerPadWhiteHeld())
        g_sink = 3;
    if (ViewerPadUpHeld())
        g_sink = 4;
    if (ViewerPadAHeld())
        g_sink = 5;
    if (ViewerPadXHeld())
        g_sink = 6;
    if (ViewerPadBHeld())
        g_sink = 7;
    if (ViewerPadLeftThumbPressed((char *)g_task))
        g_sink = 8;
    if (ViewerPadDownPressed((char *)g_task))
        g_sink = 9;
    if (ViewerPadRightThumbPressed((char *)g_task))
        g_sink = 10;
    if (ViewerPadStartPressed((char *)g_task))
        g_sink = 11;
    g_fsink = ViewerPadLeftStickX();
    g_fsink = ViewerPadLeftStickY();
}
