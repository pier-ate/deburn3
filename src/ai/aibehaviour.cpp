// CAIBehaviour: how an AI driver attacks. It picks a racer, steers out and slams into it, or blocks it, then cools down;
// also the headlight flashing. Many names are placeholders.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "ai/aigaps.h"
#include "ai/aituning.h"
#include "core/rdataconst.h"
#include "audio/sound3d.h"             // g_slotCars
#include "core/maths.h"
#include "ai/airoad.h"                // g_vecUp
#include "debug/entitymgr.h"           // g_worldTime
#include "ai/aicar.h"
#include "ai/aibehaviour.h"
#include "game/racers.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krTargetGapShare = 0.5f;
const float krLapGapLead     = 3.0f;
const float krFlashFirstTime = 0.05f;
const float krFlashRange     = 25.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
extern const unsigned g_flashPatterns[16] = {            // 0x003A2638
    0x1d4e8e27, 0xf680bd1d, 0xa0e08104, 0xfe78fe7d, 0x8d275659, 0xaa48e76f, 0x968cd67, 0xa2a80144, 0xf079ceff,
    0xa6024301, 0xd3b84fbb, 0xa35973df, 0xace24141, 0x12094208, 0xff387e00, 0xa5434220,
};
inline float UnplacedConstants465(float r) { return r * krFlashFirstTime + r * krFlashRange; }

// The owner/target racer fields CAIBehaviour::Update reads (see ai/aigaps.h's CAIRacerView; these are the ones
// it does not have). The owner's matrix rows are right (+0x10), up (+0x20), at (+0x30), position (+0x40).
struct CAIUpdCar { char pad00[0xBC]; float m_speed; };               // +0xBC
struct CAIUpdOwner
{
    char       pad00[0x10];
    CVec4      m_row[4];                // +0x10
    char       pad50[0x10DC - 0x50];
    float      m_time;                  // +0x10DC
    char       pad10E0[0x134C - 0x10E0];
    int        m_raceState;                  // +0x134C
    char       pad1350[0x15E0 - 0x1350];
    float      m_lastHitTimes[8];               // +0x15E0 per racer slot
    char       pad1600[0x1920 - 0x1600];
    int        m_kind;                  // +0x1920
    char       pad1924[0x1BF1 - 0x1924];
    char       m_1bf1;                  // +0x1BF1
    char       pad1BF2[0x23E0 - 0x1BF2];
    float      m_aggression;                  // +0x23E0
    char       pad23E4[0x2440 - 0x23E4];
    CAIUpdCar *m_car;                   // +0x2440
    char       pad2444[0x2450 - 0x2444];
    int        m_attackMode;                  // +0x2450
};
struct CAIUpdTarget
{
    char       pad00[0x40];
    CVec4      m_pos;                   // +0x40
    char       pad50[0x18FA - 0x50];
    bool       m_crashing;                  // +0x18FA
    char       pad18FB[0x19BC - 0x18FB];
    signed char m_slot;                 // +0x19BC
};

#define OWN ((CAIUpdOwner *)m_owner)

