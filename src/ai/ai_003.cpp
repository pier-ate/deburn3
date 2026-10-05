// AI behaviour: ending a task and the gap/overtake checks (config/tu_split.csv tu 457,
// 0x169540-0x16A830). Names are placeholders.
#include "ai/aigaps.h"
#include "ai/aituning.h"
#include "audio/sound3d.h"             // g_slotCars
#include "core/maths.h"
#include "debug/entitymgr.h"           // g_worldTime

#pragma inline_depth(0)             // the game calls CVec4::Dot (0x13C60) out of line here
// FUNCTION: 0x00169d70 (NONMATCHING same ops, branches and tail; the original keeps the slot-car pointer in EAX (ours ECX) and the second speed's index in EDX, and orders the negative-gap arm as reload owner / subss / mulss; tried: helper forceinline (not inlined under inline_depth(0)), arm order, tail form; permuter candidate)
// Is the target a fast enough car at a similar speed that is close ahead/behind and lined up (this=ESI,
// result AL)? Caller 0x16A7F9 (UpdateGaps).
bool AIBehaviour_Check169D70(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    float tv = g_slotCars[t->m_slot].car->velocity.w * 2.2369363f;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tv)
        return false;
    float dv = tv - g_slotCars[((CAIRacerView *)b->m_owner)->m_slot].car->velocity.w * 2.2369363f;
    int flag = dv > g_aiTuning.m_maxDifferenceSpeedsMPH ? 1 : 0;
#if defined(_M_IX86)
    // HAND-ASM: Criterion's inline AbsInt (core/maths.h), spelled out because inline_depth(0) is in force.
    int ab;
    __asm {
        mov     eax, flag
        cdq
        xor     eax, edx
        sub     eax, edx
        mov     ab, eax
    }
#else
    int ab = flag < 0 ? -flag : flag;
#endif
    if (ab)
        return false;
    float gap = b->m_3c;
    bool close;
    if (!(gap < 0.0f))
        close = g_aiTuning.m_maxDistanceBetweenCarsAheadMeters > gap;
    else
        close = ((CAIRacerView *)b->m_owner)->m_2448 * 0.5f > 0.0f - gap;
    if (!close)
        return false;
    CAIRacerView *ow = (CAIRacerView *)b->m_owner;
    float dot = ((CVec4 *)((char *)ow + 0x30))->Dot(*(CVec4 *)((char *)ow + 0x18E0));
    if (g_aiTuning.m_maxCosAngleOffLaneStop > dot)
        return false;
    if (b->m_38 > 10.0f)
        return false;
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x0016a310 (NONMATCHING instruction order only: the game stores m_state (mov [eax],ecx) right after xor ecx,ecx and before the movss pair, this build sinks it after xorps; tried: 9 store-order permutations incl. state first/last/after floats)
// Ends the current task: forgets the target (this=EAX; one caller, 0x169BA5).
void AIBehaviour_End(CAIBehaviour *b)
{
    b->m_state = 0;
    b->m_startTime = g_worldTime;
    b->m_endTime = -1.0f;
    b->m_20 = false;
    b->m_21 = false;
    b->m_22 = false;
    ((CAIRacerView *)b->m_owner)->m_1bf1 = 0;
    b->m_target = 0;
    b->m_38 = 0.0f;
    b->m_3c = 0.0f;
    b->m_40 = false;
    b->m_41 = false;
    b->m_42 = false;
}

// FUNCTION: 0x0016a360 (NONMATCHING block order only: the game emits the shared `return false` block right after the first test, this build at the end; tried: nested ifs, early returns, single && condition, forceinline helper for the segment test, ternary vs ! for the last return)
// Behaviour in EDX; result in AL. Callers 0x169AE2, 0x16A089, 0x16A2B6, 0x16A60D.
bool __fastcall AIBehaviour_CanOvertake(int unused, CAIBehaviour *b)
{
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    if (o->m_car && o->m_car->m_1550) {
        CAIRacerBack *r = o->m_1198;
        if (r->m_1598 < 0.0f || r->m_1598 + 2.0f < r->m_time) {
            if (((CAIRacerView *)b->m_owner)->m_18c4->m_array->m_recs[((CAIRacerView *)b->m_owner)->m_18c8].m_2 == 0xFF)
                return true;
            return o->m_1c12 ? false : true;
        }
    }
    return false;
}

