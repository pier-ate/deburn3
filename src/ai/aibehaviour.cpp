// CAIBehaviour: how an AI driver attacks. It picks a racer, steers out and slams into it, or blocks it, then cools down;
// also how it sounds its horn. The start is in aibehaviourstart.cpp.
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
#include "world/entitymgr.h"           // g_worldTime
#include "ai/cargap.h"
#include "ai/aibehaviour.h"
#include "ai/aiplanner.h"
#include "ai/b3aidriver.h"
#include "game/racers.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krTargetGapShare = 0.5f;
const float krLapGapLead     = 3.0f;
const float krFlashFirstTime = 0.05f;
const float krFlashRange     = 25.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
extern const unsigned g_hornPatterns[16] = {            // 0x003A2638
    0x1d4e8e27, 0xf680bd1d, 0xa0e08104, 0xfe78fe7d, 0x8d275659, 0xaa48e76f, 0x968cd67, 0xa2a80144, 0xf079ceff,
    0xa6024301, 0xd3b84fbb, 0xa35973df, 0xace24141, 0x12094208, 0xff387e00, 0xa5434220,
};
inline float UnplacedConstants465(float r) { return r * krFlashFirstTime + r * krFlashRange; }

// Everything about the attack cleared (the state is "cooling down"). The owner is read before the timer is set.
static __forceinline void ClearAttack(CAIBehaviour *b, CRacer *owner)
{
    b->m_aimAtTarget = false;
    owner->progress.Planner().m_restrictedAllowed = 0;
    b->m_attacking = false;
    b->m_matchSpeed = false;
    b->m_target = 0;
    b->m_sideGap = 0.0f;
    b->m_aheadGap = 0.0f;
    b->m_linedUp = false;
    b->m_canBlock = false;
    b->m_canMatchSpeed = false;
}
// Ends the attack: cools down for `dur` seconds (-1: no end time).
static __forceinline void BeginCoolDown(CAIBehaviour *b, float dur)
{
    CRacer *owner = b->m_owner;
    b->m_state = ATTACKSTATE_COOL_DOWN;
    b->m_startTime = g_worldTime;
    if (dur != -1.0f)
        b->m_endTime = b->m_startTime + dur;
    else
        b->m_endTime = -1.0f;
    ClearAttack(b, owner);
}
// How long to wait between two attacks: up to 2 s, and the more aggressive the driver, the longer (probably a mistake of the
// original: nothing reads the tuning's shortest wait, m_minTimeWaitBetweenAttacksSeconds).
static __forceinline float WaitTime(CAIBehaviour *b)
{
    return b->m_owner->progress.aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
}
// Whether the behaviour keeps its target and only waits a second in place of cooling down for `dur`.
static __forceinline bool KeepsTarget(CAIBehaviour *b, float dur)
{
    return (dur < 0.1f || b->m_owner->progress.attackMode != AIMODE_NORMAL) && b->m_target && !b->m_target->progress.crashing;
}
// The steer-out step that approaching and waiting share when the target is still lined up (m_linedUp): already more than slamGap
// beside it (m_sideGap, metres) it goes straight to the slam (returns true), otherwise it steers out for `dur`. slamGap must stay a
// parameter: this function is generated early, and its 2.5 would be the one that the program reads, not score/boostfx.cpp's.
static __forceinline bool SteerOutGoesToSlam(CAIBehaviour *b, float slamGap, float &dur)
{
    if (b->m_sideGap > slamGap)
        return true;
    dur = g_aiTuning.m_steerOutTimeSeconds;
    b->m_state = ATTACKSTATE_STEER_OUT;
    return false;
}
// The state machine: runs the attack (EAttackState). `expired` = the state's time is over. Returns true if the car may crash into
// things now whatever the players did (m_mayHitThings): while it blocks, and when it starts on another AI driver's car.
static __forceinline bool UpdateState(CAIBehaviour *b, bool expired)
{
    float dur;
    switch (b->m_state) {
    case ATTACKSTATE_IDLE:
        b->m_aimAtTarget = false;
        if (AIBehaviour_PickTarget(b)) {
            b->m_attacking = true;
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            b->m_state = ATTACKSTATE_APPROACH;
            goto setTimer;
        }
        return false;
    case ATTACKSTATE_APPROACH:
        if (b->TryAttack())
            return true;
        b->m_matchSpeed = b->m_canMatchSpeed;
        if (b->m_linedUp) {
            if (SteerOutGoesToSlam(b, 2.5f, dur))
                goto slam;
            goto setTimer;
        }
        if (AIBehaviour_StartPass(b) && AIBehaviour_SimilarProgress(b)) {
            float mn = g_aiTuning.m_minTimeTryBlockSeconds;
            dur = (g_aiTuning.m_maxTimeTryBlockSeconds - mn) * b->m_owner->progress.aggression + mn;
            b->m_state = ATTACKSTATE_BLOCK;
            goto setTimer;
        }
        return false;
    case ATTACKSTATE_WAIT:
        if (b->TryAttack())
            return true;
        b->m_matchSpeed = b->m_canMatchSpeed;
        if (!expired) {
            if (b->m_linedUp) {
                if (SteerOutGoesToSlam(b, 2.5f, dur))
                    goto slam;
                goto setTimer;
            }
            AIBehaviour_StartPass(b);
            return false;
        } else {
            if (b->m_linedUp) {
                if (SteerOutGoesToSlam(b, 2.5f, dur))
                    goto slam;
                goto setTimer;
            }
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait))
                goto waitAgain;
            // BeginCoolDown must be written out here: with the helper the code is laid out differently.
            CRacer *owner = b->m_owner;
            b->m_state = ATTACKSTATE_COOL_DOWN;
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
    case ATTACKSTATE_STEER_OUT:
        b->m_matchSpeed = b->m_canMatchSpeed;
        if (expired) {
            g_slotCars[b->m_target->progress.slot].car->m_noSteerDrag = 0;     // no effect: nothing ever sets it
        slam:
            dur = g_aiTuning.m_slamTimeSeconds;
            b->m_state = ATTACKSTATE_SLAM;
        setTimer:
            b->m_timer.Set(dur);
        } else {
            CRacer *owner = b->m_owner;
            CVec4 *row = &owner->Left();       // the rows of the matrix: across (it points to the left), up, at, position
            CVec4 d;
            d.v = _mm_sub_ps(owner->Position().v, b->m_target->Position().v);
            // The side the owner is on (+-1): the sign bit put on 1.0f. The volatile union must stay.
            MATCH_VOLATILE union { float f; unsigned u; } s;
            s.f = d.Dot(row[0]);
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            float side = s.f;
            b->m_side = side;
            CVec4 pos;
            pos.v = _mm_add_ps(row[3].v, (row[2] * (owner->progress.car->m_speed * 0.15f)).v);
            pos.v = _mm_add_ps(pos.v, ((row[0] * g_aiTuning.m_steerOutDistanceMeters) * side).v);
            b->m_aimPoint = pos;
            b->m_aimAtTarget = AIBehaviour_CanAimAtTarget(0, b);
        }
        return false;
    case ATTACKSTATE_SLAM:
        b->m_matchSpeed = true;
        b->m_owner->progress.Planner().m_restrictedAllowed = 1;
        if (expired) {
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait))
                goto waitAgain;
            BeginCoolDown(b, wait);
        } else {
            AIBehaviour_Steer(b);
        }
        return false;
    case ATTACKSTATE_STEER_AWAY:
        b->m_matchSpeed = false;
        if (expired) {
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait)) {
            waitAgain:
                b->m_state = ATTACKSTATE_WAIT;
                b->m_startTime = g_worldTime;
                b->m_endTime = b->m_startTime + 1.0f;
            } else {
                BeginCoolDown(b, wait);
            }
        } else {
            CRacer *owner = b->m_owner;
            CVec4 *row = &owner->Left();
            MATCH_VOLATILE union { float f; unsigned u; } s;
            s.f = 0.0f - b->m_side;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            CVec4 pos;
            pos.v = _mm_add_ps(row[3].v, (row[2] * (owner->progress.car->m_speed * 0.15f)).v);
            float side = s.f;
            pos.v = _mm_add_ps(pos.v, ((row[0] * g_aiTuning.m_steerOutDistanceMeters) * side).v);
            b->m_aimPoint = pos;
            b->m_aimAtTarget = AIBehaviour_CanAimAtTarget(0, b);
        }
        return false;
    case ATTACKSTATE_BLOCK:
        b->m_matchSpeed = false;
        b->m_attacking = true;
        if (b->TryAttack())
            return true;
        if (expired || !AIBehaviour_AimAtTarget(b)) {
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            b->m_state = ATTACKSTATE_APPROACH;
        } else {
            if (!b->m_linedUp)
                return true;
            if (b->m_sideGap > 1.0f) {
                dur = g_aiTuning.m_slamTimeSeconds;
                b->m_state = ATTACKSTATE_SLAM;
            } else {
                dur = g_aiTuning.m_steerOutTimeSeconds;
                b->m_state = ATTACKSTATE_STEER_OUT;
            }
        }
        b->m_startTime = g_worldTime;
        if (dur != -1.0f)
            b->m_endTime = dur + b->m_startTime;
        else
            b->m_endTime = -1.0f;
        return true;
    case ATTACKSTATE_COOL_DOWN:             // must be the last case (the order of the code)
        if (expired)
            AIBehaviour_End(b);
        return false;
    }
    return true;                            // any other state
}
static __forceinline void SetMayHitThings(CAIBehaviour *b, bool running)
{
    if (running)
        b->m_mayHitThings = true;
    else
        b->m_mayHitThings = false;
    b->m_hit = false;
}

