// Harness driver for src/ai/ai_003.cpp: call sites shaped like the originals.
#include "ai/aigaps.h"
#include "ai/aituning.h"
#include "audio/sound3d.h"
#include "debug/entitymgr.h"
#include "common/conv.h"
#include "common/pin.h"

CRaceState g_raceState;                 // 0x0073A184

float          g_worldTime;             // 0x0060EA20
CAITuning      g_aiTuning;              // 0x0047A140
CRacerSlotRec  g_slotCars[6];           // 0x0064B380

// 0x194380 LapDistance stand-in: this=ECX preserved, result XMM0 (busy ECX at entry pins this=ECX).
volatile float g_lapScale;
volatile int g_lapSink;
float CRaceProgress::LapDistance()
{
    g_lapSink <<= (int)this;
    return g_lapScale;
}

static void (*volatile g_fp)();
volatile int g_sink;
volatile float g_fsink;

// 0x1716D0: a in EAX, b in ECX, result XMM0.
float CarGapOther(const CCarEntity *a, const CCarEntity *b)
{
    g_sink = (int)a;
    g_sink = (int)b;
    g_fp();
    return g_fsink;
}

// 0x16A620: this in ESI, result AL (0x169D70 is the real function in src/ai/ai_003.cpp).
bool AIBehaviour_Check16A620(CAIBehaviour *b)
{
    g_fp();
    g_fsink = b->m_38;
    g_fsink = b->m_3c;
    return g_sink != 1;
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
        b->m_20 = AIBehaviour_CanOvertake(0, b);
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
PIN_FUNC(AIBehaviour_CanOvertake);

// 0x169b04: call; test al,al; je (this=ESI).
extern "C" __declspec(dllexport) void HarnessEntry2(CAIBehaviour *b)
{
    if (AIBehaviour_AimAtTarget(b))
        g_sink = 2;
}
