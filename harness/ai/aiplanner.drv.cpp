// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// Harness driver for src/ai/aiplanner.cpp: call sites shaped like the originals, stand-ins for the
// callees that are not decompiled.
#define OWN_g_trackDataTables            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "ai/airoad.h"
extern const float g_k3A7ED8;   // 0x003A7ED8 (rdataconst.h)
#include "ai/aiplanner.h"
#include "ai/aibehaviour.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include "ai/aispline.h"
#include "audio/sound3d.h"
#include "common/align.h"
#include "game/racers.h"
#include "camera/cameratuning.h"
#include <stdlib.h>

extern CAITuning g_aiTuning;
CVec4F g_vecUp(0.0f, 1.0f, 0.0f, 0.0f); // 0x0040A8C0
// esc312: re-escaped g_raceState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { g_roadSegs, &g_vecUp, &g_worldTime, &g_raceState };
static void (*volatile g_fp)();
volatile int g_sink;
int g_x, g_sh;
volatile float g_fsink;
CVec4 *volatile g_vsink;

// 0x1752A0: this in EAX, node in EDX, four stack args, ret 0x10.
// (f22a: the real body in src/ai/aiplanner.cpp)

// 0x174740 CRoadSeg::GetRoadDirection: the real body (src).

bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start);    // j1a: airoad.h still says int
// 0x175b10: `mov edx,1; push start; call 0x173c40` with the slot in AL.
extern "C" __declspec(dllexport) void HarnessEntry(unsigned char slot, unsigned short start)
{
    if (RoadRangeClear(slot, 1, start))
        g_sink = 1;
}

// 0x175fa5: this=EAX (edi), a pushed, b in ESI.
extern "C" __declspec(dllexport) void HarnessEntry2(CRoadSeg *seg, unsigned short *a, unsigned short *b)
{
    if (seg->IsAtOrAhead(*a, *b))
        g_sink = 2;
}

// 0x174f60: eax=1, ecx=this, edi=&node.
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry3(CRoadSeg *seg, unsigned short n)
{
    unsigned short node = n;
    CRoadSeg *r = RoadNextOnLink(&node, seg, 1);
    g_sink = node;
    return r;
}

// 0x15f7d6: eax=seg, ecx=&node, push link.
extern "C" __declspec(dllexport) void HarnessEntry4(CRoadSeg *seg, unsigned short n, int link)
{
    unsigned short node = n;
    CRoadSeg *r = seg->Step(&node, link);
    g_sink = (int)r->m_track;
    g_sink = node;
}

// 0x176e33: this=EBX.
extern "C" __declspec(dllexport) void HarnessEntry5(CAIPlanner *p)
{
    p->UpdateRoadDistance();
}

// 0x176290 UpdateCurrentSegment: planner on the stack (ret 4); called from UpdateTarget 0x175B10 (MVP-only).
bool __stdcall UpdateCurrentSegment(CAIPlanner *pl);
extern "C" __declspec(dllexport) bool HarnessEntry5b(CAIPlanner *p)
{
    return UpdateCurrentSegment(p);
}
// esc58: 0x175B10 UpdateTarget (this on the stack, `and esp,-16`) and its callee 0x169540 CAIBehaviour::Update
// (this=EAX).
void CAIBehaviour::Update()
{
    g_sink = (int)this;
    g_fp();
}
extern "C" __declspec(dllexport) void HarnessEntry5c(CAIPlanner *p)
{
    p->UpdateTarget();
}

// 0x16ac10: this=ECX, out=EAX.
extern "C" __declspec(dllexport) void HarnessEntry6(CAISplineBlock *s, CVec4Raw *out)
{
    *out = s->GetTargetPosition();
}

// 0x16d821: this=ECX, push node, push &out.
extern "C" __declspec(dllexport) void HarnessEntry7(CRoadSeg *seg, unsigned short n, CVec4 *out)
{
    seg->GetLeftVector(n, out);
}

// 0x172780 is a callback (qsort).
PIN_FUNC(CompareSortEntries);

