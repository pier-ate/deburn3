// AI behaviour: ending a task and the gap/overtake checks (config/tu_split.csv tu 457,
// 0x169540-0x16A830). Names are placeholders.
#include "ai/aigaps.h"
#include "ai/aituning.h"
#include "core/rdataconst.h"
#include "audio/sound3d.h"             // g_slotCars
#include "core/maths.h"
#include "ai/airoad.h"                // g_vecUp
#include "debug/entitymgr.h"           // g_worldTime

static __forceinline float UnitSign(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}

// The owner/target racer fields CAIBehaviour::Update reads (see ai/aigaps.h's CAIRacerView; these are the ones
// it does not have). The owner's matrix rows are right (+0x10), up (+0x20), at (+0x30), position (+0x40).
struct CAIUpdCar { char pad00[0xBC]; float m_speed; };               // +0xBC
struct CAIUpdOwner
{
    char       pad00[0x10];
    CVec4      m_row[4];                // +0x10
    char       pad50[0x10DC - 0x50];
    float      m_10dc;                  // +0x10DC
    char       pad10E0[0x134C - 0x10E0];
    int        m_134c;                  // +0x134C
    char       pad1350[0x15E0 - 0x1350];
    float      m_15e0[8];               // +0x15E0 per racer slot
    char       pad1600[0x1920 - 0x1600];
    int        m_1920;                  // +0x1920
    char       pad1924[0x1BF1 - 0x1924];
    char       m_1bf1;                  // +0x1BF1
    char       pad1BF2[0x23E0 - 0x1BF2];
    float      m_23e0;                  // +0x23E0
    char       pad23E4[0x2440 - 0x23E4];
    CAIUpdCar *m_car;                   // +0x2440
    char       pad2444[0x2450 - 0x2444];
    int        m_2450;                  // +0x2450
};
struct CAIUpdTarget
{
    char       pad00[0x40];
    CVec4      m_pos;                   // +0x40
    char       pad50[0x18FA - 0x50];
    bool       m_18fa;                  // +0x18FA
    char       pad18FB[0x19BC - 0x18FB];
    signed char m_slot;                 // +0x19BC
};

