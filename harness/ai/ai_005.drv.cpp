// Harness driver for src/ai/ai_005.cpp.
#include "ai/aiplanner.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
extern const float g_k38994C = 2.2369363f;  // 0x0038994C (rdataconst.h)
#include "ai/aibehaviour.h"
#include "ai/aicar.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "common/conv.h"
#include "common/pin.h"
#include "score/lapdistance.standins.h"

static void (*volatile g_fp)();
static volatile int g_s;
CRaceState g_raceState;
CRacerSlot g_racerSlots[8];
CRandom    g_aiRandom;
int  g_ai3F7290 = -1, g_ai3F72D8 = -1, g_ai3F72C0 = -1;
bool g_aiRandomSeeded;
void *volatile g_pins[] = { &g_aiRandom, &g_raceState };

// 0x175A10: this=ESI (used after calls to the end), ret AL.
bool CAIPlanner::Start175A10()
{
    g_fp();
    m_170 = 1;
    g_fp();
    m_1f3 = 1;
    return m_191;
}
// 0x16C3B0: this=ECX, ret AL.
bool CB3AIAvoidance::Prepare()
{
    g_s = 1 << (int)this;
    g_fp();
    return g_s != 0;
}
// 0x1788A0: this=EAX, out=ECX, ret XMM0.
float CAIPlannerPath::Direction(CVec4 *out)
{
    g_s = (int)this;
    out->x = 1.0f;
    g_fp();
    return (float)g_s;
}

CAITuning g_aiTuning;                                   // 0x0047A140
// 0x175B10: this on the stack, ret 4 (clobbers everything).
void CAIPlanner::UpdateTarget() { CONV_STACK_THIS(); g_fp(); m_1f3 = 1; g_fp(); }
// 0x16C450: this=EAX.
void CB3AIAvoidance::Update() { g_s = (int)this; g_fp(); }
// 0x16FB50: this=ESI, lane=EBX, seg=EDI, pos/a/b/c on the stack, ret 0x10.
int CB3AIAvoidanceMap::CalcRiskOfPosition(CAISegHolder *lane, unsigned short seg, const CVec4 *pos, float *a, float *b, float *c)
{
    CONV_STACK(pos); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_fp();
    g_s = (int)this;
    g_s = (int)lane;
    g_s = seg;
    *a = (float)(int)pos;
    *b = (float)g_s;
    g_fp();
    *c = (float)((int)this + (int)lane + seg);
    return g_s;
}
// 0x16FCD0: this=ECX, channel=EDX (kept), three stack args, ret 0xC.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *a, float *b, float *c)
{ ASM_OPAQUE();
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    *a = (float)m_a[channel];
    *b = (float)m_b[channel];
    *c = (float)m_c[channel];
}
typedef void (__fastcall CB3AIAvoidanceMap::*PFN_GetChannelRisk)(int, float *, float *, float *);
PIN_METHOD(CB3AIAvoidanceMap, GetChannelRisk, PFN_GetChannelRisk);
// 0x178AA0: this=ECX, hidden result slot in EAX.
CVec4Raw CAIPathState::GetDirection()
{
    CVec4Raw r;
    g_s = (int)this;
    g_fp();
    r.x = (float)g_s; r.y = m_10.y; r.z = m_70.z; r.w = 0.0f;
    return r;
}

struct CAIDriverX { char pad[0x1A00]; CAIPlanner planner; };

extern "C" __declspec(dllexport) void HarnessEntry(CAIDriverX *d, int k)
{
    AIResetShared();                                    // 0x170645
    if (!d->planner.InitSteering())                     // 0x1719EB: eax = planner
        return;
    if (k == 1) d->planner.CruiseSteering();
    if (k == 2) d->planner.TargetSteering();
    if (k == 3) d->planner.UpdateAheadOfPlayer();
    if (k == 4) d->planner.UpdateAttack();
    if (k == 5) d->planner.UpdateSteering(false);       // 0x171A26: push 0; push esi
}