// Everything about the attack cleared (the state is 5, cooling down). The owner is read before the timer is set.
static __forceinline void ClearAttack(CAIBehaviour *b, CAIUpdOwner *owner)
{
    b->m_aimAtTarget = false;
    owner->m_1bf1 = 0;
    b->m_attacking = false;
    b->m_matchSpeed = false;
    b->m_target = 0;
    b->m_sideGap = 0.0f;
    b->m_aheadGap = 0.0f;
    b->m_linedUp = false;
    b->m_canBlock = false;
    b->m_canMatchSpeed = false;
}
// Ends the task: state 5 (cooling down) for `dur` seconds (-1: no end time).
static __forceinline void BeginCoolDown(CAIBehaviour *b, float dur)
{
    CAIUpdOwner *owner = (CAIUpdOwner *)b->m_owner;
    b->m_state = 5;
    b->m_startTime = g_worldTime;
    if (dur != -1.0f)
        b->m_endTime = b->m_startTime + dur;
    else
        b->m_endTime = -1.0f;
    ClearAttack(b, owner);
}
// How long to wait between two attacks.
static __forceinline float WaitTime(CAIBehaviour *b)
{
    return ((CAIUpdOwner *)b->m_owner)->m_aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
}
// Whether the behaviour keeps its target and only waits a second (state 2) in place of cooling down for `dur`.
static __forceinline bool KeepsTarget(CAIBehaviour *b, float dur)
{
    return (dur < 0.1f || ((CAIUpdOwner *)b->m_owner)->m_attackMode != 0) && b->m_target && !((CAIUpdTarget *)b->m_target)->m_crashing;
}
// The steer-out step the states 1 and 2 share when the target is still lined up (m_linedUp): a long wait since the last
// steer (m_sideGap > 2.5) goes straight to the slam (returns true), otherwise it enters state 3 with `dur` its time.
static __forceinline bool SteerOutGoesToSlam(CAIBehaviour *b, float &dur)
{
    if (b->m_sideGap > 2.5f)
        return true;
    dur = g_aiTuning.m_steerOutTimeSeconds;
    b->m_state = 3;
    return false;
}
// The state machine: runs the attack / block state (0 idle, 1 pick, 2 wait, 3/4 steer out and slam, 5 cooling down, 6 steer
// in, 7 line up). `expired` = the state's time is over. Returns true if the task is running whatever the local racers did.
static __forceinline bool UpdateState(CAIBehaviour *b, bool expired)
{
    float dur;
    switch (b->m_state) {
    case 0:
        b->m_aimAtTarget = false;
        if (AIBehaviour_PickTarget(b)) {
            b->m_attacking = true;
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            b->m_state = 1;
            goto setTimer;
        }
        return false;
    case 1:
        if (b->TryAttack())
            return true;
        b->m_matchSpeed = b->m_canMatchSpeed;
        if (b->m_linedUp) {
            if (SteerOutGoesToSlam(b, dur))
                goto slam;
            goto setTimer;
        }
        if (AIBehaviour_StartPass(b) && AIBehaviour_SimilarProgress(b)) {
            float mn = g_aiTuning.m_minTimeTryBlockSeconds;
            dur = (g_aiTuning.m_maxTimeTryBlockSeconds - mn) * ((CAIUpdOwner *)b->m_owner)->m_aggression + mn;
            b->m_state = 7;
            goto setTimer;
        }
        return false;
    case 2:
        if (b->TryAttack())
            return true;
        b->m_matchSpeed = b->m_canMatchSpeed;
        if (!expired) {
            if (b->m_linedUp) {
                if (SteerOutGoesToSlam(b, dur))
                    goto slam;
                goto setTimer;
            }
            AIBehaviour_StartPass(b);
            return false;
        } else {
            if (b->m_linedUp) {
                if (SteerOutGoesToSlam(b, dur))
                    goto slam;
                goto setTimer;
            }
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait))
                goto waitAgain;
            // BeginCoolDown must be written out here: with the helper the code is laid out differently.
            CAIUpdOwner *owner = (CAIUpdOwner *)b->m_owner;
            b->m_state = 5;
            b->m_startTime = g_worldTime;
            if (wait != -1.0f) {
                // ONLY-MATCHING: the volatile read is the only form found that adds in the game's order here.
                b->m_endTime = *(MATCH_VOLATILE float *)&b->m_startTime + wait;
            } else {
                b->m_endTime = -1.0f;
            }
            ClearAttack(b, owner);
            return false;
        }
    case 3:
        b->m_matchSpeed = b->m_canMatchSpeed;
        if (expired) {
            *((char *)g_slotCars[((CAIUpdTarget *)b->m_target)->m_slot].car + 0x153d) = 0;
        slam:
            dur = g_aiTuning.m_slamTimeSeconds;
            b->m_state = 4;
        setTimer:
            b->m_timer.Set(dur);
        } else {
            CAIUpdOwner *owner = (CAIUpdOwner *)b->m_owner;
            CVec4 *row = owner->m_row;
            CVec4 d;
            d.v = _mm_sub_ps(owner->m_row[3].v, ((CAIUpdTarget *)b->m_target)->m_pos.v);
            // The side the owner is on (+-1): the sign bit put on 1.0f. The volatile union must stay.
            MATCH_VOLATILE union { float f; unsigned u; } s;
            s.f = d.Dot(row[0]);
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            float side = s.f;
            b->m_side = side;
            CVec4 pos;
            pos.v = _mm_add_ps(row[3].v, (row[2] * (owner->m_car->m_speed * 0.15f)).v);
            pos.v = _mm_add_ps(pos.v, ((row[0] * g_aiTuning.m_steerOutDistanceMeters) * side).v);
            b->m_aimPoint = pos;
            b->m_aimAtTarget = AIBehaviour_CanOvertake(0, b);
        }
        return false;
    case 4:
        b->m_matchSpeed = true;
        ((CAIUpdOwner *)b->m_owner)->m_1bf1 = 1;
        if (expired) {
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait))
                goto waitAgain;
            BeginCoolDown(b, wait);
        } else {
            AIBehaviour_Steer(b);
        }
        return false;
    case 6:
        b->m_matchSpeed = false;
        if (expired) {
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait)) {
            waitAgain:
                b->m_state = 2;
                b->m_startTime = g_worldTime;
                b->m_endTime = b->m_startTime + 1.0f;
            } else {
                BeginCoolDown(b, wait);
            }
        } else {
            CAIUpdOwner *owner = (CAIUpdOwner *)b->m_owner;
            CVec4 *row = owner->m_row;
            MATCH_VOLATILE union { float f; unsigned u; } s;
            s.f = 0.0f - b->m_side;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            CVec4 pos;
            pos.v = _mm_add_ps(row[3].v, (row[2] * (owner->m_car->m_speed * 0.15f)).v);
            float side = s.f;
            pos.v = _mm_add_ps(pos.v, ((row[0] * g_aiTuning.m_steerOutDistanceMeters) * side).v);
            b->m_aimPoint = pos;
            b->m_aimAtTarget = AIBehaviour_CanOvertake(0, b);
        }
        return false;
    case 7:
        b->m_matchSpeed = false;
        b->m_attacking = true;
        if (b->TryAttack())
            return true;
        if (expired || !AIBehaviour_AimAtTarget(b)) {
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            b->m_state = 1;
        } else {
            if (!b->m_linedUp)
                return true;
            if (b->m_sideGap > 1.0f) {
                dur = g_aiTuning.m_slamTimeSeconds;
                b->m_state = 4;
            } else {
                dur = g_aiTuning.m_steerOutTimeSeconds;
                b->m_state = 3;
            }
        }
        b->m_startTime = g_worldTime;
        if (dur != -1.0f)
            b->m_endTime = dur + b->m_startTime;
        else
            b->m_endTime = -1.0f;
        return true;
    case 5:                                 // must be the last case (the order of the code)
        if (expired)
            AIBehaviour_End(b);
        return false;
    }
    return true;                            // any other state
}
static __forceinline void SetRunning(CAIBehaviour *b, bool running)
{
    if (running)
        b->m_23 = true;
    else
        b->m_23 = false;
    b->m_hit = false;
}