#define OWN ((CAIUpdOwner *)m_owner)
#pragma inline_depth(0)
// FUNCTION: 0x00169540 ?Update@CAIBehaviour@@QAEXXZ (NONMATCHING prologue, early-out, expiry test, target clear block and the switch dispatch match; the per-case code follows the original's structure but the callees' conventions differ because their real bodies in this TU are themselves NONMATCHING (PickTarget arrives with this on the stack instead of EDI, StartPass/Steer/AimAtTarget likewise), and the case layout/shared tails (state 5 reset block, setTimer) then differ; tried: owner cached local (wrong: game keeps zero in EDI and re-reads +0x44), per-use owner reads, g_worldTime escaped in the driver, one shared goto-label per tail; permuter candidate once the sibling bodies match)
// The behaviour's per-frame update (this=EAX; caller 0x17607E, CB3AITarget::Update): runs the attack/block state
// machine (0 idle, 1 pick, 2 wait, 3/4 steer out and slam, 5 cooling down, 6 steer in, 7 line up) on the owner racer
// and sets m_23 (task running) / m_24.
void CAIBehaviour::Update()
{
    float dur;
    if ((OWN->m_1920 == 0 && OWN->m_134c != 3) || OWN->m_134c == 0) {
        m_20 = false;
        m_24 = false;
        return;
    }
    UpdateFlash();
    bool flag = false;
    if (m_endTime != -1.0f && m_endTime <= g_worldTime)
        flag = true;
    if (m_target && ((CAIUpdTarget *)m_target)->m_18fa) {
        dur = OWN->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        m_state = 5;
        m_startTime = g_worldTime;
        float e = -1.0f;
        if (dur != -1.0f)
            e = m_startTime + dur;
        m_endTime = e;
        m_20 = false;
        ((CAIUpdOwner *)m_owner)->m_1bf1 = 0;
        m_21 = false;
        m_22 = false;
        m_target = 0;
        m_38 = 0.0f;
        m_3c = 0.0f;
        m_40 = false;
        m_41 = false;
        m_42 = false;
    }
    UpdateGaps();
    CAIUpdTarget *t;
    switch (m_state) {
    case 0:
        m_20 = false;
        if (AIBehaviour_PickTarget(this)) {
            m_21 = true;
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            m_state = 1;
            goto setTimer;
        }
        break;
    case 1:
        if (TryAttack())
            goto flagged;
        m_22 = m_42;
        if (m_40)
            goto steerOut;
        if (AIBehaviour_StartPass(this) && AIBehaviour_SimilarProgress(this)) {
            float mn = g_aiTuning.m_minTimeTryBlockSeconds;
            dur = (g_aiTuning.m_maxTimeTryBlockSeconds - mn) * ((CAIUpdOwner *)m_owner)->m_23e0 + mn;
            m_state = 7;
            goto setTimer;
        }
        break;
    case 2:
        if (TryAttack())
            goto flagged;
        m_22 = m_42;
        if (flag) {
            if (m_40)
                goto steerOut;
            dur = OWN->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
            if ((dur < 0.1f || OWN->m_2450 != 0) && m_target && !((CAIUpdTarget *)m_target)->m_18fa)
                goto waitBlock;
            goto coolDown;
        } else if (!m_40) {
            AIBehaviour_StartPass(this);
            break;
        }
    steerOut:
        dur = g_aiTuning.m_steerOutTimeSeconds;
        if (m_38 > 2.5f)
            goto slam;
        m_state = 3;
        goto setTimer;
    case 3:
        t = (CAIUpdTarget *)m_target;
        m_22 = m_42;
        if (flag) {
            *((char *)g_slotCars[t->m_slot].car + 0x153d) = 0;
            goto slam;
        } else {
            CAIUpdOwner *ow = (CAIUpdOwner *)m_owner;
            CVec4 d;
            d.v = _mm_sub_ps(ow->m_row[3].v, t->m_pos.v);
            float dot = d.Dot(ow->m_row[0]);
            union { float f; unsigned u; } s;
            s.f = dot;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            m_34 = s.f;
            float sign = s.f;
            CVec4 A;
            A.v = _mm_add_ps(ow->m_row[3].v, (ow->m_row[2] * (ow->m_car->m_speed * 0.15f)).v);
            CVec4 B = ow->m_row[0] * g_aiTuning.m_steerOutDistanceMeters;
            A.v = _mm_add_ps(A.v, (B * sign).v);
            m_10 = A;
            m_20 = AIBehaviour_CanOvertake(0, this);
        }
        break;
    slam:
        dur = g_aiTuning.m_slamTimeSeconds;
        m_state = 4;
    setTimer:
        m_startTime = g_worldTime;
        {
            float e = -1.0f;
            if (dur != -1.0f)
                e = m_startTime + dur;
            m_endTime = e;
        }
        break;
    case 4:
        m_22 = true;
        ((CAIUpdOwner *)m_owner)->m_1bf1 = 1;
        if (flag) {
            dur = OWN->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
            if ((dur < 0.1f || OWN->m_2450 != 0) && m_target && !((CAIUpdTarget *)m_target)->m_18fa)
                goto waitBlock;
        coolDown:
            m_state = 5;
            m_startTime = g_worldTime;
            {
                float e = -1.0f;
                if (dur != -1.0f)
                    e = dur + m_startTime;
                m_endTime = e;
            }
            ((CAIUpdOwner *)m_owner)->m_1bf1 = 0;
            m_20 = false;
            m_21 = false;
            m_22 = false;
            m_target = 0;
            m_38 = 0.0f;
            m_3c = 0.0f;
            m_40 = false;
            m_41 = false;
            m_42 = false;
        } else {
            AIBehaviour_Steer(this);
        }
        break;
    case 5:
        if (flag)
            AIBehaviour_End(this);
        break;
    case 6:
        m_22 = false;
        if (flag) {
            dur = OWN->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
            if (!((dur < 0.1f || OWN->m_2450 != 0) && m_target && !((CAIUpdTarget *)m_target)->m_18fa))
                goto coolDown;
        waitBlock:
            m_state = 2;
            m_startTime = g_worldTime;
            m_endTime = m_startTime + 1.0f;
        } else {
            CAIUpdOwner *ow = (CAIUpdOwner *)m_owner;
            float sign;
            {
                union { float f; unsigned u; } s;
                s.f = 0.0f - m_34;
                s.u = (s.u & 0xbf800000) | 0x3f800000;
                sign = s.f;
            }
            CVec4 A;
            A.v = _mm_add_ps(ow->m_row[3].v, (ow->m_row[2] * (ow->m_car->m_speed * 0.15f)).v);
            CVec4 B = ow->m_row[0] * g_aiTuning.m_steerOutDistanceMeters;
            A.v = _mm_add_ps(A.v, (B * sign).v);
            m_10 = A;
            m_20 = AIBehaviour_CanOvertake(0, this);
        }
        break;
    case 7:
        m_22 = false;
        m_21 = true;
        if (TryAttack())
            goto flagged;
        if (flag || !AIBehaviour_AimAtTarget(this)) {
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            m_state = 1;
        } else {
            if (!m_40)
                goto flagged;
            if (m_38 > 1.0f) {
                dur = g_aiTuning.m_slamTimeSeconds;
                m_state = 4;
            } else {
                dur = g_aiTuning.m_steerOutTimeSeconds;
                m_state = 3;
            }
        }
        m_startTime = g_worldTime;
        {
            float e = -1.0f;
            if (dur != -1.0f)
                e = dur + m_startTime;
            m_endTime = e;
        }
        goto flagged;
    default:
        goto flagged;
    }
    flag = false;
    if (g_raceState.numLocal > 0) {
        CRacer *r = g_raceState.racerPool;
        CAIUpdOwner *oo = (CAIUpdOwner *)m_owner;
        for (int n = g_raceState.numLocal; n != 0; n--, r++) {
            float v = oo->m_15e0[((CAIUpdTarget *)r)->m_slot] + g_aiTuning.m_longAfterHittingSomethingDisableImmunity;
            if (v > oo->m_10dc)
                flag = true;
        }
        if (flag)
            goto flagged;
    }
    m_23 = false;
    m_24 = false;
    return;
flagged:
    m_23 = true;
    m_24 = false;
}
#undef OWN
#pragma inline_depth()

