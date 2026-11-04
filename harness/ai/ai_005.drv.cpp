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
#include "common/xmmparam.h"
#include "common/leafclob.h"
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
// 0x1742F0: from=EAX, lane and to on the stack, ret 8, result XMM0 (as harness/ai/ai_014.drv.cpp).
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to)
{
    CONV_STACK(lane); CONV_STACK(to);
    g_s = from;
    XmmBusy4();
    g_s = (int)lane + to;
    return (float)g_s;
}
static CVec4 *volatile g_crVec;
// 0x16FB50: this=ESI, lane=EBX, seg=EDI, pos/a/b/c on the stack, ret 0x10.
int CB3AIAvoidanceMap::CalcRiskOfPosition(CAISegHolder *lane, unsigned short seg, const CVec4 *pos, float *a, float *b, float *c)
{
    // esc362: the game's opening (zero the three outs, test m_444, a lane query on lane/seg, then member
    // reads); this/lane/seg are read only in the game (never saved). The old sink form had 8 stack args.
    CONV_STACK(pos); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    *a = 0.0f;
    *b = 0.0f;
    *c = 0.0f;
    if (m_444 == 0.0f)
        return 0;
    float d = AILaneLength(seg, lane, seg);
    if (d < 0.5f)
        return 0;
    if (*(unsigned short *)((char *)m_racer + 0x18C8) != seg || *(CAISegHolder **)((char *)m_racer + 0x18C4) != lane)
        g_fp();
    CVec4 off;                                          // the game's 16-aligned frame (and esp, -16)
    off.x = pos->x + m_448;
    off.y = pos->y;
    off.z = pos->z;
    off.w = 0.0f;
    g_crVec = &off;
    g_fp();
    // esc366: lane read after the calls with pos re-read late (game shape): lane still on the stack, 0x16AAC0 450
    // unchanged; the game's caller loads lane INTO its own EBX (`mov ebx,[ebx+0x1d4]`), ours keeps EBX: caller-decided
    return g_s;
}
// 0x16FCD0: this=ECX, channel=EDX (kept), three stack args, ret 0xC.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *a, float *b, float *c)
{ ASM_OPAQUE();
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    *a = (float)m_a[channel];
    *b = (float)m_b[channel];
    *c = (float)m_c[channel];
    CLOB_XMM1(); CLOB_XMM2(); CLOB_XMM3(); CLOB_XMM4();   // esc418: the game's set is XMM0-4 (xmmclobber FEWER!)
}
typedef void (__fastcall CB3AIAvoidanceMap::*PFN_GetChannelRisk)(int, float *, float *, float *);
PIN_METHOD(CB3AIAvoidanceMap, GetChannelRisk, PFN_GetChannelRisk);
// 0x178AA0: this=ECX, hidden result slot in EAX.
CVec4Raw CAIPathState::GetDirection()
{
    // esc362: the game leaf (copy m_70 or m_10 by m_151); the old g_fp() form had this=ESI, result=EDI.
    return m_151 ? *(const CVec4Raw *)&m_70 : *(const CVec4Raw *)&m_10;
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