// FUNCTION: 0x00169540 ?Update@CAIBehaviour@@QAEXXZ
// The behaviour's per-frame update, called by the planner's update (0x17607E): runs the attack/block state machine
// (UpdateState) on the owner racer and decides whether its car may crash into walls and traffic (m_mayHitThings). Does nothing
// for a player who still races, nor on the start grid. A target that crashes ends the attack.
void CAIBehaviour::Update()
{
    if ((m_owner->progress.kind == RACERKIND_PLAYER && m_owner->progress.state != RACESTATE_FINISHED) ||
        m_owner->progress.state == RACESTATE_ROLLING_START) {
        m_aimAtTarget = false;
        m_hit = false;
        return;
    }
    UpdateHornSignal();
    bool flag = false;                  // is the state's time over? Used again below for "may crash"
    if (m_endTime != -1.0f && m_endTime <= g_worldTime)
        flag = true;
    if (m_target && m_target->progress.crashing) {
        CRacer *owner = m_owner;
        float dur = WaitTime(this);
        m_state = ATTACKSTATE_COOL_DOWN;
        m_timer.Set(dur);
        ClearAttack(this, owner);
    }
    UpdateGaps();
    if (UpdateState(this, flag)) {
        SetMayHitThings(this, true);
        return;
    }
    // Else it may crash only for 3 s after it touched a player's car (g_aiTuning).
    flag = false;
    if (g_raceState.numLocal > 0) {
        CRacer *r = g_raceState.racerPool;
        CRacer *owner = m_owner;
        for (int n = g_raceState.numLocal; n != 0; n--, r++) {
            float v = owner->progress.touchTimes[r->progress.slot] + g_aiTuning.m_longAfterHittingSomethingDisableImmunity;
            if (v > owner->progress.time)
                flag = true;
        }
    }
    SetMayHitThings(this, flag);
}

