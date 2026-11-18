// Harness driver for src/ai/ai_004.cpp: call sites shaped like the originals.
#include "ai/aibehaviour.h"
#include "ai/aituning.h"
#include "game/racers.h"

extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A2D50 = 2.5f;    // 0x003A2D50
extern const float g_k3A69BC = 0.05f;   // 0x003A69BC
float      g_worldTime;                // 0x0060EA20
float      g_frameTime;                 // 0x0060EA1C
CAITuning  g_aiTuning;                  // 0x0047A140
CRandom    g_aiRandom;                  // 0x0047A138
CRaceState g_raceState;                 // 0x0073A184
extern const unsigned g_flashPatterns[16] = { 0x1D4E8E27 };
int        g_nextFlashPattern;          // 0x004A1E24
void *volatile g_pins[] = { &g_worldTime, &g_frameTime, &g_raceState };

static void (*volatile g_fp)();
volatile int g_sink;
volatile float g_fsink;

// 0x48760 (render/C_vt_003AB368.cpp): this in EAX, result on x87.
extern inline __declspec(noinline) float CRandom::Float()   // w24a: the real leaf body
{
    return (float)Int() * kRandScale;
}

// 0x16A7D0 (ai_003): this in EAX.
void CAIBehaviour::UpdateGaps()
{
    g_sink = (int)m_target;
    g_fp();
}

// 0x198959: lea esi,[edx+0x1b70]; mov eax,1; call   0x169582: mov eax,esi; call
// 0x16966d: call (this in ESI)
extern "C" __declspec(dllexport) void HarnessEntry(char *ai, CAIBehaviour *b, int op)
{
    if (op == 0) {
        ((CAIBehaviour *)(ai + 0x1b70))->StartFlash(1);
        return;
    }
    b->UpdateFlash();
    if (b->m_state == 2 && b->TryAttack())
        g_sink = 1;
    g_sink = b->m_state;
}
