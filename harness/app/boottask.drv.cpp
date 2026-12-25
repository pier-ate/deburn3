// Harness driver for src/app/boottask.cpp: the boot task's Reset/Stop through its vtable (the
// task base pointer) and the online pad reads.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// (esc525: the game's inline budget; without it LTCG expands Render's `vector constructor iterator` call 0x135FA.)
#include "game/input.h"
#include "core/rdataconst.h"
extern const float g_k3A7950 = 20.0f;
#include "app/boottask.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "debug/entitymgr.h"
#include "common/pin.h"

COnlinePlayerInput g_onlinePlayers[4];  // 0x004AE724
signed char g_onlineActivePlayer;       // 0x004AED45
volatile float g_timeNow;               // 0x004AE200
int g_raceStartDelay;                   // 0x003FA648
volatile int g_sink;
volatile float g_fsink;

CBootTask g_bootTask;
CTaskLink *volatile g_task = &g_bootTask;

// Stand-ins for the other slots (their bodies are elsewhere in the original).
void CBootSub::Slot0() { g_sink = 0; }
void CBootSub::Slot1() { g_sink = 1; }
bool CBootSub::Slot2() { g_sink = 2; return g_sink != 0; }
void CBootSub::Slot3() { g_sink = 3; }
void CBootSub::Slot4(float dt) { g_sink = (int)dt; }
void CBootTask::Slot7() {}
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

int g_localOwnerId;                     // 0x003FA644
extern int g_bootKeepView;                     // 0x004A1C70
bool g_raceViewReset;                   // 0x004CFAF0
bool g_raceViewFlag;                    // 0x004CFB14
float g_frameTime;                      // 0x0060EA1C
struct SBootFadeA { char pad[0x40]; struct SBootFadeSrc *src; };
struct SBootFadeB { char pad[0xF60]; float out[8]; };
// g_bootKeepView not escaped: the game hoists its load above the m_step store in Start 0x12790 (esc33)
void *volatile harness_escape[] = { &g_bootTask, &g_localOwnerId, &g_raceViewReset, &g_raceViewFlag, &g_frameTime,
                                    &g_onlineActivePlayer };

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    CTaskLink *t = g_task;
    t->Reset();
    g_sink = t->Start();
    t->Stop();
    t->Update();                // slot 2 (virtual only)
    t->Render();                // slot 3 (virtual only)
    g_bootTask.UpdateFade((SBootFadeA *)g_task, (SBootFadeB *)g_task);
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