// FUNCTION: 0x00169bd0
// Picks the racer a new AI attack will target: the only local racer, else the one with the smallest gap to the owner that is not
// crashing, else (none within 50) the one that its car is compared with (m_comparedPlayer). He must be within the attack distance window
// and fast enough (neither is asked in road rage) and not driven by the AI. Returns false if there is none, or if the owner is
// not aggressive enough.
bool AIBehaviour_PickTarget(CAIBehaviour *behaviour)
{
    CRacer *owner = behaviour->m_owner;
    CRacer *candidate = 0;
    behaviour->m_target = candidate;
    if (owner->progress.aggression < g_aiTuning.m_minAggressionAttacking)
        return false;
    if (g_raceState.numLocal == 1) {
        candidate = &g_raceState.racerPool[0];
    } else {
        float bestGap = 3.4028235e+38f;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            int slot = racer->progress.slot;
            if (racer != behaviour->m_owner && Abs(behaviour->m_owner->progress.gaps[slot]) <= bestGap && !racer->progress.crashing) {
                candidate = racer;
                bestGap = Abs(behaviour->m_owner->progress.gaps[slot]);
            }
        }
        if (bestGap > 50.0f) {
            if (g_raceState.numLocal == 0)
                return false;
            candidate = &g_raceState.racerPool[behaviour->m_owner->progress.car->m_comparedPlayer];
        }
    }
    if (!candidate)
        return false;
    if (candidate == behaviour->m_owner || (candidate->progress.kind == RACERKIND_PLAYER && candidate->progress.aiControlled))
        return false;
    if (behaviour->m_owner->progress.attackMode == AIMODE_NORMAL) {
        float targetLap = candidate->progress.LapDistance();
        float ownerLap = behaviour->m_owner->progress.LapDistance();
        float gap = targetLap - ownerLap;
        if (gap > g_aiTuning.m_maxDistanceApartBeginAttackingBehind)
            return false;
        if (0.0f - g_aiTuning.m_maxDistanceApartBeginAttackingAhead > gap)
            return false;
        if (g_slotCars[candidate->progress.slot].car->m_speed * kMpsToMph < g_aiTuning.m_minTargetSpeedConsiderAttackingMph)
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
// Is the target fast enough (60 mph), not much faster than the owner, close (less than 5 m ahead or half a car's length behind, at
// most 10 m to the side), and the owner driving along the lane? (m_linedUp, UpdateGaps)
bool IsLinedUp(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    // ONLY-MATCHING: the ternary's arms are equal; it only makes the compiler choose other registers.
    float tv = (b->m_target ? g_slotCars[b->m_target->progress.slot].car
                            : g_slotCars[b->m_target->progress.slot].car)->m_speed * kMpsToMph;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tv)
        return false;
    // The game takes AbsInt of the 0/1 result, not of the speed difference (probably a misplaced bracket in the original):
    // so a target that is much slower passes.
    int flag = tv - g_slotCars[b->m_owner->progress.slot].car->m_speed * kMpsToMph
        > g_aiTuning.m_maxDifferenceSpeedsMPH ? 1 : 0;
    if (AbsInt(flag))
        return false;
    float gap = b->m_aheadGap;
    bool close;
    if (!(gap < 0.0f))
        close = g_aiTuning.m_maxDistanceBetweenCarsAheadMeters > gap;
    else {
        close = 0.0f - gap < b->m_owner->progress.carLength * krTargetGapShare;
    }
    if (!close)
        return false;
    CRacer *ow = b->m_owner;
    float dot = Check169D70Dot(ow->At(), ow->progress.RoadDirection());
    if (g_aiTuning.m_maxCosAngleOffLaneStop > dot)
        return false;
    if (b->m_sideGap > 10.0f)
        return false;
    return true;
}