// FUNCTION: 0x00169540 ?Update@CAIBehaviour@@QAEXXZ
// The behaviour's per-frame update, called by the planner's update (0x17607E): runs the attack/block state machine
// (UpdateState) on the owner racer and sets m_23 (task running) / m_hit.
void CAIBehaviour::Update()
{
    if ((OWN->m_kind == 0 && OWN->m_raceState != 3) || OWN->m_raceState == 0) {
        m_aimAtTarget = false;
        m_hit = false;
        return;
    }
    UpdateFlash();
    bool flag = false;
    if (m_endTime != -1.0f && m_endTime <= g_worldTime)
        flag = true;
    if (m_target && ((CAIUpdTarget *)m_target)->m_crashing) {
        CAIUpdOwner *owner = OWN;
        float dur = WaitTime(this);
        m_state = 5;
        m_timer.Set(dur);
        ClearAttack(this, owner);
    }
    UpdateGaps();
    if (UpdateState(this, flag)) {
        SetRunning(this, true);
        return;
    }
    // Running while a local racer hit something not long ago.
    flag = false;
    if (g_raceState.numLocal > 0) {
        CRacer *r = g_raceState.racerPool;
        CAIUpdOwner *owner = (CAIUpdOwner *)m_owner;
        for (int n = g_raceState.numLocal; n != 0; n--, r++) {
            float v = owner->m_lastHitTimes[((CAIUpdTarget *)r)->m_slot] + g_aiTuning.m_longAfterHittingSomethingDisableImmunity;
            if (v > owner->m_time)
                flag = true;
        }
    }
    SetRunning(this, flag);
}
#undef OWN

