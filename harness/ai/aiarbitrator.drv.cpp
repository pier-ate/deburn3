// Harness driver for src/ai/aiarbitrator.cpp.
#include "ai/aiplanner.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
extern const float g_k38994C = 2.2369363f;  // 0x0038994C (rdataconst.h)
#include "ai/aibehaviour.h"
#include "ai/cargap.h"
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
#include "core/maths.h"

static void (*volatile g_fp)();
static volatile int g_s;
CRandom    g_aiRandom;
int g_aiTargetMonitorId = -1;  int g_aiAvoidanceMonitorId = -1;  extern int g_aiArbitratorMonitorId;
extern bool g_aiRandomSeeded;
void *volatile g_pins[] = { &g_aiRandom, &g_raceState };

// 0x175A10: this=ESI (used after calls to the end), ret AL.
bool CAIPlanner::Prepare()
{
    g_fp();
    m_behaviourState = 1;
    g_fp();
    m_wideApex = 1;
    return m_attacking;
}
// 0x16C3B0: this=ECX, ret AL.
bool CB3AIAvoidance::Prepare()
{
    g_s = 1 << (int)this;
    g_fp();
    return g_s != 0;
}
// 0x1788A0: this=EAX, out=ECX, ret XMM0.
float CAISplineBlock::Direction(CVec4 *out)
{
    g_s = (int)this;
    out->x = 1.0f;
    g_fp();
    return (float)g_s;
}

CAITuning g_aiTuning;                                   // 0x0047A140
// 0x175B10: this on the stack, ret 4 (clobbers everything).
void CAIPlanner::UpdateTarget() { CONV_STACK_THIS(); g_fp(); m_wideApex = 1; g_fp(); }
// 0x16C450: this=EAX.
void CB3AIAvoidance::Update() { g_s = (int)this; g_fp(); }
// 0x1742F0: from=EAX, lane and to on the stack, ret 8, result XMM0 (as harness/ai/aiavoidance.drv.cpp).
float __stdcall AILaneTotalWidth(unsigned short from, CRoadSeg *lane, unsigned short to)
{
    CONV_STACK(lane); CONV_STACK(to);
    g_s = from;
    XmmBusy4();
    g_s = (int)lane + to;
    return (float)g_s;
}
static int g_sh;
// 0x175390: seg=EAX, lane=ECX, two stack args, ret 8 (as harness/ai/aiavoidance.drv.cpp).
void __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out)
{
    CONV_STACK(side); CONV_STACK(out);
    g_s = seg;
    g_s = 1 << (int)lane;
    XmmBusy4();
    g_s = g_s << g_sh;
    out->x = (float)side;
}
// 0x174880: lane=ECX, two stack args, ret 8 (as harness/ai/aiavoidance.drv.cpp).
void __stdcall AILaneRight(CRoadSeg *lane, unsigned short seg, CVec4 *out)
{
    CONV_STACK(seg); CONV_STACK(out);
    g_s = 1 << (int)lane;
    XmmBusy4();
    out->x = (float)seg;
}
float g_aiRiskScale;                    // defined by src/ai/aiavoidance.cpp in the full link
// 0x16FB50: this=ESI, lane=EBX, seg=EDI, pos/a/b/c on the stack, ret 0x10.
// esc502: the real body (src/ai/aiavoidance.cpp, MATCH there). Every hand-made stand-in (esc362/esc366, and the
// esc502 mini build/agent_esc502/mr.cpp under plain, aligned and inline-wrapped callers, with or without its
// CVec4) took lane on the stack: the cause was the stand-in body, not the caller's aligned context.
int CB3AIAvoidanceMap::CalcRiskOfPosition(CRoadSeg *lane, unsigned short seg, const CVec4 *pos,
                                          float *a, float *b, float *c)
{
    *a = 0.0f;
    *b = 0.0f;
    *c = 0.0f;
    if (m_roadWidth == 0.0f)
        return 0;
    float here = AILaneTotalWidth(seg, lane, seg);
    if (Abs(here) <= 1.5258789e-05f)
        return 0;
    float len = (seg != m_racer->progress.roadNode || lane != m_racer->progress.roadSegment)
                    ? AILaneTotalWidth(m_racer->progress.roadNode, m_racer->progress.roadSegment, m_racer->progress.roadNode)
                    : here;
    CVec4 p;
    AILanePoint((CAISegHolder *)lane, seg, 1, &p);
    CVec4 dir;
    AILaneRight(lane, seg, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float d = Vec4Sub(*pos, p).Dot(dir);
    float v = (d / here - (m_roadWidth - m_carFromRight) / m_roadWidth) * len;
    v *= g_aiRiskScale;
    int iv = (int)(-v - -128.0f);
    iv = Max(iv, 0);
    int idx = Min(iv, 255);
    GetChannelRisk(idx, a, b, c);
    return m_obstacleKind[idx];
}
// 0x16FCD0: this=ECX, channel=EDX (kept), three stack args, ret 0xC.
// w50a: the real body (src/ai/aiavoidance.cpp), as CalcRiskOfPosition's callee.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *a, float *b, float *c)
{
    const float k = 8.0f / 255.0f;
    *a = *b = *c = 0.0f;
    if (m_roadWidth == 0.0f)
        return;
    unsigned char width = m_carChannels;
    float v;
    if (channel < 0x80) {
        if (width != 0) {
            for (int i = 0; i < m_carChannels; i++) {
                v = 8.0f - m_freeSpace[channel + i] * k;
                if (m_obstacleKind[channel + i] == 7)
                    v = 0.0f;
                *a = *a + v;
                *c = MaxF(*c, v);
            }
            *a = *a / (float)m_carChannels;
        } else {
            *a = 8.0f - m_freeSpace[channel] * k;
        }
        int j = m_carLowChannel;
        for (; j >= channel; j--) {
            float f = m_freeSpace[j] * k;
            if (f < 2.0f && m_obstacleKind[j + channel] != 7)
                *b = (8.0f - f) + *b;
        }
    } else {
        if (width != 0) {
            for (int i = 0; i < m_carChannels; i++) {
                v = 8.0f - m_freeSpace[channel - i] * k;
                if (m_obstacleKind[channel - i] == 7)
                    v = 0.0f;
                *a = *a + v;
                *c = MaxF(*c, v);
            }
            *a = *a / (float)m_carChannels;
        } else {
            *a = 8.0f - m_freeSpace[channel] * k;
        }
        int j = m_carHighChannel;
        for (; j <= channel; j++) {
            float f = m_freeSpace[j] * k;
            if (f < 2.0f && m_obstacleKind[j + channel] != 7)
                *b = (8.0f - f) + *b;
        }
    }
}
typedef void (__fastcall CB3AIAvoidanceMap::*PFN_GetChannelRisk)(int, float *, float *, float *);
PIN_METHOD(CB3AIAvoidanceMap, GetChannelRisk, PFN_GetChannelRisk);
// 0x178AA0: this=ECX, hidden result slot in EAX.
CVec4Raw CAISplineBlock::GetTargetPosition()
{
    // esc362: the game leaf (copy m_pts2[1] or m_pts[1] by m_diverted); the old g_fp() form had this=ESI, result=EDI.
    return m_diverted ? *(const CVec4Raw *)&m_pts2[1] : *(const CVec4Raw *)&m_pts[1];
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