// FUNCTION: 0x00169e80
// The slam's steering: once it has hit (m_hit) it steers away again; while the target is still on the same side and lined up
// it aims just ahead of it; otherwise it waits or cools down. The first never happens to an AI driver, probably a mistake of the
// original: 0x1989A0 (score.cpp) sets m_hit only when the racer that slammed is a player.
void AIBehaviour_Steer(CAIBehaviour *b)
{
    CRacer *owner = b->m_owner;
    CCarEntity *car = g_slotCars[owner->progress.slot].car;
    float dur;
    if (b->m_hit) {
        dur = g_aiTuning.m_steerOutTimeSeconds;
        b->m_state = ATTACKSTATE_STEER_AWAY;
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
    // Is the owner still on the side of the target where the slam began? (the signs of the two distances, as +-1)
    CRacer *target = b->m_target;
    CVec4 fromTarget = Vec4Sub(owner->Position(), target->Position());   // must go through Vec4Sub
    float side = fromTarget.Dot(owner->Left());
    float cur = b->m_side;
    MATCH_VOLATILE union { float f; unsigned int u; } signBits;   // must be one volatile union for both signs, as in 0x16A4E0
    signBits.f = cur;
    signBits.u = (signBits.u & 0xbf800000) | 0x3f800000;
    float sideBefore = signBits.f;
    signBits.f = side;
    signBits.u = (signBits.u & 0xbf800000) | 0x3f800000;
    float sideNow = signBits.f;
    if (sideBefore != sideNow) {
        dur = owner->progress.aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        if ((dur < 0.1f || owner->progress.attackMode != AIMODE_NORMAL) && b->m_target && !b->m_target->progress.crashing) {
            b->m_state = ATTACKSTATE_WAIT;
            b->m_startTime = g_worldTime;
            b->m_endTime = b->m_startTime + 1.0f;
            return;
        }
    } else if (!b->m_linedUp) {
        if (target->progress.kind != RACERKIND_AI) {
            b->m_state = ATTACKSTATE_WAIT;
            b->m_startTime = g_worldTime;
            b->m_endTime = b->m_startTime + 1.0f;
            return;
        }
        dur = owner->progress.aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
    } else {
        float lead = car->m_speed * 0.1f;
        b->m_aimPoint.v = _mm_add_ps(target->Position().v, _mm_mul_ps(target->At().v, _mm_load1_ps(&lead)));
        b->m_aimAtTarget = AIBehaviour_CanAimAtTarget(0, b);
        return;
    }
    b->m_state = ATTACKSTATE_COOL_DOWN;
    b->m_startTime = g_worldTime;
    // Give up and cool down. ONLY-MATCHING: the clearing must stand in both arms, the first behind a BLOCK_BORDER.
    if (dur != -1.0f) {
        b->m_endTime = dur + b->m_startTime;
        BLOCK_BORDER(cleared)
        ClearAttack(b, owner);
        return;
    }
    b->m_endTime = -1.0f;
    ClearAttack(b, owner);
}

// FUNCTION: 0x0016a0a0
// Starts a pass on the target: gives up (cools down, returns false) if the target is too slow, otherwise aims beside it,
// well ahead, and records the side the owner is on (m_side).
bool AIBehaviour_StartPass(CAIBehaviour *behaviour)
{
    CRacer *target = behaviour->m_target;
    CRacer *owner = behaviour->m_owner;
    CCarEntity *ownerCar = g_slotCars[owner->progress.slot].car;
    CCarEntity *targetCar = g_slotCars[target->progress.slot].car;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > targetCar->m_speed * kMpsToMph) {
        float dur = owner->progress.aggression * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        behaviour->m_state = ATTACKSTATE_COOL_DOWN;
        behaviour->m_startTime = g_worldTime;
        float end = -1.0f;
        if (dur != -1.0f)
            end = behaviour->m_startTime;
        if (dur != -1.0f)
            end += dur;
        behaviour->m_aimAtTarget = false;
        behaviour->m_endTime = end;
        owner->progress.Planner().m_restrictedAllowed = 0;
        behaviour->m_attacking = false;
        behaviour->m_matchSpeed = false;
        behaviour->m_target = 0;
        behaviour->m_linedUp = false;
        behaviour->m_canBlock = false;
        behaviour->m_canMatchSpeed = false;
        behaviour->m_sideGap = 0.0f;
        behaviour->m_aheadGap = 0.0f;
        return false;
    }
    // Aim 50 m further along the road than the distance between the two cars in a quarter of a second ..
    CVec4 targetPos;
    targetPos.v = target->Position().v;
    CVec4 toOwner;
    toOwner.v = _mm_sub_ps(owner->Position().v, targetPos.v);
    toOwner.NormaliseLength();
    float targetSoon = target->progress.LapDistance() + targetCar->m_speed * 0.25f;
    float ownerSoon = owner->progress.LapDistance() + ownerCar->m_speed * 0.25f;
    float gap = targetSoon - ownerSoon;
    if (gap > 0.0f)
        gap = gap + 50.0f;
    else
        gap = 50.0f - gap;
    // .. and 5 m to the side the owner is on (the sign of m_side, as +-1).
    union { float f; unsigned u; } sideBits;
    sideBits.f = behaviour->m_side;
    sideBits.u = (sideBits.u & 0xbf800000) | 0x3f800000;
    // The side vector: up x the road's direction at the target, to the left. The order of the shuffles must stay.
    __m128 roadZxy = _mm_shuffle_ps(target->progress.RoadDirection().v, target->progress.RoadDirection().v, 0xD2);
    __m128 roadYzx = _mm_shuffle_ps(roadZxy, roadZxy, 0xD2);
    __m128 upYzx = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xC9);
    __m128 upZxy = _mm_shuffle_ps(upYzx, upYzx, 0xC9);
    CVec4 side;
    side.v = _mm_sub_ps(_mm_mul_ps(upYzx, roadZxy), _mm_mul_ps(upZxy, roadYzx));
    CVec4 ownSide = side * sideBits.f;
    behaviour->m_aimPoint = Vec4Add(targetPos, owner->progress.RoadDirection() * gap);
    behaviour->m_aimPoint += ownSide * 5.0f;
    bool canAim = AIBehaviour_CanAimAtTarget(0, behaviour);
    behaviour->m_aimAtTarget = canAim;
    behaviour->m_owner->progress.Planner().m_restrictedAllowed = canAim;
    behaviour->m_side = toOwner.Dot(behaviour->m_owner->Left());
    return true;
}

