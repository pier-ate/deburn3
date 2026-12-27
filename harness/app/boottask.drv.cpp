// Harness driver for src/app/boottask.cpp: the boot task's Reset/Stop through its vtable (the
// task base pointer) and the online pad reads.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// (esc525: the game's inline budget; without it LTCG expands Render's `vector constructor iterator` call 0x135FA.)
#include "game/input.h"
#include "core/rdataconst.h"
#include "gamemodes/memorytable.h"
extern const float g_k3A7950 = 20.0f;
#include "app/boottask.h"
#include "frontend/online/lobbypage.h"
#include "debug/entitymgr.h"
#include "common/pin.h"

__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
volatile int g_sink;
volatile float g_fsink;

CCarViewer g_bootTask;
CStageBase *volatile g_task = &g_bootTask;

// Stand-ins for the other slots (their bodies are elsewhere in the original).
void CChildGroup::Init() { g_sink = 0; }
void CChildGroup::Deactivate() { g_sink = 1; }
bool CChildGroup::Activate() { g_sink = 2; return g_sink != 0; }
void CChildGroup::Stop() { g_sink = 3; }
void CChildGroup::Notify(float dt) { g_sink = (int)dt; }
void CChildGroup::SetChildren(SGroupChild *, int count) { g_sink = count; }
bool CTaskLink::IsFinished() { return false; }
int CTaskLink::GetLapCount() { return 0; }
// 0x17450: this=ECX.
static void (*volatile g_fp)();
bool CTaskLink::Start()                 // the base's own virtual slot 1 (esc681): no pin needed
{
    g_fp();
    g_sink = reset;
    g_fp();
    return g_sink + (int)mode != 0;
}

extern int g_bootKeepView;                     // 0x004A1C70
struct SBootFadeA { char pad[0x40]; struct SBootFadeSrc *src; };
struct SBootFadeB { char pad[0xF60]; float out[8]; };
// g_bootKeepView not escaped: the game hoists its load above the m_step store in Start 0x12790 (esc33)
void *volatile harness_escape[] = { &g_bootTask, &g_memoryManager.mode, &g_raceViewReset, &g_raceViewFlag, &g_frameTime,
                                    &g_onlineActivePlayer };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    CStageBase *t = g_task;
    t->Reset();
    g_sink = t->Start();
    t->Stop();
    t->Update();                // slot 2 (virtual only)
    t->Render();                // slot 3 (virtual only)
    g_bootTask.UpdateMovingParts((SBootFadeA *)g_task, (SBootFadeB *)g_task);
    // 0x12fa5, 0x12fe1, 0x13035, 0x13051, 0x12937: results used as booleans
    g_fsink = OnlinePadValue26();
    if (OnlinePadAxis19Active())
        g_sink = 1;
    if (OnlinePadAxis20Active())
        g_sink = 2;
    if (OnlinePadAxis21Active())
        g_sink = 3;
    if (OnlinePadAxis0Active())
        g_sink = 4;
    if (OnlinePadAxis16Active())
        g_sink = 5;
    if (OnlinePadAxis18Active())
        g_sink = 6;
    if (OnlinePadAxis17Active())
        g_sink = 7;
    if (OnlinePadAxis14Latch((char *)g_task))
        g_sink = 8;
    if (OnlinePadAxis1Latch((char *)g_task))
        g_sink = 9;
    if (OnlinePadAxis15Latch((char *)g_task))
        g_sink = 10;
    if (OnlinePadAxis12Latch((char *)g_task))
        g_sink = 11;
    g_fsink = OnlinePadClamped24();
    g_fsink = OnlinePadClamped25();
}