// 0x174A90 is called with this=ECX, a=EDX, b=ESI (0x1761c4).
extern "C" __declspec(dllexport) float HarnessEntry8(CRoadSeg *seg, unsigned short a, unsigned short b)
{
    return seg->Span(a, b);
}

// 0x1702bb: seg=ESI, node=EDI, push link.
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry9(CRoadSeg *seg, unsigned short *node, int link)
{
    return seg->StepSeg(node, link);
}

// 0x16d9ba: this=ECX, push seg, push out.
extern "C" __declspec(dllexport) void HarnessEntry10(CRoadSeg *lane, unsigned short seg, CVec4 *out)
{
    AILaneRight(lane, seg, out);
}

// 0x176010 / 0x17605a / 0x17812e.
extern "C" __declspec(dllexport) float HarnessEntry11(CAIPlanner *p)
{
    p->UpdateDriftFlag();
    float a = p->DistanceToCarSeg();
    return a + p->DistanceToCarSegFwd();
}


// _ftol2: harness/ai/aiplanner.ftol2.nogl.cpp

// CRT _CIacos (0x2574B0, outside LTCG): x in ST0, result in ST0; clobbers the scratch registers.
extern "C" __declspec(naked) void _CIacos()
{
    __asm xor eax, eax
    __asm xor ecx, ecx
    __asm xor edx, edx
    __asm xorps xmm0, xmm0
    __asm xorps xmm1, xmm1
    __asm xorps xmm2, xmm2
    __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5
    __asm xorps xmm6, xmm6
    __asm xorps xmm7, xmm7
    __asm ret
}

int g_trackDataTables[10];                  // 0x0073A164
struct CStageBase;
#define g_session IN_OBJECT(g_game, 0x2e1d0, CStageBase **)  // 0x004D5370
// esc247: the game's g_session is address-taken elsewhere (stored through pointers), so its load is not
// hoisted above the record stores in GenerateProfile 0x172870.
void *volatile harness_escape_session[] = { &g_session };

// 0x175a17 etc: p87_ai call sites.
// 0x178310 CRoadSeg::GetLaneUseFlags (this=ECX, from=EDX, two stack args, ret 8): the real body (src).
static void __fastcall FSinkLanes(int a, int b) { g_sink = a + b; }
static void (__fastcall *volatile g_fsinkLanes)(int, int) = FSinkLanes;

extern "C" __declspec(dllexport) float HarnessEntry12(CRoadSeg *seg, float t)
{
    return seg->DistanceAtNode(t);
}

extern "C" __declspec(dllexport) void HarnessEntry13(CAILaneView *v, unsigned short i, CVec4 *out)
{
    // h3s: into the caller's local, as every game site does
    CVec4 right;
    v->OutwardLeft(i, &right);
    *out = right;
    v->OutwardRight(i, &right);
    out[1] = right;
}

int __stdcall RoadLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to);
extern "C" __declspec(dllexport) int HarnessEntry14(unsigned char slot, CAIPlanner *a, unsigned short f, unsigned short t)
{
    return RoadLaneCheck(a, slot, f, t);
}

// 0x1757ce: this=ESI, node=EDI, delta=DL.
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry15(CRoadSeg *seg, unsigned short *node)
{
    return RoadAdvanceNode(node, -1, seg);
}

// 0x175a17: p=EAX, v=ECX.
extern "C" __declspec(dllexport) void HarnessEntry16(CAISplineBlock *p, CRacer *v)
{
    CAIPathReset(p, v);
}

// p88_ai call sites.
// 0x15f0fb: lane view in ESI, node in AX, out in EDI.
extern "C" __declspec(dllexport) void HarnessEntry17(CAILaneView *v, unsigned short i, CVec4 *out)
{
    bool b = AILaneForward(v, i, out);
    g_fp();
    g_sink = b + *(int *)v;
    g_fsink = out->x;
    g_fsink = out->y + (float)(int)(size_t)v;
}

// 0x15f87c: same shape, the other half.
extern "C" __declspec(dllexport) void HarnessEntry20(CAILaneView *v, unsigned short i, CVec4 *out)
{
    bool b = AILaneBackward(i, v, out);
    g_fp();
    g_sink = b + *(int *)v;
    g_fsink = out->x;
    g_fsink = out->y + (float)(int)(size_t)v;
}