// FUNCTION: 0x0016a310
// Ends the current task: idle again, without a target or an end time.
void AIBehaviour_End(CAIBehaviour *b)
{
    b->m_state = ATTACKSTATE_IDLE;
    b->m_startTime = g_worldTime;
    b->m_endTime = -1.0f;
    b->m_aimAtTarget = false;
    b->m_attacking = false;
    b->m_matchSpeed = false;
    b->m_owner->progress.Planner().m_restrictedAllowed = 0;
    b->m_target = 0;
    b->m_sideGap = 0.0f;
    b->m_aheadGap = 0.0f;
    b->m_linedUp = false;
    b->m_canBlock = false;
    b->m_canMatchSpeed = false;
}

// CRacer::HasFullPhysics (0x171880, aigaps.cpp), which the game expands in 0x16A360.
static __forceinline bool OwnerHasFullPhysics(CRacer *o)
{
    if (o->progress.car)
        return o->progress.car->m_fullPhysics;
    return false;
}

// FUNCTION: 0x0016a360
// May the owner steer for its attack point? Its car's flag m_fullPhysics must be set, more than 2 s must have passed since it was
// slammed, and the road must not be in a corner, or the car not drift through it. The if/else must stay.
bool __fastcall AIBehaviour_CanAimAtTarget(int unused, CAIBehaviour *b)
{
    CRacer *o = b->m_owner;
    if (!OwnerHasFullPhysics(o)) {
        return false;
    } else {
        CRacer *r = o->progress.racer;
        if (r->progress.slamsTaken.when < 0.0f || r->progress.slamsTaken.when + 2.0f < r->progress.time) {
            if (b->m_owner->progress.roadSegment->Node(b->m_owner->progress.roadNode)->m_corner == 0xFF)
                return true;
            return o->progress.Planner().m_driftCorner ? false : true;
        }
        return false;
    }
}