// FUNCTION: 0x00169bd0 (NONMATCHING pilotB: slot local read before the owner test, owner/best/flag test order and pick declared before m_target now give the game loop (this=EDI, racer induction); only left: the game schedules the min-aggression movss after push esi/xor esi (ours hoists it above sub esp) and a lea ecx,[ecx] pad; old note: this arrives in EBX, pick in ESI after the loop and the racer loop's induction pointer is based on the slot byte (eax=&r->m_slot, pick = lea) instead of the racer, counter in EDX not EBX; tried: g_raceState.numLocal reloaded loop bound, pointer walk vs index, flag-test-first, slot local, value local, do-while; permuter candidate)
// Picks the target racer for a new attack (this=EDI, result AL; caller 0x169649): the local racer with
// the smallest speed-gap to the owner, if any is close enough ahead/behind and fast enough.
bool AIBehaviour_PickTarget(CAIBehaviour *b)
{
    CRacer *pick = 0;
    b->m_target = pick;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    if (g_aiTuning.m_minAggressionAttacking > o->m_23e0)
        return false;
    if (g_raceState.numLocal == 1) {
        pick = &g_raceState.racerPool[0];
    } else {
        float best = 3.4028235e+38f;
        CRacer *r = g_raceState.racerPool;
        for (int i = 0; i < g_raceState.numLocal; i++, r++) {
            CAIRacerView *rv = (CAIRacerView *)r;
            int slot = rv->m_slot;
            CAIRacerView *ow = (CAIRacerView *)b->m_owner;
            if (r != (CRacer *)ow && Abs(((CAIRacerView *)b->m_owner)->m_18a4[slot]) <= best && !rv->m_18fa) {
                best = Abs(((CAIRacerView *)b->m_owner)->m_18a4[slot]);
                pick = r;
            }
        }
        if (best > 50.0f) {
            if (g_raceState.numLocal == 0)
                return false;
            pick = &g_raceState.racerPool[*((signed char *)((CAIRacerView *)b->m_owner)->m_car + 0x1554)];
        }
    }
    if (!pick)
        return false;
    CAIRacerView *pv = (CAIRacerView *)pick;
    if (pick == (CRacer *)b->m_owner || (pv->m_1920 == 0 && pv->m_27d8))
        return false;
    if (((CAIRacerView *)b->m_owner)->m_2450 == 0) {
        float a = pick->progress.LapDistance();
        float c = ((CRacer *)b->m_owner)->progress.LapDistance();
        float d = a - c;
        if (d > g_aiTuning.m_maxDistanceApartBeginAttackingBehind)
            return false;
        if (0.0f - g_aiTuning.m_maxDistanceApartBeginAttackingAhead > d)
            return false;
        if (g_slotCars[pv->m_slot].car->velocity.w * g_k38994C < g_aiTuning.m_minTargetSpeedConsiderAttackingMph)
            return false;
    }
    b->m_target = pick;
    b->UpdateGaps();
    return true;
}