// 0x16d87d: this=ECX (lane view), node=EAX.
extern "C" __declspec(dllexport) float HarnessEntry18(CAILaneView *v, unsigned short i)
{
    return v->GetWidth(i);
}

// 0x1769e0: this=EAX, node=ESI, push &m_targetPoint (0x178100 forwards ESI to 0x1781c0).
extern "C" __declspec(dllexport) void HarnessEntry19(CAIPlanner *p, unsigned short node)
{
    p->SetAheadPoint(node, &p->m_targetPoint);
}

// p91_ai call sites.
// 0x1755da (WalkLanesToFindPosition): this=ECX, node=EAX, push delta.
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry21(CRoadSeg *seg, unsigned short *node, signed char d)
{
    return seg->AdvanceNode(node, d);
}

// 0x178c1d: this=ECX (seg), planner in EDX, push node.
#if 0   // esc247 test
extern "C" __declspec(dllexport) unsigned HarnessEntry22(CRoadSeg *seg, CAIPlanner *pl, unsigned short node)
{
    return seg->LaneState(pl, node);
}
#endif

// 0x171ba0: this=EDI.
extern "C" __declspec(dllexport) void HarnessEntry23(CB3AIDriver *d)
{
    d->UpdateBoostGrant();
}
extern "C" __declspec(dllexport) void HarnessEntry24(CB3AIDriver *d)
{
    d->m_difficulty = (unsigned char)d->CalcDifficultyIndex();
}
// 0x175020 callers are RoadAdvanceNode/0x1757f0 (src); a direct call:
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry25(CRoadSeg *seg, unsigned short *node, int link)
{
    return seg->StepLink(link, node);
}

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
static void *volatile g_crtEsc[4];
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc[0] = base;
    g_sink = n + size;
    g_sink += cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x17A530: this=ESI, amount on the stack, ret 4.
void CBoostBar::Add(float amount)
{
    CONV_STACK(amount);
    g_fp();
    m_fill = amount;
    m_earned = amount;
}

// p101_ai call sites.
// 0x175a83: this=EAX, preserved.
extern "C" __declspec(dllexport) void HarnessEntry26(CAIPlanner *p)
{
    p->m_node = 0xFFFF;
    p->ResetLanes();
    p->m_wideApex = 1;
}

static volatile int g_s;
// 0x15eff3: lane=EDI, seg=ESI, push pos.
extern "C" __declspec(dllexport) float HarnessEntry27(CRoadSeg *lane, unsigned short seg, const CVec4 *pos)
{
    return AILaneOffset(lane, seg, pos);
}

// 0x176b14: this=EAX, result tested in AL.
extern "C" __declspec(dllexport) int HarnessEntry28(CAIPlanner *p)
{
    if (p->FindNextCorner())
        g_sink = 3;
    return g_sink;
}

// 0x178B80: now the real body in src/ai/aiplanner.cpp (p295_ai); the old stand-in is kept for reference.
#if 0
void __stdcall AILaneAfter(unsigned short node, CAILaneView *v, CVec4 *at, int unk, CVec4 *out)
{
    CONV_STACK(unk); CONV_STACK(out);
    g_fsinkLanes((int)v, (int)at + node);
    CVec4 keep;
    g_vsink = &keep;
    g_fp();
    out->x = (float)unk;
}
#endif
// 0x179340: node=EDI, out=ESI, push unk, view, t.
#if 0
extern "C" __declspec(dllexport) void HarnessEntry29(unsigned short node, CVec4 *out, int unk, CAILaneView *v, float t)
{
    AILaneLerp(unk, v, node, out, t);
}
#endif

// 0x170e1d: this=ECX, push 0 (link), push &node.
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry30(CRoadSeg *seg, unsigned short n)
{
    unsigned short node = n;
    CRoadSeg *r = seg->FollowLink(&node, 0);
    g_sink = node;
    return r;
}

// 0x178e35: track=EAX, node=DX, out=ESI.
extern "C" __declspec(dllexport) bool HarnessEntry31(CRoadTrack *t, unsigned short n, int *out)
{
    return t->GetSplineIndices(n, out);
}