static __forceinline float SpeedMph(const CCarEntity *car)
{
    return car->m_speed * kMpsToMph;
}

// The target is behind the owner by less than the blocking distance and the owner is not in a corner.
// The owner must be read through the behaviour at each use.
static __forceinline bool JustBehind(CAIBehaviour *b)
{
    float d = 0.0f - (b->m_target->progress.LapDistance() - b->m_owner->progress.LapDistance());
    if (b->m_owner->progress.carLength + 0.0001f > d)
        return false;
    if (!(d > b->m_owner->progress.carLength + g_aiTuning.m_maxDistanceAheadBlockingMeters))
        // MATCH_VOLATILE: the only form found (ONLY-MATCHING); CRoadSeg::Node written out for the same reason.
        return b->m_owner->progress.roadSegment->m_track->m_nodes[*(MATCH_VOLATILE unsigned short *)&b->m_owner->progress.roadNode].m_corner == 0xFF;
    return false;
}

// FUNCTION: 0x0016a3e0
// Is the target at a similar speed and just behind (JustBehind)? Then it can be blocked. (m_canBlock, UpdateGaps)
bool AIBehaviour_SimilarProgress(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    CRacer *t = b->m_target;
    CRacer *o = b->m_owner;
    float dv = SpeedMph(g_slotCars[t->progress.slot].car) - SpeedMph(g_slotCars[o->progress.slot].car);
    if (Abs(dv) > kTwenty)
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
    CRacer *target = behaviour->m_target;
    CVec4 targetPos;
    targetPos.v = target->Position().v;
    CRacer *owner = behaviour->m_owner;
    CVec4 toOwner;
    toOwner.v = _mm_sub_ps(owner->Position().v, targetPos.v);
    toOwner.NormaliseLength();
    MATCH_VOLATILE union { float f; unsigned int u; } sideBits;   // MATCH_VOLATILE: the only form found (ONLY-MATCHING)
    sideBits.f = toOwner.Dot(owner->Left());
    // Keeps the sign bit and puts the bits of 1.0 behind it: side is +1 when the owner is on the target's left, else -1.
    sideBits.u = (sideBits.u & 0xbf800000) | 0x3f800000;
    float side = sideBits.f;
    float lead = (0.0f - (target->progress.LapDistance() - owner->progress.LapDistance())) / (owner->progress.carLength + g_aiTuning.m_maxDistanceAheadBlockingMeters);
    lead *= 15.0f;
    lead += 15.0f;
    CVec4 aim;
    aim.v = _mm_add_ps(targetPos.v, (target->At() * lead).v);
    behaviour->m_aimPoint = aim;
    behaviour->m_aimPoint += behaviour->m_target->Left() * (0.0f - side);
    behaviour->m_aimAtTarget = AIBehaviour_CanAimAtTarget(0, behaviour);
    return true;
}

