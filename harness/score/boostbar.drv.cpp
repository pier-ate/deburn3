// Harness driver for src/score/boostbar.cpp: call sites shaped like the originals.
#include "core/inobject.h"
#include "score/boostbar.h"
#include "game/raceobj.h"
#include "core/rdataconst.h"
extern const float g_k3A7F34 = 10.0f;
#include "game/racers.h"

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C
CB3Game   g_game;                      // 0x004A71A0
void *volatile g_pins[] = { &g_frameTime, &g_game };
static void (*volatile g_fp)();
volatile int g_sink;

// 0x17310: this in EAX, ret AL.
bool CB3Game::IsShowingReplay() { g_sink = state; g_fp(); return g_sink != 0; }

// 0x1797F0 (ai_018): this in ECX, racer in EAX.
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