// Key callees of 0x174960 (shapes copied from harness/camera/cameratuning.drv.cpp).
// 0x175570: ECX unused, id in EDX, idx and ctx on the stack, ret 8 (a plain __fastcall: pinned).
// 0x174050 CRoadSeg::OutsideFlags: real body in src, unpinned (esc293: LTCG homes node=ECX, this=EDX and the
// callers set ECX up first, as the game's do; the old PIN_FUNC'd __fastcall set EDX first).
PIN_FUNC(WalkLanesToFindPosition);

// 0x18d68f: idxp=EAX, ctx=ESI, push 0, out, flag, handle slot.
// Both game callers (0x18D0E0, 0x18D790) are realign16 frames: call it from an aligned helper (esc160/esc190).
static __declspec(noinline) bool CallUpdateCurrentAILaneSegment(unsigned short *idxp, CWorldPos *ctx, CRoadSegView **hp, unsigned char *flag, float *out)
{
    ALIGN_PROVIDER();
    return UpdateCurrentAILaneSegment(hp, flag, out, false, idxp, ctx);
}
extern "C" __declspec(dllexport) bool HarnessEntry32(unsigned short *idxp, CWorldPos *ctx, CRoadSegView **hp, unsigned char *flag, float *out)
{
    return CallUpdateCurrentAILaneSegment(idxp, ctx, hp, flag, out);
}

// p161_ai call sites.
// 0x169490: this=ECX, owner=EAX.
bool CAIBehaviour::Start(CRacer *owner)
{
    g_sink = (int)owner;
    g_sink = 1 << (int)this;
    g_fp();
    return g_sink != 0;
}
// 0x16aa97: this=ESI.
extern "C" __declspec(dllexport) void HarnessEntry40(CAIPlanner *p)
{
    if (p->Prepare())
        g_sink = 29;
}
// 0x171a1e: push esi.
extern "C" __declspec(dllexport) void HarnessEntry41(CB3AIDriver *d)
{
    d->UpdateTargetSpeed();
}
// 0x1790c8 etc: seg, a, b pushed.
extern "C" __declspec(dllexport) float HarnessEntry42(CRoadSeg *seg, float a, float b)
{
    return RoadSpanBetween(seg, a, b);
}
// 0x176e2c: this=EAX.
extern "C" __declspec(dllexport) void HarnessEntry43(CAIPlanner *p)
{
    p->ApplyLaneChoice();
}
// 0x176204: this=EAX, push pos, push node.
extern "C" __declspec(dllexport) float HarnessEntry44(CRoadSeg *seg, CVec4 *pos, unsigned short node)
{
    return seg->DistanceAlongLink(pos, node);
}

// 0x16fbfc etc.: seg=EAX, lane=ECX, side and out on the stack (ret 8).
extern "C" __declspec(dllexport) void HarnessEntry50(unsigned short seg, CAISegHolder *lane, CVec4 *out)
{
    AILanePoint(lane, seg, 1, out);
}

// 0x172556: d->m_9d0 = d->SpeedForSteering(d->m_780), this=EAX.
extern "C" __declspec(dllexport) void HarnessEntry51(CB3AIDriver *d)
{
    *(float *)((char *)d + 0x9D0) = d->SpeedForSteering(*(float *)((char *)d + 0x780));
}

// 0x176069 (CB3AITarget::Update 0x175B10): this=EDI.
extern "C" __declspec(dllexport) void HarnessEntry62(CAIPlanner *p)
{
    p->UpdateRoadSpeed();
}

// 0x174a21 (UpdateCurrentAILaneSegment): this=ECX, idx=EAX, ctx pushed.
extern "C" __declspec(dllexport) float HarnessEntryScoreAlt(CRoadSegView *h, unsigned short idx, CWorldPos *ctx)
{
    return h->GetFwdFracByMiddle(idx, ctx);
}

// 0x1633F0-style call of WalkLanesToFindPosition (hint ECX unused, id EDX, idx and ctx pushed).
extern "C" __declspec(dllexport) CRoadSegView *HarnessEntryKeyLookup(unsigned short hint, unsigned id, unsigned short *idx, CWorldPos *ctx)
{
    return WalkLanesToFindPosition(hint, id, idx, ctx);
}