// FUNCTION: 0x00169bd0
// Picks the racer a new AI attack will target: the local racer with the smallest gap to the
// owner, if it is within the attack distance window and fast enough. Returns false if none.
bool AIBehaviour_PickTarget(CAIBehaviour *behaviour)
{
    CAIRacerView *owner = (CAIRacerView *)behaviour->m_owner;
    CRacer *candidate = 0;
    behaviour->m_target = candidate;
    if (owner->m_aggression < g_aiTuning.m_minAggressionAttacking)
        return false;
    if (g_raceState.numLocal == 1) {
        candidate = &g_raceState.racerPool[0];
    } else {
        float bestGap = 3.4028235e+38f;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            CAIRacerView *racerView = (CAIRacerView *)racer;
            int slot = racerView->m_slot;
            CAIRacerView *ownerView = (CAIRacerView *)behaviour->m_owner;
            if (racer != (CRacer *)ownerView && Abs(((CAIRacerView *)behaviour->m_owner)->m_gaps[slot]) <= bestGap && !racerView->m_crashing) {
                candidate = racer;
                bestGap = Abs(((CAIRacerView *)behaviour->m_owner)->m_gaps[slot]);
            }
        }
        if (bestGap > 50.0f) {
            if (g_raceState.numLocal == 0)
                return false;
            candidate = &g_raceState.racerPool[*((signed char *)((CAIRacerView *)behaviour->m_owner)->m_car + 0x1554)];
        }
    }
    if (!candidate)
        return false;
    CAIRacerView *candidateView = (CAIRacerView *)candidate;
    if (candidate == (CRacer *)behaviour->m_owner || (candidateView->m_kind == 0 && candidateView->m_aiControlled))
        return false;
    if (((CAIRacerView *)behaviour->m_owner)->m_attackMode == 0) {
        float targetLap = candidate->progress.LapDistance();
        float ownerLap = ((CRacer *)behaviour->m_owner)->progress.LapDistance();
        float gap = targetLap - ownerLap;
        if (gap > g_aiTuning.m_maxDistanceApartBeginAttackingBehind)
            return false;
        if (0.0f - g_aiTuning.m_maxDistanceApartBeginAttackingAhead > gap)
            return false;
        if (g_slotCars[candidateView->m_slot].car->velocity.w * g_k38994C < g_aiTuning.m_minTargetSpeedConsiderAttackingMph)
            return false;
    }
    behaviour->m_target = candidate;
    behaviour->UpdateGaps();
    return true;
}

// The game calls CVec4::Dot (0x13C60) out of line here but expands AbsInt: only this wrapper may stand under inline_depth(0).
#pragma inline_depth(0)
static __forceinline float Check169D70Dot(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// FUNCTION: 0x00169d70
// Is the target fast enough, not much faster than the owner, close ahead or behind, and the owner driving along the lane?
// (m_linedUp, UpdateGaps)
bool IsLinedUp(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    // ONLY-MATCHING: the ternary's arms are equal; it only makes the compiler choose other registers.
    float tv = (b->m_target ? g_slotCars[((CAIRacerView *)b->m_target)->m_slot].car
                            : g_slotCars[((CAIRacerView *)b->m_target)->m_slot].car)->velocity.w * g_k38994C;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tv)
        return false;
    // The game takes AbsInt of the 0/1 result, not of the speed difference (probably a misplaced bracket in the original):
    // so a target that is much slower passes.
    int flag = tv - g_slotCars[((CAIRacerView *)b->m_owner)->m_slot].car->velocity.w * g_k38994C
        > g_aiTuning.m_maxDifferenceSpeedsMPH ? 1 : 0;
    if (AbsInt(flag))
        return false;
    float gap = b->m_aheadGap;
    bool close;
    if (!(gap < 0.0f))
        close = g_aiTuning.m_maxDistanceBetweenCarsAheadMeters > gap;
    else {
        close = 0.0f - gap < ((CAIRacerView *)b->m_owner)->m_carLength * krTargetGapShare;
    }
    if (!close)
        return false;
    CAIRacerView *ow = (CAIRacerView *)b->m_owner;
    float dot = Check169D70Dot(*(CVec4 *)((char *)ow + 0x30), *(CVec4 *)((char *)ow + 0x18E0));
    if (g_aiTuning.m_maxCosAngleOffLaneStop > dot)
        return false;
    if (b->m_sideGap > 10.0f)
        return false;
    return true;
}