// The owner is on a track segment flagged 0xFF (an inlined helper: owner in ESI in the game).
static __forceinline bool OnEnd(CAIRacerView *o)
{
    if (o->m_18c4->m_array->m_recs[o->m_18c8].m_2 == 0xFF)
        return true;
    return false;
}

// FUNCTION: 0x0016a3e0 (NONMATCHING register allocation: the game keeps the behaviour in ESI (mov esi,eax at entry) and the owner in EDI, reloading both pointers after the Abs asm block, with the segment test inlined taking the owner in ESI; this build keeps the pointers in ECX/ESI and does not reload; tried: cached locals, uncached b->m_* reads, forceinline OnEnd helper, separate lap-distance local, if/return true vs return compare)
// Is the target at a similar speed and just behind or level (this=EAX, result AL)? Callers
// 0x1696B7, 0x16A4ED, 0x16A803.
bool AIBehaviour_SimilarProgress(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    float dv = g_slotCars[t->m_slot].car->velocity.w * 2.2369363f
             - g_slotCars[o->m_slot].car->velocity.w * 2.2369363f;
    if (Abs(dv) > 20.0f)
        return false;
    float d = 0.0f - (((CRacer *)t)->progress.LapDistance() - ((CRacer *)o)->progress.LapDistance());
    if (o->m_2448 + 0.0001f > d)
        return false;
    if (d > o->m_2448 + g_aiTuning.m_maxDistanceAheadBlockingMeters)
        return false;
    return OnEnd(o);
}

static __forceinline float UnitSign(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}

// FUNCTION: 0x0016a4e0 (NONMATCHING the game spills the target position tp to [esp+0x20] (loaded before the owner's, sign in XMM4) while ours keeps it in XMM4 across the calls, and its (0-gap)/den*15+15 uses the pooled 15 in XMM1 with the sign/lap values in other registers; registers (target=EBX, owner=EDI), LapDistance ECX/XMM0 and the call sequence match; tried: t/o declaration order x2, tp as CVec4 vs __m128 vs reloaded, split float statements, LapDistance stand-in recipe)
// When the target is at a similar progress: points the behaviour's aim vector (+0x10) at a spot beside the
// target, from the target's position plus its +0x30 vector scaled by how far ahead it is, then a step of
// its +0x10 vector to the side the owner lies on. Sets the overtake flag (+0x20). this=ESI, result AL.
bool AIBehaviour_AimAtTarget(CAIBehaviour *b)
{
    if (!AIBehaviour_SimilarProgress(b))
        return false;
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    CVec4 tp;
    tp.v = ((CVec4 *)((char *)t + 0x40))->v;
    CVec4 d;
    d.v = _mm_sub_ps(((CVec4 *)((char *)o + 0x40))->v, tp.v);
    d.NormaliseLength();
    float side = UnitSign(d.Dot(*(CVec4 *)((char *)o + 0x10)));
    float ahead = ((CRacer *)t)->progress.LapDistance();
    float gap = 0.0f - (ahead - ((CRacer *)o)->progress.LapDistance());
    float u = gap / (o->m_2448 + g_aiTuning.m_maxDistanceAheadBlockingMeters);
    float scale = 15.0f;
    u = u * scale;
    u = u + scale;
    b->m_10.v = _mm_add_ps(tp.v, _mm_mul_ps(((CVec4 *)((char *)t + 0x30))->v, _mm_load1_ps(&u)));
    float s = 0.0f - side;
    b->m_10.v = _mm_add_ps(b->m_10.v, _mm_mul_ps(((CVec4 *)((char *)((CAIRacerView *)b->m_target) + 0x10))->v, _mm_load1_ps(&s)));
    b->m_20 = AIBehaviour_CanOvertake(0, b);
    return true;
}

// FUNCTION: 0x0016a7d0 ?UpdateGaps@CAIBehaviour@@
void CAIBehaviour::UpdateGaps()
{
    if (m_target) {
        m_38 = CarGapOther((const CCarEntity *)m_owner, (const CCarEntity *)m_target);
        m_3c = CarGapAhead((const CCarEntity *)m_owner, (const CCarEntity *)m_target);
        m_40 = AIBehaviour_Check169D70(this);
        m_41 = AIBehaviour_SimilarProgress(this);
        m_42 = AIBehaviour_Check16A620(this);
    } else {
        m_38 = 0.0f;
        m_3c = 0.0f;
        m_40 = false;
        m_41 = false;
        m_42 = false;
    }
}