// 0x1718a0 (p285_ai): this=ESI (the planner block), called from Slot0 0x1706A0.
extern "C" __declspec(dllexport) bool HarnessEntry70(CB3AIDriver *d)
{
    return d->Prepare();
}
// 0x16AA50: this=EAX, bool result. 0x172870: this=EAX, nothing else.
static void *volatile g_prepEsc;
bool CAIPlanner::InitSteering()
{
    g_prepEsc = this;
    g_fp();
    return g_sink != 0;
}

// 0x174cf0: four stack args, caller-pop; called from UpdateCurrentAILaneSegment and 0x19356B.
extern "C" __declspec(dllexport) void HarnessEntry71(CRoadSegView **out, unsigned short *idx, unsigned char *flag, CWorldPos *ctx)
{
    FindClosestAILaneSegment(out, idx, flag, ctx);
}

// 0x170e5e: seg=EDX, idx and ctx pushed (ret 8); ECX unused.
extern "C" __declspec(dllexport) CRoadSeg *HarnessEntry72(CRoadSeg *seg, unsigned short *idx, CWorldPos *ctx)
{
    return WalkDrivableLanesToFindPosition(0, seg, idx, ctx);
}

// 0x171b92: this=ESI (CB3AIDriver::Update calls CheckForDrift then CalculateDesiredSpeed).
extern "C" __declspec(dllexport) void HarnessEntryDrift(CB3AIDriver *d)
{
    d->CheckForDrift();
}

// 0x17652c: four stack args, caller-pop (m60x: the fifth, `side`, is never read and LTCG drops it).
extern "C" __declspec(dllexport) void HarnessEntryClosest(CRoadSeg **a, unsigned short *b, unsigned char *c, const CVec4 *p)
{
    FindClosestDriveableAILaneSegment(a, b, c, p, 0);
}

// 0x177ea3: four stack args (ret 0x10); bool in AL.
extern "C" __declspec(dllexport) bool HarnessEntryLinkReaches(CRoadSeg *seg, CRoadSeg *target, unsigned short node, unsigned short count)
{
    return RoadLinkReaches(seg, target, node, count);
}

// 0x178b71 is AILaneLerp's tail call; a direct call for the target: node=EAX, view=ECX, at=EDX, unk and out pushed.
#if 0   // esc247: a second call site; the game's only caller is AILaneLerp (reached from HarnessEntry29/AISplineEval)
extern "C" __declspec(dllexport) void HarnessEntryAfter(unsigned short node, CAILaneView *v, CVec4 *at, int unk, CVec4 *out)
{
    v->After(node, at, unk, out);
}
#endif

// p310_ai: callees of CB3AIDriver::Update 0x171A10 (called from 0x170943 with this=EAX).
// 0x16AAC0 CAIPlanner::UpdateSteering: this and keep on the stack, ret 8 (0x171a26: push 0; push esi).
void CAIPlanner::UpdateSteering(bool keep)
{
    CONV_STACK_THIS(); CONV_STACK(keep);
    g_fp();
    g_sink = keep;
}
// 0x171E30 CalculateSteerAngle: the real body (src/ai/aiplanner.cpp).
// 0x1724F0 CalculateDesiredSpeed: the real body (src).
extern "C" __declspec(dllexport) void HarnessEntryUpdate(CB3AIDriver *d)
{
    d->Update();
}

// 0x194380 LapDistance: the real body (src/score/score.cpp), so callers see its clobbers.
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
// 0x194430 LapFraction: the real body (src/score/score.cpp), so callers see its clobbers.
float CRaceProgress::LapFraction()
{
    if (lapStart != -1.0f && numLaps > 0)
        return LapProgress() / RaceLength(numLaps);
    return 0.0f;
}
// 0x1726ee (CalculateDesiredSpeed): push speed; push this.
extern "C" __declspec(dllexport) float HarnessEntryCatchup(CB3AIDriver *d, float speed)
{
    return d->CalcCatchupSpeed(speed);
}
// 0x16ae88: this=EAX (planner+0x10), out=ECX.
extern "C" __declspec(dllexport) float HarnessEntryDirection(CAISplineBlock *p, CVec4 *out)
{
    return p->Direction(out);
}