#pragma inline_depth(0)             // the game calls CVec4::Dot (0x13C60) out of line here
// FUNCTION: 0x00169d70 (NONMATCHING same ops, branches and tail; the original keeps the slot-car pointer in EAX (ours ECX) and the second speed's index in EDX, and orders the negative-gap arm as reload owner / subss / mulss; tried: helper forceinline (not inlined under inline_depth(0)), arm order, tail form; permuter candidate)
// Is the target a fast enough car at a similar speed that is close ahead/behind and lined up (this=ESI,
// result AL)? Caller 0x16A7F9 (UpdateGaps).
bool AIBehaviour_Check169D70(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    float tv = g_slotCars[t->m_slot].car->velocity.w * g_k38994C;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tv)
        return false;
    float dv = tv - g_slotCars[((CAIRacerView *)b->m_owner)->m_slot].car->velocity.w * g_k38994C;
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

// FUNCTION: 0x00169e80 (NONMATCHING block order and ops match but register homes differ: the game keeps the slot car in EBX, the target in EDI and the zero byte constant in EDX with xorps xmm0 computed per path; ours hoists xorps xmm3 to entry, car in EDI, zero in EBX, target in EDX; CanOvertake call passes a dead ECX arg; tried: != arm order (matches game layout), dur assigned per arm, dur loaded at top, dead arg = owner; permuter candidate)
// The attack's steering decision (this=ESI, no result; caller 0x1699BF): flips to the cool-down state 6
// when flagged, otherwise chases (aim vector) / backs off (state 2) / ends the task (state 5).
void AIBehaviour_Steer(CAIBehaviour *b)
{
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    CSlotCar *car = g_slotCars[o->m_slot].car;
    float dur;
    if (b->m_24) {
        dur = g_aiTuning.m_steerOutTimeSeconds;
        b->m_state = 6;
        b->m_startTime = g_worldTime;
        if (dur != -1.0f)
            b->m_endTime = dur + b->m_startTime;
        else
            b->m_endTime = -1.0f;
        b->m_34 = 0.0f - b->m_34;
    } else {
        CAIRacerView *t = (CAIRacerView *)b->m_target;
        CVec4 d;
        d.v = _mm_sub_ps(((CVec4 *)((char *)o + 0x40))->v, ((CVec4 *)((char *)t + 0x40))->v);
        float side = d.Dot(*(CVec4 *)((char *)o + 0x10));
        if (UnitSign(b->m_34) != UnitSign(side)) {
            dur = o->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
            if ((dur < 0.1f || o->m_2450 != 0) && t && !t->m_18fa) {
back_off:
                b->m_state = 2;
                b->m_startTime = g_worldTime;
                b->m_endTime = b->m_startTime + 1.0f;
                return;
            }
        } else {
            if (b->m_40) {
                float s = car->velocity.w * 0.1f;
                b->m_10.v = _mm_add_ps(((CVec4 *)((char *)t + 0x40))->v,
                                       _mm_mul_ps(((CVec4 *)((char *)t + 0x30))->v, _mm_load1_ps(&s)));
                b->m_20 = AIBehaviour_CanOvertake((int)o, b);
                return;
            }
            if (t->m_1920 != 1)
                goto back_off;
            dur = o->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        }
        b->m_state = 5;
        b->m_startTime = g_worldTime;
        if (dur != -1.0f)
            b->m_endTime = dur + b->m_startTime;
        else
            b->m_endTime = -1.0f;
        b->m_20 = false;
        o->m_1bf1 = 0;
    }
    b->m_21 = false;
    b->m_22 = false;
    b->m_target = 0;
    b->m_38 = 0.0f;
    b->m_3c = 0.0f;
    b->m_40 = false;
    b->m_41 = false;
    b->m_42 = false;
}