// FUNCTION: 0x0016a620
// May the owner match the target's speed to stay beside it ("sticky speed")? Close in lap distance (3 m, up to 10 for the most
// aggressive driver, 40 in road rage), at a similar speed when it begins (in a race), the target fast enough, not too near
// sideways and (in a race) not boosting. Not within 3 s of being slammed, nor after the catching up is over. (m_canMatchSpeed,
// UpdateGaps)
bool CanMatchSpeed(CAIBehaviour *behaviour)
{
    if (!behaviour->m_target)
        return false;
    CRacer *owner = behaviour->m_owner;
    if (owner->progress.Driver().m_catchupOver)
        return false;
    CRaceProgress *ownerProgress = &owner->progress;
    CRacer *back = owner->progress.racer;
    if (!(back->progress.slamsTaken.when < 0.0f || back->progress.slamsTaken.when + krLapGapLead < back->progress.time))
        return false;
    float maxLapGap = 40.0f;
    if (owner->progress.attackMode != AIMODE_ROAD_RAGE)
        maxLapGap = g_aiTuning.m_maximumDistanceFromPlayerStickySpeed;
    maxLapGap = (maxLapGap - krLapGapLead) * owner->progress.aggression + krLapGapLead;
    float ownerLap = ownerProgress->LapDistance();
    float targetLap = behaviour->m_target->progress.LapDistance();
    if (Abs(ownerLap - targetLap) > maxLapGap)
        return false;
    if (!behaviour->m_matchSpeed && behaviour->m_owner->progress.attackMode != AIMODE_ROAD_RAGE) {
        float speedDiff = g_slotCars[behaviour->m_owner->progress.slot].car->m_speed * kMpsToMph
                 - g_slotCars[behaviour->m_target->progress.slot].car->m_speed * kMpsToMph;
        if (Abs(speedDiff) > g_aiTuning.m_maximumDiffenceSpeedsStickySpeedMatching)
            return false;
    }
    int mode = behaviour->m_owner->progress.attackMode;
    float minSpeed = kHundred;
    if (mode == AIMODE_ROAD_RAGE)
        minSpeed = 60.0f;
    if (minSpeed > g_slotCars[behaviour->m_target->progress.slot].car->m_speed * kMpsToMph)
        return false;
    if (mode == AIMODE_NORMAL && behaviour->m_target->progress.boostBar.m_boosting)
        return false;
    if (behaviour->m_owner->progress.carWidth * 1.1f > behaviour->m_sideGap)
        return false;
    return true;
}