// 0x170e8a: this=EAX (the lane view), pos/node/thr pushed; the caller (0x170b30) has a realigned frame.
extern "C" __declspec(dllexport) unsigned HarnessEntrySide(CAILaneView *v, CVec4 *pos, unsigned short node, float thr)
{
    return v->SideFlags(pos, node, thr);
}

extern "C" __declspec(dllexport) unsigned HarnessEntryKeyFlags(unsigned short node, CRoadSeg *seg, CWorldPos *ctx)
{
    return seg->OutsideFlags(node, ctx);
}

// 0x171b92: CB3AIDriver::Update calls CalculateDesiredSpeed with this=EAX.
extern "C" __declspec(dllexport) void HarnessEntryDesired(CB3AIDriver *d)
{
    d->CalculateDesiredSpeed();
}

// 0x173790 GetFwdFrac: this=ECX, idx=EAX, ctx pushed (ret 4). All its game callers are aligned (provider) frames.
extern "C" __declspec(dllexport) float HarnessEntryScore(CRoadSegView *h, unsigned short idx, CWorldPos *ctx)
{
    ALIGN_PROVIDER();
    return h->GetFwdFrac(idx, ctx);
}

// 0x1792f0: eight stack args, ret 0x20 (callers 0x178ea4, 0x179185, 0x1792a4 in CalculateSplineVectors).
// The basis matrices live in .data at 0x415BA0; set at run time so LTCG does not fold them.
// (q33x: aiplanner.cpp defines them)
static float g_splineInit[32] = { -1.0f / 6.0f, 0.5f, -0.5f, 1.0f / 6.0f, 0.5f, -1.0f, 0.5f, 0.0f,
                                  -0.5f, 0.0f, 0.5f, 0.0f, 1.0f / 6.0f, 2.0f / 3.0f, 1.0f / 6.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 1.5f, -1.5f, 0.5f,
                                  1.0f, -2.0f, 1.0f, 0.0f, -0.5f, 0.0f, 0.5f, 0.0f };
void *volatile harness_escape_basis[] = { g_splineInit };   // esc284: g_splineBasis unescaped (game: R8 W0 A0)
extern "C" __declspec(dllexport) void HarnessEntrySpline(CAISplineBlock *s, const int *nodes, CAILaneView *seg,
                                                         const float *lanes, CVec4 *p5, CVec4 *p6, CVec4 *p7, CVec4 *p8)
{
    for (int i = 0; i < 32; i++)
        ((float *)g_splineBasis)[i] = g_splineInit[i];
    AISplineEval(s, nodes, seg, lanes, p5, p6, p7, p8);
}

// 0x1778c0: node=EAX, this and four args on the stack (ret 0x14); callers in CalculateNextTargetPosition 0x176af0.
extern "C" __declspec(dllexport) void HarnessEntryNear(CAIPlanner *p, unsigned short node, int side, CVec4 *out,
                                                       unsigned char *outSeg, unsigned short *outNode)
{
    p->CalculateNearEdgePosition(node, side, out, outSeg, outNode);
}

// 0x176071 (CB3AITarget::Update): this = planner+0x10 in EBX.
extern "C" __declspec(dllexport) void HarnessEntrySplineVec(CAISplineBlock *s)
{
    s->CalculateSplineVectors();
}

// 0x1726b4 (CalculateDesiredSpeed): push speed; call with this=ESI.
extern "C" __declspec(dllexport) float HarnessEntryMatch(CB3AIDriver *d, float speed)
{
    return d->CalcSpeedMatchSpeed(speed);
}

// 0x177B90 CalculateEdgePosition is the real body in src/ai/aiplanner.cpp now (reached from HarnessEntryNextTarget).

// 0x176009 (CB3AITarget::Update): push this; call 0x176AF0 (ret 4).
extern "C" __declspec(dllexport) void HarnessEntryNextTarget(CAIPlanner *p)
{
    p->CalculateNextTargetPosition();
}
