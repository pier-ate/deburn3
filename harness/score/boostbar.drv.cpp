// Harness driver for src/score/boostbar.cpp: call sites shaped like the originals.
#include "core/inobject.h"
#include "score/boostbar.h"
#include "game/raceobj.h"
#include "core/rdataconst.h"
extern const float g_k3A7F34 = 10.0f;
#include "game/racers.h"
#include "vehicle/carentity.h"
#include "race/playerflow.h"

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C
CB3Game   g_game;                      // 0x004A71A0
void *volatile g_pins[] = { &g_frameTime, &g_game };
static void (*volatile g_fp)();
volatile int g_sink;

// 0x17310: this in EAX, ret AL.
bool CB3Game::IsShowingReplay() { g_sink = state; g_fp(); return g_sink != 0; }

// 0x1797F0 (score/boostfx): this in ECX, racer in EAX.
void CBoostBar::UpdateEffects(CRacer *racer)
{
    g_sink = (int)racer;
    g_sink = (int)this << 1;
    g_fp();
}

void RegisterBoostBarTuning();
void UnregisterBoostBarTuning();

// esc159: the game calls Update from two sites (0x193698, 0x193E3D); a second distinct call keeps LTCG
// from specialising the one-site callee (esc156).
static __declspec(noinline) void UpdateSecondSite(CRaceProgress *p, CRacer *r)
{
    g_sink = 3;
    p->boostBar.Update(r);
}

// 0x192ec8: lea esi,[edi+0xcc]; call (Reset)   0x193698: mov eax,[edi+0xc8]; lea ecx,[edi+0xcc]; call
extern "C" __declspec(dllexport) void HarnessEntry(int op, CRaceProgress *p, CRacer *r)
{
    if (op == 0) {
        RegisterBoostBarTuning();
        g_sink = 1;
        UnregisterBoostBarTuning();
        return;
    }
    if (op == 1) {
        p->boostBar.Reset();
        g_sink = 2;
        return;
    }
    if (op == 2) {
        UpdateSecondSite(p, r);
        return;
    }
    p->boostBar.Update(r);
}

// ---- the driver of score_002.cpp until q2x (tools/filemerge.py) ----
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CB3PlayerCameraManager::Shutdown() { g_fp(); }   // 0x167BE0 (added to playerflow.h by W4A)
void CB3PlayerCameraManager::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }   // 0x15560 (game/gameobj.cpp)
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_sink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_sink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_sink = b * 3; g_fp(); }

// 0x118114: mov eax,[ebp+0x1580]; lea esi,[eax+0x119c]; mov eax,ebp; call
// 0x105a7d: lea esi,[edx+0x119c]; mov eax,edi; call  (result unused at both)
extern "C" __declspec(dllexport) void HarnessEntry_score_002(CCarEntity *car, CRacer *racer)
{
    if (!racer->progress.boostBar.m_boosting)
        racer->progress.boostBar.TryStart(car);
    g_sink = 1;
}

// ---- the driver of score_001.cpp until q2x (tools/filemerge.py) ----
// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL): the real body's shape (virtual calls).
class CReplayRules
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual int  S36();
    virtual int  S37();
};

struct CBoostCaller
{
    char       pad[0x119C];
    CBoostBar  bar;                     // +0x119C
};

// 0x29e7e: lea esi,[edi+0x119c]; push [edi+0x11d0]; call  (fill the bar)
// 0x1946d9 etc: push value; call
extern "C" __declspec(dllexport) void HarnessEntry_score_001(CBoostCaller *r, float v)
{
    r->bar.m_full = true;
    r->bar.Add(r->bar.m_size);
    r->bar.Add(v);
}