// FUNCTION: 0x0016a0a0 (NONMATCHING frame (and esp, sub 0x28), calls, slot cars and shuffles match; the game spills the target position tp to [esp+0x20] across the calls and reloads m_10 from memory (xmm5 holds the 0.25 splat, one extra live value in ours: tp kept in XMM4, 0.25 in XMM6) and sets up its dead CanOvertake arg without xor ecx; tried: CVec4 operators (Vec4Sub/Vec4Add/operator*/+=), assigned vs copy-constructed tp, split scale statement; permuter candidate)
// Starts a pass on the target (this=ESI, result AL; callers 0x1696AC, 0x169710): gives up (state 5) if
// the target is too slow, otherwise aims beside it and records the side.
bool AIBehaviour_StartPass(CAIBehaviour *b)
{
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    CSlotCar *oc = g_slotCars[o->m_slot].car;
    CSlotCar *tc = g_slotCars[t->m_slot].car;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tc->velocity.w * g_k38994C) {
        float dur = o->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        b->m_state = 5;
        b->m_startTime = g_worldTime;
        float end = -1.0f;
        if (dur != -1.0f)
            end = b->m_startTime + dur;
        b->m_20 = false;
        b->m_endTime = end;
        o->m_1bf1 = 0;
        b->m_21 = false;
        b->m_22 = false;
        b->m_target = 0;
        b->m_40 = false;
        b->m_41 = false;
        b->m_42 = false;
        b->m_38 = 0.0f;
        b->m_3c = 0.0f;
        return false;
    }
    CVec4 tp;
    tp.v = ((CVec4 *)((char *)t + 0x40))->v;
    CVec4 d;
    d.v = _mm_sub_ps(((CVec4 *)((char *)o + 0x40))->v, tp.v);
    d.NormaliseLength();
    float ahead = ((CRacer *)t)->progress.LapDistance() + tc->velocity.w * 0.25f;
    float behind = ((CRacer *)o)->progress.LapDistance() + oc->velocity.w * 0.25f;
    float gap = ahead - behind;
    if (gap > 0.0f)
        gap = gap + 50.0f;
    else
        gap = 50.0f - gap;
    float side = UnitSign(b->m_34);
    CVec4 cr = Vec4Cross(g_vecUp, *(CVec4 *)((char *)t + 0x18E0));
    float sc = side;
    b->m_10.v = _mm_add_ps(tp.v, _mm_mul_ps(((CVec4 *)((char *)o + 0x18E0))->v, _mm_load1_ps(&gap)));
    float five = 5.0f;
    cr.v = _mm_mul_ps(cr.v, _mm_load1_ps(&sc));
    b->m_10.v = _mm_add_ps(b->m_10.v, _mm_mul_ps(cr.v, _mm_load1_ps(&five)));
    bool ov = AIBehaviour_CanOvertake(0, b);
    b->m_20 = ov;
    ((CAIRacerView *)b->m_owner)->m_1bf1 = ov;
    b->m_34 = d.Dot(*(CVec4 *)((char *)b->m_owner + 0x10));
    return true;
}

