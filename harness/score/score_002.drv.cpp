// Harness driver for src/score/score_002.cpp: call sites shaped like the originals.
#include "score/boostbar.h"
#include "vehicle/carentity.h"
#include "game/racers.h"
#include "race/playerflow.h"

volatile int g_sink;

// Stand-ins for globals owned by other TUs.
float g_minBoostTime = 1.0f;            // 0x003F72DC
float g_minBoostRecoveryTime = 0.5f;    // 0x003F72E0
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };
float g_boostEarningMult[4] = { 1.0f, 1.5f, 2.5f, 3.0f };
float g_boostRate[4] = { 36.0f };
CPlayerFlow g_playerFlows[2];
static void (*volatile g_fp)();
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CPlayerFlow::Shutdown() { g_fp(); }   // 0x167BE0 (added to playerflow.h by W4A)
void CPlayerFlow::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }   // 0x15560 (game/gameobj.cpp)
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_sink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_sink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_sink = b * 3; g_fp(); }

// 0x118114: mov eax,[ebp+0x1580]; lea esi,[eax+0x119c]; mov eax,ebp; call
// 0x105a7d: lea esi,[edx+0x119c]; mov eax,edi; call  (result unused at both)
extern "C" __declspec(dllexport) void HarnessEntry(CCarEntity *car, CRacer *racer)
{
    if (!racer->progress.boostBar.m_boosting)
        racer->progress.boostBar.TryStart(car);
    g_sink = 1;
}
