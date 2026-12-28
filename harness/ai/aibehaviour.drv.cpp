// Harness driver for src/ai/aibehaviour.cpp: call sites shaped like the originals.
#include "core/consts/randomconsts.h"
#include "ai/aigaps.h"
extern const float g_k38994C = 2.2369363f;  // 0x0038994C (rdataconst.h)
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
// g_k3A7950 (20.0f), which AIBehaviour_SimilarProgress loads by address: aibehaviour.consts.nogl.cpp.
#include "ai/aituning.h"
#include "audio/sound3d.h"
#include "world/entitymgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "ai/aibehaviour.h"
#include "game/racers.h"


CAITuning      g_aiTuning;              // 0x0047A140
#include "core/vec4init.h"
CVec4F         g_vecUp(0.0f, 1.0f, 0.0f, 0.0f);               // 0x0040A8C0

// 0x194380 LapDistance: the real body (src/score/score.cpp), so callers see its clobbers (EAX, EDX, XMM0-3).
float CRaceProgress::LapDistance()
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (split)
        start = sp[split - 1].distance;
    float seg = sp[split].distance - start;
    if (g_raceState.pointToPoint)
        return splitFrac * seg + start;
    return RaceLength(*(int *)((char *)this + 0x350) + 1) + (splitFrac * seg + start);
}

static void (*volatile g_fp)();
volatile int g_sink;
volatile float g_fsink;

// 0x1716D0: a in EAX, b in ECX, result XMM0.
float CarGapOther(const CRacer *a, const CRacer *b)
{
    g_sink = (int)a;
    g_sink = (int)b;
    g_fp();
    return g_fsink;
}

// 0x169ba5: mov eax,esi; call.  0x169ae2: mov edx,esi; call; mov [esi+0x20],al
// 0x1696b7: mov eax,esi; call; test al,al
extern "C" __declspec(dllexport) void HarnessEntry(CAIBehaviour *b, int op)
{
    if (op == 0) {
        AIBehaviour_End(b);
        return;
    }
    if (op == 1) {
        b->m_aimAtTarget = AIBehaviour_CanAimAtTarget(0, b);
        return;
    }
    if (AIBehaviour_SimilarProgress(b))
        g_sink = 1;
    b->UpdateGaps();
    g_sink = b->m_state;
    if (op == 3) {
        g_sink = b->m_state;
        b->UpdateGaps();
    }
    if (op == 4)
        b->UpdateGaps();
}
// esc271: not pinned. The game's callers leave ECX unset (LTCG dropped the dead `unused` argument);
// a pin forced every caller to load a dummy into ECX (0x16A0A0 and 0x16A4E0 MATCH unpinned).

// 0x169b04: call; test al,al; je (this=ESI).
extern "C" __declspec(dllexport) void HarnessEntry2(CAIBehaviour *b)
{
    if (AIBehaviour_AimAtTarget(b))
        g_sink = 2;
}

// 0x169649: mov edi,esi; mov [esi+0x20],0; call; test al,al.  0x1699bf: call (this=ESI, void).
// 0x1696ac: call 0x16a0a0; test al,al (this=ESI).
extern "C" __declspec(dllexport) void HarnessEntry3(CAIBehaviour *b, int op)
{
    if (op == 0) {
        b->m_aimAtTarget = false;
        if (AIBehaviour_PickTarget(b))
            g_sink = 3;
    } else if (AIBehaviour_StartPass(b)) {
        g_sink = 4;
    }
}

// 0x17607e: mov eax,[ebp+8]; add eax,0x170; call (this=EAX).
extern "C" __declspec(dllexport) void HarnessEntry5(CAIBehaviour *b) { b->Update(); }
// g_worldTime sits in the entity manager object (0x60EA20): the game reloads it after every call.
void *volatile harness_escape_wt[] = { &g_worldTime, &g_aiTuning };

// ---- the driver of ai_004.cpp before the merge (tools/filemerge.py) ----
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69BC = 0.05f;   // 0x003A69BC
CRandom    g_aiRandom;                  // 0x0047A138
extern const unsigned g_flashPatterns[16];
extern int g_nextFlashPattern;          // 0x004A1E24
void *volatile g_pins[] = { &g_worldTime, &g_frameTime, &g_raceState };

// 0x48760 (render/hudboostbar.cpp): this in EAX, result on x87.
extern inline __declspec(noinline) float CRandom::Float()   // w24a: the real leaf body
{
    return (float)Int() * krRandomIntToUnit;
}

// 0x198959: lea esi,[edx+0x1b70]; mov eax,1; call   0x169582: mov eax,esi; call
// 0x16966d: call (this in ESI)
extern "C" __declspec(dllexport) void HarnessEntry_ai_004(char *ai, CAIBehaviour *b, int op)
{
    if (op == 0) {
        ((CAIBehaviour *)(ai + 0x1b70))->StartHornSignal(1);
        return;
    }
    b->UpdateHornSignal();
    if (b->m_state == 2 && b->TryAttack())
        g_sink = 1;
    g_sink = b->m_state;
}