// FUNCTION: 0x00169e80
// The slam's steering (state 4): when flagged (m_hit) it steers back in (state 6); while the target is still on the same side
// and lined up it aims just ahead of it; otherwise it waits (state 2) or cools down (state 5).
void AIBehaviour_Steer(CAIBehaviour *b)
{
    CAIRacerView *o = (CAIRacerView *) b->m_owner;
    CSlotCar *car = g_slotCars[o->m_slot].car;
    float dur;
    if (b->m_hit) {
        dur = g_aiTuning.m_steerOutTimeSeconds;
        b->m_state = 6;
        b->m_startTime = g_worldTime;
        if (dur != -1.0f) {
            b->m_endTime = dur + b->m_startTime;
        } else {
            b->m_endTime = -1.0f;
        }
        b->m_side = 0.0f - b->m_side;
        b->m_attacking = false;
        b->m_matchSpeed = false;
        b->m_target = 0;
        b->m_sideGap = 0.0f;
        b->m_aheadGap = 0.0f;
        b->m_linedUp = false;
        b->m_canBlock = false;
        b->m_canMatchSpeed = false;
        return;
    }
    CAIRacerView *t = (CAIRacerView *) b->m_target;
    CVec4 d = Vec4Sub(*(CVec4 *)((char *) o + 0x40), *(CVec4 *)((char *) t + 0x40));   // must go through Vec4Sub
    float side = d.Dot(*(CVec4 *)((char *) o + 0x10));
    float cur = b->m_side;
    MATCH_VOLATILE union { float f; unsigned int u; } s;   // must be one volatile union for both signs, as in 0x16A4E0
    s.f = cur;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    float sc = s.f;
    s.f = side;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    float ss = s.f;
    if (sc != ss) {
        dur = o->m_aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        if ((dur < 0.1f || o->m_attackMode != 0) && b->m_target && !((CAIRacerView *) b->m_target)->m_crashing) {
            b->m_state = 2;
            b->m_startTime = g_worldTime;
            b->m_endTime = b->m_startTime + 1.0f;
            return;
        }
    } else if (!b->m_linedUp) {
        if (t->m_kind != 1) {
            b->m_state = 2;
            b->m_startTime = g_worldTime;
            b->m_endTime = b->m_startTime + 1.0f;
            return;
        }
        dur = o->m_aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
    } else {
        float s = car->velocity.w * 0.1f;
        b->m_aimPoint.v = _mm_add_ps(((CVec4 *)((char *) t + 0x40))->v, _mm_mul_ps(((CVec4 *)((char *) t + 0x30))->v, _mm_load1_ps(&s)));
        b->m_aimAtTarget = AIBehaviour_CanOvertake(0, b);
        return;
    }
    b->m_state = 5;
    b->m_startTime = g_worldTime;
    // ONLY-MATCHING: the clearing must stand in both arms, the first behind a BLOCK_BORDER.
    if (dur != -1.0f) {
        b->m_endTime = dur + b->m_startTime;
        BLOCK_BORDER(cleared)
        ClearAttack(b, (CAIUpdOwner *)o);
        return;
    }
    b->m_endTime = -1.0f;
    ClearAttack(b, (CAIUpdOwner *)o);
}