// FUNCTION: 0x0016a7d0?UpdateGaps@CAIBehaviour@@
// The distances to the target (m_sideGap sideways, m_aheadGap ahead) and what they allow; all zero without a target.
void CAIBehaviour::UpdateGaps()
{
    if (m_target) {
        m_sideGap = CarGapOther(m_owner, m_target);
        m_aheadGap = CarGapAhead(m_owner, m_target);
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

// The horn patterns (one bit per 0.05 s), handed out in turn.
extern const unsigned g_hornPatterns[16];     // 0x003A2638
extern int g_nextHornPattern;                  // 0x004A1E24

// FUNCTION: 0x0016a830
// Starts a horn signal of 0.5 to 3 s: the pattern drives hornOn, which sounds the horn and makes the traffic in front move over
// (no light reads it). mode: EHornChance.
void CAIBehaviour::StartHornSignal(int mode)
{
    if (m_hornSignal)
        return;
    if (m_hornTime > 0.0f)
        return;
    if (mode == HORNCHANCE_HALF) {
        if (g_aiRandom.Float() < 0.5f)
            return;
    } else if (mode == HORNCHANCE_MOST) {
        if (g_aiRandom.Float() < kTenth)
            return;
    }
    unsigned pattern = g_hornPatterns[g_nextHornPattern];
    g_nextHornPattern = (g_nextHornPattern + 1) & 15;
    float time = 0.5f + (g_aiRandom.Float() * 2.5f);
    m_hornPattern = pattern;
    m_hornStep = kTwentieth;
    m_hornSignal = true;
    m_hornTime = time;
}

// FUNCTION: 0x0016a8c0
// Steps the pattern; when the signal ends, waits 25 s before the next. The rotation must stay three statements.
void CAIBehaviour::UpdateHornSignal()
{
    m_owner->progress.hornOn = false;
    m_hornTime -= g_frameTime;
    if (m_hornTime <= 0.0f) {
        if (!m_hornSignal) {
            m_hornTime = 0.0f;
        } else {
            m_hornTime = 25.0f;
            m_hornSignal = false;
        }
    } else if (m_hornSignal) {
        m_hornStep -= g_frameTime;
        if (m_hornStep <= 0.0f) {
            m_hornStep += kTwentieth;
            unsigned bit = m_hornPattern & 1;
            m_hornPattern >>= 1;
            m_hornPattern |= bit << 31;
        }
        if (m_hornPattern & 1)
            m_owner->progress.hornOn = true;
    }
}

// FUNCTION: 0x0016a950
// Starts an attack on the racer that the owner rubs along, if it is AI-driven (not in road rage):
// slam when they are more than 1 m apart sideways, else steer out first.
bool CAIBehaviour::TryAttack()
{
    CRacer *owner = m_owner;
    if (owner->progress.attackMode == AIMODE_NORMAL && owner->progress.rubbingSlot != -1) {
        CRacer *target = g_raceState.racers[owner->progress.rubbingSlot];
        if (target && target->progress.kind == RACERKIND_AI) {
            m_target = target;
            UpdateGaps();
            m_linedUp = true;
            float duration;
            if (m_sideGap > 1.0f) {
                duration = g_aiTuning.m_slamTimeSeconds;
                m_state = ATTACKSTATE_SLAM;
            } else {
                duration = g_aiTuning.m_steerOutTimeSeconds;
                m_state = ATTACKSTATE_STEER_OUT;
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
int g_nextHornPattern = 0;                              // 0x004A1E24
// ==== end of data ====