// FUNCTION: 0x0016a310
// (formerly not matching: formerly not matching instruction order only: the game stores m_state (mov [eax],ecx) right after xor ecx,ecx and before the movss pair, this build sinks it after xorps; tried: 9 store-order permutations incl. state first/last/after floats)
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

// FUNCTION: 0x0016a360 (NONMATCHING block order only: the game emits the shared `return false` block right after the m_1550 test, this build at the end or after the float test; tried: nested ifs, early returns, single && condition, negated && condition, goto label in the m_1550 arm, inline bool helpers for the car test and the float test, bool `active` ternary local, forceinline helper for the segment test, ternary vs ! for the last return; suspect: source-different return-false copies merged late per esc33; best score 31)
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
    float dv = g_slotCars[t->m_slot].car->velocity.w * g_k38994C
             - g_slotCars[o->m_slot].car->velocity.w * g_k38994C;
    if (Abs(dv) > 20.0f)
        return false;
    float d = 0.0f - (((CRacer *)t)->progress.LapDistance() - ((CRacer *)o)->progress.LapDistance());
    if (o->m_2448 + 0.0001f > d)
        return false;
    if (d > o->m_2448 + g_aiTuning.m_maxDistanceAheadBlockingMeters)
        return false;
    return OnEnd(o);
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

// FUNCTION: 0x0016a620
// Is the target a candidate for sticking beside (close in lap distance, similar or fast enough)?
// this=ESI, result AL; caller 0x16A80B (UpdateGaps).
bool AIBehaviour_Check16A620(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    if (o->m_2431)
        return false;
    CRaceProgress *op = &((CRacer *)o)->progress;
    CAIRacerBack *r = o->m_1198;
    if (!(r->m_1598 < 0.0f || r->m_1598 + 3.0f < r->m_time))
        return false;
    float lim = 40.0f;
    if (o->m_2450 != 1)
        lim = g_aiTuning.m_maximumDistanceFromPlayerStickySpeed;
    lim = (lim - 3.0f) * o->m_23e0 + 3.0f;
    float lo = op->LapDistance();
    float lt = ((CRacer *)b->m_target)->progress.LapDistance();
    if (Abs(lo - lt) > lim)
        return false;
    if (!b->m_22 && ((CAIRacerView *)b->m_owner)->m_2450 != 1) {
        float dv = g_slotCars[((CAIRacerView *)b->m_owner)->m_slot].car->velocity.w * g_k38994C
                 - g_slotCars[((CAIRacerView *)b->m_target)->m_slot].car->velocity.w * g_k38994C;
        if (Abs(dv) > g_aiTuning.m_maximumDiffenceSpeedsStickySpeedMatching)
            return false;
    }
    CAIRacerView *ow = (CAIRacerView *)b->m_owner;
    int mode = ow->m_2450;
    float minSpeed = g_k3A2928;
    if (mode == 1)
        minSpeed = 60.0f;
    if (minSpeed > g_slotCars[((CAIRacerView *)b->m_target)->m_slot].car->velocity.w * g_k38994C)
        return false;
    if (mode == 0 && AIOwner(b->m_target)->m_11ee)
        return false;
    if (((CAIRacerView *)b->m_owner)->m_2444 * 1.1f > b->m_38)
        return false;
    return true;
}

// FUNCTION: 0x0016a7d0?UpdateGaps@CAIBehaviour@@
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