// FUNCTION: 0x0016a0a0
// Starts a pass on the target: gives up (state 5, returns false) if the target is too slow, otherwise aims beside it,
// well ahead, and records the side the owner is on (m_side).
bool AIBehaviour_StartPass(CAIBehaviour *b)
{
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    CSlotCar *oc = g_slotCars[o->m_slot].car;
    CSlotCar *tc = g_slotCars[t->m_slot].car;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tc->velocity.w * g_k38994C) {
        float dur = o->m_aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        b->m_state = 5;
        b->m_startTime = g_worldTime;
        float end = -1.0f;
        if (dur != -1.0f)
            end = b->m_startTime;
        if (dur != -1.0f)
            end += dur;
        b->m_aimAtTarget = false;
        b->m_endTime = end;
        o->m_1bf1 = 0;
        b->m_attacking = false;
        b->m_matchSpeed = false;
        b->m_target = 0;
        b->m_linedUp = false;
        b->m_canBlock = false;
        b->m_canMatchSpeed = false;
        b->m_sideGap = 0.0f;
        b->m_aheadGap = 0.0f;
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
    union { float f; unsigned u; } s;
    s.f = b->m_side;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    // The side vector: up x the target's heading. The order of the shuffles must stay.
    __m128 b1 = _mm_shuffle_ps(((CVec4 *)((char *)t + 0x18E0))->v, ((CVec4 *)((char *)t + 0x18E0))->v, 0xD2);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    __m128 a1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xC9);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    CVec4 side;
    side.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    CVec4 cr = side * s.f;
    b->m_aimPoint = Vec4Add(tp, *(CVec4 *)((char *)o + 0x18E0) * gap);
    b->m_aimPoint += cr * 5.0f;
    bool ov = AIBehaviour_CanOvertake(0, b);
    b->m_aimAtTarget = ov;
    ((CAIRacerView *)b->m_owner)->m_1bf1 = ov;
    b->m_side = d.Dot(*(CVec4 *)((char *)b->m_owner + 0x10));
    return true;
}

// FUNCTION: 0x0016a310
// Ends the current task: idle again, without a target or an end time.
void AIBehaviour_End(CAIBehaviour *b)
{
    b->m_state = 0;
    b->m_startTime = g_worldTime;
    b->m_endTime = -1.0f;
    b->m_aimAtTarget = false;
    b->m_attacking = false;
    b->m_matchSpeed = false;
    ((CAIRacerView *)b->m_owner)->m_1bf1 = 0;
    b->m_target = 0;
    b->m_sideGap = 0.0f;
    b->m_aheadGap = 0.0f;
    b->m_linedUp = false;
    b->m_canBlock = false;
    b->m_canMatchSpeed = false;
}

// CAIDriver::IsCarFlag1550 (0x171880, aigaps.cpp), which the game expands in 0x16A360.
static __forceinline bool OwnerCarFlag1550(CAIRacerView *o)
{
    if (o->m_car)
        return o->m_car->m_fullPhysics;
    return false;
}

// FUNCTION: 0x0016a360
// May the owner steer for its attack point? Its car's flag m_fullPhysics must be set, more than 2 s must have passed since the time
// m_lastHitTime, and the road there must have no second lane link (0xFF) or m_driftCorner be clear. The if/else must stay.
bool __fastcall AIBehaviour_CanOvertake(int unused, CAIBehaviour *b)
{
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    if (!OwnerCarFlag1550(o)) {
        return false;
    } else {
        CAIRacerBack *r = o->m_self;
        if (r->m_lastHitTime < 0.0f || r->m_lastHitTime + 2.0f < r->m_time) {
            if (((CAIRacerView *)b->m_owner)->m_seg->m_array->m_recs[((CAIRacerView *)b->m_owner)->m_node].m_2 == 0xFF)
                return true;
            return o->m_driftCorner ? false : true;
        }
        return false;
    }
}

static __forceinline float SpeedMph(const CSlotCar *car)
{
    return car->velocity.w * g_k38994C;
}

// The target is behind the owner by less than the blocking distance and the owner is on a track segment flagged 0xFF.
// The owner must be read through the behaviour at each use.
#define OWNER ((CAIRacerView *)b->m_owner)
static __forceinline bool JustBehind(CAIBehaviour *b)
{
    float d = 0.0f - (((CRacer *)b->m_target)->progress.LapDistance() - ((CRacer *)b->m_owner)->progress.LapDistance());
    if (OWNER->m_carLength + 0.0001f > d)
        return false;
    if (!(d > OWNER->m_carLength + g_aiTuning.m_maxDistanceAheadBlockingMeters))
        // MATCH_VOLATILE: the only form found (ONLY-MATCHING)
        return OWNER->m_seg->m_array->m_recs[*(MATCH_VOLATILE unsigned short *)&OWNER->m_node].m_2 == 0xFF;
    return false;
}
#undef OWNER

// FUNCTION: 0x0016a3e0
// Is the target at a similar speed and just behind (JustBehind)? Then it can be blocked. (m_canBlock, UpdateGaps)
bool AIBehaviour_SimilarProgress(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    CAIRacerView *t = (CAIRacerView *)b->m_target;
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    float dv = SpeedMph(g_slotCars[t->m_slot].car) - SpeedMph(g_slotCars[o->m_slot].car);
    if (Abs(dv) > g_k3A7950)
        return false;
    return JustBehind(b);
}

// FUNCTION: 0x0016a4e0
// Sets the aim point for blocking the target: 15 m or more ahead of it (more the further back it is), moved 1 m sideways
// away from the owner's side, then checks whether the owner may steer there (m_aimAtTarget). False when the target is not just behind.
bool AIBehaviour_AimAtTarget(CAIBehaviour *behaviour)
{
    if (!AIBehaviour_SimilarProgress(behaviour)) {
        return false;
    }
    CAIRacerView *target = (CAIRacerView *) behaviour->m_target;
    CVec4 targetPos;
    targetPos.v = ((CVec4 *)((char *) target + 0x40))->v;
    CAIRacerView *owner = (CAIRacerView *) behaviour->m_owner;
    CVec4 toOwner;
    toOwner.v = _mm_sub_ps(((CVec4 *)((char *) owner + 0x40))->v, targetPos.v);
    toOwner.NormaliseLength();
    MATCH_VOLATILE union { float f; unsigned int u; } sideBits;   // MATCH_VOLATILE: the only form found (ONLY-MATCHING)
    sideBits.f = toOwner.Dot(*(CVec4 *)((char *) owner + 0x10));
    sideBits.u = (sideBits.u & 0xbf800000) | 0x3f800000;
    float side = sideBits.f;
    float lead = (0.0f - ((((CRacer *) target)->progress.LapDistance()) - ((CRacer *) owner)->progress.LapDistance())) / (owner->m_carLength + g_aiTuning.m_maxDistanceAheadBlockingMeters);
    lead *= 15.0f;
    lead += 15.0f;
    CVec4 aim;
    aim.v = _mm_add_ps(targetPos.v, (*(CVec4 *)((char *) target + 0x30) * lead).v);
    behaviour->m_aimPoint = aim;
    behaviour->m_aimPoint += *(CVec4 *)((char *) behaviour->m_target + 0x10) * (0.0f - side);
    behaviour->m_aimAtTarget = AIBehaviour_CanOvertake(0, behaviour);
    return true;
}

// FUNCTION: 0x0016a620
// May the owner match the target's speed to stay beside it ("sticky speed")? Close in lap distance, at a similar speed,
// the target fast enough and not too near sideways. (m_canMatchSpeed, UpdateGaps)
bool CanMatchSpeed(CAIBehaviour *behaviour)
{
    if (!behaviour->m_target)
        return false;
    CAIRacerView *owner = (CAIRacerView *)behaviour->m_owner;
    if (owner->m_catchupOver)
        return false;
    CRaceProgress *ownerProgress = &((CRacer *)owner)->progress;
    CAIRacerBack *back = owner->m_self;
    if (!(back->m_lastHitTime < 0.0f || back->m_lastHitTime + krLapGapLead < back->m_time))
        return false;
    float maxLapGap = 40.0f;
    if (owner->m_attackMode != 1)
        maxLapGap = g_aiTuning.m_maximumDistanceFromPlayerStickySpeed;
    maxLapGap = (maxLapGap - krLapGapLead) * owner->m_aggression + krLapGapLead;
    float ownerLap = ownerProgress->LapDistance();
    float targetLap = ((CRacer *)behaviour->m_target)->progress.LapDistance();
    if (Abs(ownerLap - targetLap) > maxLapGap)
        return false;
    if (!behaviour->m_matchSpeed && ((CAIRacerView *)behaviour->m_owner)->m_attackMode != 1) {
        float speedDiff = g_slotCars[((CAIRacerView *)behaviour->m_owner)->m_slot].car->velocity.w * g_k38994C
                 - g_slotCars[((CAIRacerView *)behaviour->m_target)->m_slot].car->velocity.w * g_k38994C;
        if (Abs(speedDiff) > g_aiTuning.m_maximumDiffenceSpeedsStickySpeedMatching)
            return false;
    }
    CAIRacerView *ownerView = (CAIRacerView *)behaviour->m_owner;
    int mode = ownerView->m_attackMode;
    float minSpeed = g_k3A2928;
    if (mode == 1)
        minSpeed = 60.0f;
    if (minSpeed > g_slotCars[((CAIRacerView *)behaviour->m_target)->m_slot].car->velocity.w * g_k38994C)
        return false;
    if (mode == 0 && AIOwner(behaviour->m_target)->m_boosting)
        return false;
    if (((CAIRacerView *)behaviour->m_owner)->m_carWidth * 1.1f > behaviour->m_sideGap)
        return false;
    return true;
}

// FUNCTION: 0x0016a7d0?UpdateGaps@CAIBehaviour@@
// The distances to the target (m_sideGap sideways, m_aheadGap ahead) and what they allow; all zero without a target.
void CAIBehaviour::UpdateGaps()
{
    if (m_target) {
        m_sideGap = CarGapOther((const CCarEntity *)m_owner, (const CCarEntity *)m_target);
        m_aheadGap = CarGapAhead((const CCarEntity *)m_owner, (const CCarEntity *)m_target);
        m_linedUp = IsLinedUp(this);
        m_canBlock = AIBehaviour_SimilarProgress(this);
        m_canMatchSpeed = CanMatchSpeed(this);
    } else {
        m_sideGap = 0.0f;
        m_aheadGap = 0.0f;
        m_linedUp = false;
        m_canBlock = false;
        m_canMatchSpeed = false;
    }
}

// Flash patterns (one bit per 0.05 s), handed out in turn.
extern const unsigned g_flashPatterns[16];     // 0x003A2638
extern int g_nextFlashPattern;                  // 0x004A1E24

// FUNCTION: 0x0016a830
// Starts flashing the lights for 0.5 to 3 s. Mode 1 (both callers) does so half the time, mode 0 one time in ten, any other
// mode always.
void CAIBehaviour::StartFlash(int mode)
{
    if (m_flashing)
        return;
    if (m_flashTime > 0.0f)
        return;
    if (mode == 1) {
        if (g_aiRandom.Float() < 0.5f)
            return;
    } else if (mode == 0) {
        if (g_aiRandom.Float() < g_k3A69C4)
            return;
    }
    unsigned pattern = g_flashPatterns[g_nextFlashPattern];
    g_nextFlashPattern = (g_nextFlashPattern + 1) & 15;
    float time = 0.5f + (g_aiRandom.Float() * 2.5f);
    m_flashPattern = pattern;
    m_flashStep = g_k3A69BC;
    m_flashing = true;
    m_flashTime = time;
}

// FUNCTION: 0x0016a8c0
// Steps the pattern; when the flashing ends, waits 25 s before the next. The rotation must stay three statements.
void CAIBehaviour::UpdateFlash()
{
    m_owner->m_flash = false;
    m_flashTime -= g_frameTime;
    if (m_flashTime <= 0.0f) {
        if (!m_flashing) {
            m_flashTime = 0.0f;
        } else {
            m_flashTime = 25.0f;
            m_flashing = false;
        }
    } else if (m_flashing) {
        m_flashStep -= g_frameTime;
        if (m_flashStep <= 0.0f) {
            m_flashStep += g_k3A69BC;
            unsigned bit = m_flashPattern & 1;
            m_flashPattern >>= 1;
            m_flashPattern |= bit << 31;
        }
        if (m_flashPattern & 1)
            m_owner->m_flash = true;
    }
}

// FUNCTION: 0x0016a950
// Starts an attack on the owner's target racer if it is AI-driven:
// steer out (state 3) or, when already alongside, slam (state 4).
bool CAIBehaviour::TryAttack()
{
    CAIOwner *owner = m_owner;
    if (owner->m_attackMode == 0 && owner->m_target != -1) {
        CRacer *target = g_raceState.racers[owner->m_target];
        if (target && target->progress.kind == 1) {
            m_target = target;
            UpdateGaps();
            m_linedUp = true;
            float duration;
            if (m_sideGap > 1.0f) {
                duration = g_aiTuning.m_slamTimeSeconds;
                m_state = 4;
            } else {
                duration = g_aiTuning.m_steerOutTimeSeconds;
                m_state = 3;
            }
            m_startTime = g_worldTime;
            if (duration != -1.0f)
                m_endTime = m_startTime + duration;
            else
                m_endTime = -1.0f;
            return true;
        }
    }
    return false;
}

// ==== data this file owns ====
int g_nextFlashPattern = 0;                              // 0x004A1E24
// ==== end of data ====
