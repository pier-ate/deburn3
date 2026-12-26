// AI behaviour: ending a task and the gap/overtake checks (config/tu_split.csv tu 457,
// 0x169540-0x16A830). Names are placeholders.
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
#include "core/consts/oldnames.h"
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

// The file's own constants, in the game's order (row 465 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// Everything about the attack cleared (the state is 5, cooling down). The owner is read before the timer is set.
static __forceinline void ClearAttack(CAIBehaviour *b, CAIUpdOwner *owner)
{
    b->m_20 = false;
    owner->m_1bf1 = 0;
    b->m_21 = false;
    b->m_22 = false;
    b->m_target = 0;
    b->m_38 = 0.0f;
    b->m_3c = 0.0f;
    b->m_40 = false;
    b->m_41 = false;
    b->m_42 = false;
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
    return ((CAIUpdOwner *)b->m_owner)->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
}
// Whether the behaviour keeps its target and only waits a second (state 2) in place of cooling down for `dur`.
static __forceinline bool KeepsTarget(CAIBehaviour *b, float dur)
{
    return (dur < 0.1f || ((CAIUpdOwner *)b->m_owner)->m_2450 != 0) && b->m_target && !((CAIUpdTarget *)b->m_target)->m_18fa;
}
// The steer-out step the states 1 and 2 share when the target is still lined up (m_40): a long wait since the last
// steer (m_38 > 2.5) goes straight to the slam (returns true), otherwise it enters state 3 with `dur` its time.
static __forceinline bool SteerOutGoesToSlam(CAIBehaviour *b, float &dur)
{
    if (b->m_38 > 2.5f)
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
        b->m_20 = false;
        if (AIBehaviour_PickTarget(b)) {
            b->m_21 = true;
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            b->m_state = 1;
            goto setTimer;
        }
        return false;
    case 1:
        if (b->TryAttack())
            return true;
        b->m_22 = b->m_42;
        if (b->m_40) {
            if (SteerOutGoesToSlam(b, dur))
                goto slam;
            goto setTimer;
        }
        if (AIBehaviour_StartPass(b) && AIBehaviour_SimilarProgress(b)) {
            float mn = g_aiTuning.m_minTimeTryBlockSeconds;
            dur = (g_aiTuning.m_maxTimeTryBlockSeconds - mn) * ((CAIUpdOwner *)b->m_owner)->m_23e0 + mn;
            b->m_state = 7;
            goto setTimer;
        }
        return false;
    case 2:
        if (b->TryAttack())
            return true;
        b->m_22 = b->m_42;
        if (!expired) {
            if (b->m_40) {
                if (SteerOutGoesToSlam(b, dur))
                    goto slam;
                goto setTimer;
            }
            AIBehaviour_StartPass(b);
            return false;
        } else {
            if (b->m_40) {
                if (SteerOutGoesToSlam(b, dur))
                    goto slam;
                goto setTimer;
            }
            float wait = WaitTime(b);
            if (KeepsTarget(b, wait))
                goto waitAgain;
            // BeginCoolDown written out: the game reaches one shared store here (0x1697EC) and adds in the other order than
            // in the other states; with the helper VC merges the copies early and lays the post-switch block out elsewhere.
            CAIUpdOwner *owner = (CAIUpdOwner *)b->m_owner;
            b->m_state = 5;
            b->m_startTime = g_worldTime;
            if (wait != -1.0f) {
                // m9s: the volatile read is the only form found that loads the start first and adds the wait to it here.
                b->m_endTime = *(MATCH_VOLATILE float *)&b->m_startTime + wait;
            } else {
                b->m_endTime = -1.0f;
            }
            ClearAttack(b, owner);
            return false;
        }
    case 3:
        b->m_22 = b->m_42;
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
            // The side the owner is on (+-1); one read of the bit pattern, as in the game.
            MATCH_VOLATILE union { float f; unsigned u; } s;
            s.f = d.Dot(row[0]);
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            float side = s.f;
            b->m_34 = side;
            CVec4 pos;
            pos.v = _mm_add_ps(row[3].v, (row[2] * (owner->m_car->m_speed * 0.15f)).v);
            pos.v = _mm_add_ps(pos.v, ((row[0] * g_aiTuning.m_steerOutDistanceMeters) * side).v);
            b->m_10 = pos;
            b->m_20 = AIBehaviour_CanOvertake(0, b);
        }
        return false;
    case 4:
        b->m_22 = true;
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
        b->m_22 = false;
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
            s.f = 0.0f - b->m_34;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            CVec4 pos;
            pos.v = _mm_add_ps(row[3].v, (row[2] * (owner->m_car->m_speed * 0.15f)).v);
            float side = s.f;
            pos.v = _mm_add_ps(pos.v, ((row[0] * g_aiTuning.m_steerOutDistanceMeters) * side).v);
            b->m_10 = pos;
            b->m_20 = AIBehaviour_CanOvertake(0, b);
        }
        return false;
    case 7:
        b->m_22 = false;
        b->m_21 = true;
        if (b->TryAttack())
            return true;
        if (expired || !AIBehaviour_AimAtTarget(b)) {
            dur = g_aiTuning.m_maxTimeTryGetIntoSlamming;
            b->m_state = 1;
        } else {
            if (!b->m_40)
                return true;
            if (b->m_38 > 1.0f) {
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
    case 5:                                 // esc526: laid out last in the game (jump table 0x169BB0: 0,1,2,3,4,6,7,5)
        if (expired)
            AIBehaviour_End(b);
        return false;
    }
    return true;                            // any other state (the game's `ja` at the dispatch lands here)
}
static __forceinline void SetRunning(CAIBehaviour *b, bool running)
{
    if (running)
        b->m_23 = true;
    else
        b->m_23 = false;
    b->m_24 = false;
}

// m9s 39 -> MATCH (22 builds): case 2's end time stored in both arms, the start read back through volatile. Either half alone 39 / 144.
// FUNCTION: 0x00169540 ?Update@CAIBehaviour@@QAEXXZ (older notes: k1a unchanged, 25 more forms of case 2's end time (helpers returning it,
// by value / reference, start first, one variable, ternaries): 39 or 144-416; i9a 424 -> 39, block layout and instruction count as in the game: the switch is
// an inlined bool function, m_23/m_24 set by an inlined SetRunning, the timer at +0x2C a sub-object with an inlined Set, the owner read
// before the timer is set; left: one add in case 2's cool-down, `movss xmm1,[esi+0x30]; addss xmm1,xmm0` at 0x1697E3 (ours adds in xmm0
// and copies; the other rows are the jumps this shifts); operand order, timer forms and duration variables do not move it. Older: 424; i1a unchanged: the state switch in an inlined member that
// returns whether the car is flagged 440, the local-racer test as an inlined bool helper 573-680 (8 forms); h9a, ~2200 climbed forms, nothing kept: an inlined
// SetState(b, state, dur) everywhere, a HitByLocalRacer helper and block-local `dur`s give the game's XMM0 for dur and 417 with
// one shared `waitAgain` block, but ~70 of its rows are the post-switch block, which the game lays behind case 2's StartPass
// call; only a second copy of that block puts it there (411, rejected as a duplicated block). w60d 511 -> 424 (insns 405 of 406, frame 0x84 = the game's): the function-wide inline_depth(0) is gone; the steer-out step is the file-local `static __forceinline` SteerOutGoesToSlam called in case 1's `if (m_40)` and both m_40 arms of case 2 (VC merges the three expansions as the game does at 0x169687) and the cool-down chunk is BeginCoolDown(b, dur) called in cases 2, 4 and 6 (the game's copies at 0x1697BF / 0x169988 tail-merge at 0x1697EC; the top-of-function copy stays inline: its operand order differs); cases 3 and 6 write the offset as `(row[0] * dist) * sign` (two operator* calls, no named CVec4 B: frame 0xA4 -> 0x84), case 3 reads the rows through `CVec4 *row = ow->m_row` (the game's EBX = owner / EDI = &m_row[0]; the same in case 6 scored 464 against 444, so case 6 keeps ow->m_row); left: the post-switch numLocal block follows case 2's StartPass call in the game (0x169715), ours lays it after the last arm; `dur` in XMM0 in the game's cool-down compare (ours XMM1); the game stores `sign` to [esp+0xc] again after m_34 (the shared sign slot: MATCH_VOLATILE union in the siblings 0x169E80 / 0x16A4E0); previously w49x 561 -> 511: case 2 as `if (!flag) {..} else {..}` (the game's jne to the flag arm); w49x reached 482 with one source copy of the steer-out step as a `static __forceinline` helper (SteerOutGoesToSlam) called in case 1's `if (m_40)` and both m_40 arms of case 2, VC merging the three expansions as the game does at 0x169687, but only with `#pragma inline_depth(1)` / `(0)` around each call (the function-wide inline_depth(0) blocks __forceinline; lifting it lets another callee inline, 516): not kept, a per-call-site inlining switch (coordinator); the variant is saved in build/coord/ai_003_w49x.cpp; next: a form that lets the helper expand without per-call pragmas, or the per-arm SetTimer lead (the game duplicates the cool-down chunk in cases 2 and 4); older: w49b reached 482 by writing the steer-out block out three times (case 1's `if (m_40)` and both m_40 arms of case 2, the dur load after the `m_38 > 2.5f` compare) so VC tail-merges the copies the way the game's 0x169687 is reached from 0x16970A and 0x16977C, plus case 2 as `if (!flag) {..} else {..}`; rejected by the coordinator (identical duplicated blocks only to steer merging; docs/research/batches/w49b.md): find a single-copy form (a per-arm forceinline helper) that gets the merge; w22b 561, no change (reviewed only): frame 0x84 vs 0x64 and 406 vs 368 insns; the game inlines the steer-out block into case 1's `if (m_40)` and puts the numLocal post-switch block right after case 2's StartPass (its other arms jump back to it), ours lays the post-switch block after the last arm; the case 1/2 `m_40` tests are the first diff rows; prologue, early-out, expiry test, target clear block and the switch dispatch match; the per-case code follows the original's structure but the callees' conventions differ because their real bodies in this TU are themselves NONMATCHING (PickTarget arrives with this on the stack instead of EDI, StartPass/Steer/AimAtTarget likewise), and the case layout/shared tails (state 5 reset block, setTimer) then differ; tried: owner cached local (wrong: game keeps zero in EDI and re-reads +0x44), per-use owner reads, g_worldTime escaped in the driver, one shared goto-label per tail; permuter candidate once the sibling bodies match; esc526 616 -> 561: case 5 written last (jump table 0x169BB0 lays the arms out 0,1,2,3,4,6,7,5; the conv "DIFF" on 0x169E80 was a call-pairing artefact of the arm order), cool-down resets in the game's m_20-first order; tried and reverted: case 2's own cool-down copy (the game's 0x1697BF, 588) and steerOut inside case 1's `if (m_40)` (the game's 0x169687, 576): ours then lays out the if-true blocks out of line; left: the post-switch code follows case 2's StartPass call in the game (0x169715))
// The behaviour's per-frame update (this=EAX; caller 0x17607E, CB3AITarget::Update): runs the attack/block state
// machine (0 idle, 1 pick, 2 wait, 3/4 steer out and slam, 5 cooling down, 6 steer in, 7 line up) on the owner racer
// and sets m_23 (task running) / m_24.
void CAIBehaviour::Update()
{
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
            float v = owner->m_15e0[((CAIUpdTarget *)r)->m_slot] + g_aiTuning.m_longAfterHittingSomethingDisableImmunity;
            if (v > owner->m_10dc)
                flag = true;
        }
    }
    SetRunning(this, flag);
}
#undef OWN

// FUNCTION: 0x00169bd0
// Picks the racer a new AI attack will target: the local racer with the smallest gap to the
// owner, if it is within the attack distance window and fast enough. Returns false if none.
// Matched with &g_aiTuning escaped in the driver: the game reloads the tuning field after the m_target store.
bool AIBehaviour_PickTarget(CAIBehaviour *behaviour)
{
    CAIRacerView *owner = (CAIRacerView *)behaviour->m_owner;
    CRacer *candidate = 0;
    behaviour->m_target = candidate;
    if (owner->m_23e0 < g_aiTuning.m_minAggressionAttacking)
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
            if (racer != (CRacer *)ownerView && Abs(((CAIRacerView *)behaviour->m_owner)->m_18a4[slot]) <= bestGap && !racerView->m_18fa) {
                candidate = racer;
                bestGap = Abs(((CAIRacerView *)behaviour->m_owner)->m_18a4[slot]);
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
    if (candidate == (CRacer *)behaviour->m_owner || (candidateView->m_1920 == 0 && candidateView->m_27d8))
        return false;
    if (((CAIRacerView *)behaviour->m_owner)->m_2450 == 0) {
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

// esc548: the game calls CVec4::Dot (0x13C60) out of line here; only this forwarding wrapper sits under
// inline_depth(0), so AbsInt (core/maths.h) expands normally in the function below.
#pragma inline_depth(0)
static __forceinline float Check169D70Dot(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// FUNCTION: 0x00169d70 (MATCH l1a 10 -> 0: the first speed's car behind a ternary with equal arms. Before: h5a 10 unchanged: target / owner / slot read twice or through locals (13 forms, 10 or 12). Regalloc only: the original keeps the slot-car pointer in EAX (ours ECX), the owner in ECX (ours EDX) and the second speed's scaled index in EDX; tried: helper forceinline (not inlined under inline_depth(0)), arm order, tail form, target copy local vs none, one reused car local, dv folded into the flag compare; fixed: negative arm written `0.0f - gap < m_2448 * 0.5f` (19 -> 10); suspect: the hand-asm AbsInt's EAX/EDX use or the real field types of m_owner/m_target; esc241's ddc rewrite dropped the AbsInt flag (10 -> 70), esc345 restored the score-10 body; esc345 also tried the literal 2.2369363f, an (int) slot cast, an early owner local (all 10); esc548: out of the function-wide inline_depth(0) (Dot wrapper, maths.h AbsInt instead of the hand-asm copy): identical code, 10; esc574: permuter 600 s mix 10 (the game re-uses the index register for the car load, `mov eax,[eax+g_slotCars+0xC]`, ours takes ECX: a scratch-register tie); esc664: now that the function is out of inline_depth(0), forceinline helpers were tried for both speeds or one (SpeedMph(racer), CarOfSlot(int), CarOfRacer(racer), SpeedOfCar(CarOfRacer(..))), plus an `ov` float local and an owner-slot int local: all 10, identical code. The game's two blocks differ from each other (target: slot, index and car all in EAX; owner: ECX, EAX, EDX, EAX), ours are alike (EAX, EAX, ECX), so the two speeds are probably not the same source expression; best score 10)
// f7a: five more forms, all 10 with identical code: owner view + car locals for the second speed, a `const CVec4 *`
// to the target car's velocity, a pointer to the g_slotCars entry for the owner or for both, the slot index scaled
// by hand (`slot *= 3`).
// f38d: 15 more forms, all 10 with identical code: TU-local member accessors on a racer view (Slot() / Car() /
// SpeedMph() for the owner, the target or both: an inlined member's ECX `this` preference does not show here), one
// `int slot` / `signed char slot` / racer pointer / car pointer local reused for both speeds, two slot locals with
// named ov and dv, `(*(g_slotCars + slot)).car`. The source form does not reach this allocation. Reading of the
// game's registers: block one keeps target, index, scaled index and car all in EAX; block two takes owner ECX,
// index EAX, scaled index EDX, car EAX, and the later owner reload ECX again; ours cycles EAX, ECX, EDX per new
// temp (car ECX, owner EDX, index EAX, car ECX, owner EDX).
// Is the target a fast enough car at a similar speed that is close ahead/behind and lined up (this=ESI,
// result AL)? Caller 0x16A7F9 (UpdateGaps).
bool AIBehaviour_Check169D70(CAIBehaviour *b)
{
    if (!b->m_target)
        return false;
    // l1a: the ternary decides nothing (equal arms, m_target is not null here) and leaves no instruction; it only turns the
    // compiler's EAX / ECX / EDX rotation, which gives both speeds the game's registers.
    float tv = (b->m_target ? g_slotCars[((CAIRacerView *)b->m_target)->m_slot].car
                            : g_slotCars[((CAIRacerView *)b->m_target)->m_slot].car)->velocity.w * g_k38994C;
    if (g_aiTuning.m_minTargetSpeedConsiderAttackingMph > tv)
        return false;
    // The game takes AbsInt (core/maths.h) of the 0/1 speed-difference flag; esc241's plain `if (diff > max)`
    // dropped that and cost 10 -> 70 (esc345 restored it).
    int flag = tv - g_slotCars[((CAIRacerView *)b->m_owner)->m_slot].car->velocity.w * g_k38994C
        > g_aiTuning.m_maxDifferenceSpeedsMPH ? 1 : 0;
    if (AbsInt(flag))
        return false;
    float gap = b->m_3c;
    bool close;
    if (!(gap < 0.0f))
        close = g_aiTuning.m_maxDistanceBetweenCarsAheadMeters > gap;
    else {
        close = 0.0f - gap < ((CAIRacerView *)b->m_owner)->m_2448 * krTargetGapShare;
    }
    if (!close)
        return false;
    CAIRacerView *ow = (CAIRacerView *)b->m_owner;
    float dot = Check169D70Dot(*(CVec4 *)((char *)ow + 0x30), *(CVec4 *)((char *)ow + 0x18E0));
    if (g_aiTuning.m_maxCosAngleOffLaneStop > dot)
        return false;
    if (b->m_38 > 10.0f)
        return false;
    return true;
}

// FUNCTION: 0x00169e80
// (history: m7s 29 -> MATCH, the clearing in both end-time arms (rule 2) with a BLOCK_BORDER. Before: 29, i3a unchanged, 1,655 generated forms; i1a unchanged: 462 climbed forms (inlined helpers for the cool-down, wait and timer,
// car / target / owner by expression or local, arm orders); h1a unchanged: `t` instead of b->m_target in the wait test 44, the aim rows through b->m_target 44, car re-read at its use 98, t exposed 56; f38z 31 -> 29: the offset through the by-value Vec4Sub (also as one expression `Vec4Sub(..).Dot(..)`) loads t+0x40, o+0x40, then the Dot operand o+0x10 as the game; an _mm_sub_ps into `d.v` loads o+0x10 before o+0x40. Left: only the car EBX / target EDI / zero EDX homes (ours car EDI, zero EBX, target EDX) and the late `push edi` that follows from them. f38z same code (29): t / car / dur declared first, between or after the others (8 orders), a slot local; worse: Dot with the operands swapped 49 / 32, a copy of o+0x10 102; a reference local for o+0x10 or t+0x40: no change. Older: regalloc only after esc345 (71 -> 31: both unit signs through ONE MATCH_VOLATILE union, the game's shared [esp+8] slot): the game keeps the slot car in EBX, the target in EDI and the zero byte constant in EDX; ours car EDI, zero EBX, target EDX (a colouring tie: the zero needs a byte register), plus o+0x40/o+0x10 load order swapped; tried: != arm order, dur assigned per arm, dur loaded at top, dead arg = owner or 0 (same), non-volatile shared union (75), target position in a local (same); f9b: `b->m_target` re-read instead of t for the m_1920 test (same code); AIBehaviour_CanOvertake takes b in EDX, so EDX must be free at the end: the game's zero dies before that block, our target is still read in it; best score 31)
// The attack's steering decision (this=ESI, no result; caller 0x1699BF): flips to the cool-down state 6
// when flagged, otherwise chases (aim vector) / backs off (state 2) / ends the task (state 5).
void AIBehaviour_Steer(CAIBehaviour *b)
{
    CAIRacerView *o = (CAIRacerView *) b->m_owner;
    CSlotCar *car = g_slotCars[o->m_slot].car;
    float dur;
    if (b->m_24) {
        dur = g_aiTuning.m_steerOutTimeSeconds;
        b->m_state = 6;
        b->m_startTime = g_worldTime;
        if (dur != -1.0f) {
            b->m_endTime = dur + b->m_startTime;
        } else {
            b->m_endTime = -1.0f;
        }
        b->m_34 = 0.0f - b->m_34;
        b->m_21 = false;
        b->m_22 = false;
        b->m_target = 0;
        b->m_38 = 0.0f;
        b->m_3c = 0.0f;
        b->m_40 = false;
        b->m_41 = false;
        b->m_42 = false;
        return;
    }
    CAIRacerView *t = (CAIRacerView *) b->m_target;
    CVec4 d = Vec4Sub(*(CVec4 *)((char *) o + 0x40), *(CVec4 *)((char *) t + 0x40));   // by-value Vec4Sub: both positions load before the Dot operand (f38z)
    float side = d.Dot(*(CVec4 *)((char *) o + 0x10));
    float cur = b->m_34;
    MATCH_VOLATILE union { float f; unsigned int u; } s;   // MATCH_VOLATILE: one shared sign slot for both signs (esc345: 71 -> 31; as in 0x16A4E0)
    s.f = cur;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    float sc = s.f;
    s.f = side;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    float ss = s.f;
    if (sc != ss) {
        dur = o->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
        if ((dur < 0.1f || o->m_2450 != 0) && b->m_target && !((CAIRacerView *) b->m_target)->m_18fa) {
            b->m_state = 2;
            b->m_startTime = g_worldTime;
            b->m_endTime = b->m_startTime + 1.0f;
            return;
        }
    } else if (!b->m_40) {
        if (t->m_1920 != 1) {
            b->m_state = 2;
            b->m_startTime = g_worldTime;
            b->m_endTime = b->m_startTime + 1.0f;
            return;
        }
        dur = o->m_23e0 * g_aiTuning.m_maxTimeWaitBetweenAttacksSeconds;
    } else {
        float s = car->velocity.w * 0.1f;
        b->m_10.v = _mm_add_ps(((CVec4 *)((char *) t + 0x40))->v, _mm_mul_ps(((CVec4 *)((char *) t + 0x30))->v, _mm_load1_ps(&s)));
        b->m_20 = AIBehaviour_CanOvertake(0, b);
        return;
    }
    b->m_state = 5;
    b->m_startTime = g_worldTime;
    // matching (m7s): the clearing stands behind both end times: the compiler joins the copies but counts the zero's uses twice, which
    // gives it EDX. The border keeps the first of the joined stores from moving above the branch (swapped stores: 6).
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
// (esc271: matches with CanOvertake unpinned in the driver, so LTCG drops its dead ECX argument as in
// the game; AimAtTarget then needs its m_target read inline instead of a named local passed as the dummy.)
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
            end = b->m_startTime;
        if (dur != -1.0f)
            end += dur;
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
    union { float f; unsigned u; } s;
    s.f = b->m_34;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    // The side vector: up x the target's heading (shuffles in the game's order).
    __m128 b1 = _mm_shuffle_ps(((CVec4 *)((char *)t + 0x18E0))->v, ((CVec4 *)((char *)t + 0x18E0))->v, 0xD2);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    __m128 a1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xC9);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    CVec4 side;
    side.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    CVec4 cr = side * s.f;
    b->m_10 = Vec4Add(tp, *(CVec4 *)((char *)o + 0x18E0) * gap);
    b->m_10 += cr * 5.0f;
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

// CAIDriver::IsCarFlag1550 (0x171880, ai_015), inlined into 0x16A360 in the game.
static __forceinline bool OwnerCarFlag1550(CAIRacerView *o)
{
    if (o->m_car)
        return o->m_car->m_1550;
    return false;
}

// FUNCTION: 0x0016a360
// (ddc: matches with the `if (!flag) return false; else {...}` arms (was score 31). History: the game emits the shared `return false` block right after the m_1550 test, this build at the end or after the float test; tried: nested ifs, early returns, single && condition, negated && condition, goto label in the m_1550 arm, inline bool helpers for the car test and the float test, bool `active` ternary local, forceinline helper for the segment test, ternary vs ! for the last return; suspect: source-different return-false copies merged late per esc33; best score 31)
// Behaviour in EDX; result in AL. Callers 0x169AE2, 0x16A089, 0x16A2B6, 0x16A60D.
bool __fastcall AIBehaviour_CanOvertake(int unused, CAIBehaviour *b)
{
    CAIRacerView *o = (CAIRacerView *)b->m_owner;
    if (!OwnerCarFlag1550(o)) {
        return false;
    } else {
        CAIRacerBack *r = o->m_1198;
        if (r->m_1598 < 0.0f || r->m_1598 + 2.0f < r->m_time) {
            if (((CAIRacerView *)b->m_owner)->m_18c4->m_array->m_recs[((CAIRacerView *)b->m_owner)->m_18c8].m_2 == 0xFF)
                return true;
            return o->m_1c12 ? false : true;
        }
        return false;
    }
}

static __forceinline float SpeedMph(const CSlotCar *car)
{
    return car->velocity.w * g_k38994C;
}

// The target is behind the owner by less than the blocking distance and the owner is on a track segment flagged 0xFF.
// The owner is read through the behaviour at each use (that keeps `b` alive over the LapDistance calls, as in the game).
#define OWNER ((CAIRacerView *)b->m_owner)
static __forceinline bool JustBehind(CAIBehaviour *b)
{
    float d = 0.0f - (((CRacer *)b->m_target)->progress.LapDistance() - ((CRacer *)b->m_owner)->progress.LapDistance());
    if (OWNER->m_2448 + 0.0001f > d)
        return false;
    if (!(d > OWNER->m_2448 + g_aiTuning.m_maxDistanceAheadBlockingMeters))
        // MATCH_VOLATILE: only form found that scales the index before the segment is loaded, as in the game (9 -> 0)
        return OWNER->m_18c4->m_array->m_recs[*(MATCH_VOLATILE unsigned short *)&OWNER->m_18c8].m_2 == 0xFF;
    return false;
}
#undef OWNER

// FUNCTION: 0x0016a3e0 (MATCH l1a 9 -> 0: a MATCH_VOLATILE read of the node index in JustBehind, the only form found.
// i1a 73 -> 9: the speed as an inline taking the car POINTER (61), no owner local after the speed
// test and the rest in an inlined helper (41), the last test nested (9). It left: the game multiplies the node index (`lea edx,[eax+eax*4]`)
// before it loads the segment into EAX, ours after two loads (the segment in EDX); ~60 forms of that access (helpers, index
// locals, record pointer, byte arithmetic) all give 9, and no other function of the game has that order. Older, all from the
// form with owner / target locals: h8a unchanged: 57 forms (speed / progress inlines, pointers re-read after Abs) 101-109;
//h6a unchanged: 9 re-read forms 109-110 (this=ECX, and 0x16A4E0 / 0x16A7D0 lose their match),
// OnEnd(b->m_owner) 78. h5a 73 unchanged: 11 more forms, every reload after the Abs moves the parameter to ECX (109-111). h2a 73 unchanged: the speed test and the distance test as inline predicates, taking the two racers or the behaviour, 80-107 (18 forms). h1a 73 unchanged: target / owner re-read after the speed test 109-111, nested ifs with one exit 94; register allocation: the game keeps the behaviour in ESI (mov esi,eax at entry) and the owner in EDI, reloading both pointers after the Abs asm block, with the segment test inlined taking the owner in ESI; this build keeps the pointers in ECX/ESI and does not reload; tried: cached locals, uncached b->m_* reads, forceinline OnEnd helper, separate lap-distance local, if/return true vs return compare; esc345: re-reading m_target/m_owner after the Abs (also with the fld/fabs/fstp spelled in the function) flips our convention to this=ECX (111-116) and costs 0x16A4E0/0x16A7D0 their MATCH; best score 73; f42b (11 variants, all 111-112 with this=ECX kept across the asm block): second locals t2/o2 loaded after the Abs, the tail through b->m_owner, the parameter variable reused for the tail (`b = o2`: the game's `mov esi,edi` is not that), an int slot local + early owner local, the speed terms as named floats, forceinline RacerSpeed / SimilarSpeed helpers. The game has EAX, ECX and EDX all busy in the speed term (slot, car, owner loaded BEFORE the first car load) which is what sends b to ESI; ours loads the owner late into EAX)
// Is the target at a similar speed and just behind or level (this=EAX, result AL)? Callers
// 0x1696B7, 0x16A4ED, 0x16A803.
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
// (ddc: matches in this harness. History, best score 10: the game spills the target position to [esp+0x20] and loads the sign into XMM4 right after the and/or trick, with all scalar temporaries (Dot r, sign, u) sharing [esp+0xc]; ours keeps the position in XMM4; Vec4Add for the first m_10 step took 72 -> 45; tried: t/o order, tp local vs reloaded field, Vec4Sub/operator-=, +=/Vec4Add second step, union/pointer-cast/param-cast/plain-inline sign helpers, block-scoped sign, one-expression u; esc175: 30 with the NormaliseLength stand-in as a COMDAT; esc180: 10 with the sign through a MATCH_VOLATILE union (only form giving the shared slot))
// Sets the aim point for an overtaking behaviour: a point ahead of the target (scaled by the lap
// distance gap), pushed sideways away from the target's side of the owner, then checks if overtaking is possible.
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
    MATCH_VOLATILE union { float f; unsigned int u; } sideBits;   // MATCH_VOLATILE: only form giving the game's shared sign slot
    sideBits.f = toOwner.Dot(*(CVec4 *)((char *) owner + 0x10));
    sideBits.u = (sideBits.u & 0xbf800000) | 0x3f800000;
    float side = sideBits.f;
    float lead = (0.0f - ((((CRacer *) target)->progress.LapDistance()) - ((CRacer *) owner)->progress.LapDistance())) / (owner->m_2448 + g_aiTuning.m_maxDistanceAheadBlockingMeters);
    lead *= 15.0f;
    lead += 15.0f;
    CVec4 aim;
    aim.v = _mm_add_ps(targetPos.v, (*(CVec4 *)((char *) target + 0x30) * lead).v);
    behaviour->m_10 = aim;
    behaviour->m_10 += *(CVec4 *)((char *) behaviour->m_target + 0x10) * (0.0f - side);
    behaviour->m_20 = AIBehaviour_CanOvertake(0, behaviour);
    return true;
}

// FUNCTION: 0x0016a620
// Is the target a candidate for sticking beside (close in lap distance, similar or fast enough)?
// this=ESI, result AL; caller 0x16A80B (UpdateGaps).
bool AIBehaviour_Check16A620(CAIBehaviour *behaviour)
{
    if (!behaviour->m_target)
        return false;
    CAIRacerView *owner = (CAIRacerView *)behaviour->m_owner;
    if (owner->m_2431)
        return false;
    CRaceProgress *ownerProgress = &((CRacer *)owner)->progress;
    CAIRacerBack *back = owner->m_1198;
    if (!(back->m_1598 < 0.0f || back->m_1598 + krLapGapLead < back->m_time))
        return false;
    float maxLapGap = 40.0f;
    if (owner->m_2450 != 1)
        maxLapGap = g_aiTuning.m_maximumDistanceFromPlayerStickySpeed;
    maxLapGap = (maxLapGap - krLapGapLead) * owner->m_23e0 + krLapGapLead;
    float ownerLap = ownerProgress->LapDistance();
    float targetLap = ((CRacer *)behaviour->m_target)->progress.LapDistance();
    if (Abs(ownerLap - targetLap) > maxLapGap)
        return false;
    if (!behaviour->m_22 && ((CAIRacerView *)behaviour->m_owner)->m_2450 != 1) {
        float speedDiff = g_slotCars[((CAIRacerView *)behaviour->m_owner)->m_slot].car->velocity.w * g_k38994C
                 - g_slotCars[((CAIRacerView *)behaviour->m_target)->m_slot].car->velocity.w * g_k38994C;
        if (Abs(speedDiff) > g_aiTuning.m_maximumDiffenceSpeedsStickySpeedMatching)
            return false;
    }
    CAIRacerView *ownerView = (CAIRacerView *)behaviour->m_owner;
    int mode = ownerView->m_2450;
    float minSpeed = g_k3A2928;
    if (mode == 1)
        minSpeed = 60.0f;
    if (minSpeed > g_slotCars[((CAIRacerView *)behaviour->m_target)->m_slot].car->velocity.w * g_k38994C)
        return false;
    if (mode == 0 && AIOwner(behaviour->m_target)->m_11ee)
        return false;
    if (((CAIRacerView *)behaviour->m_owner)->m_2444 * 1.1f > behaviour->m_38)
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

// ---- ai_004.cpp before the merge (tools/filemerge.py) ----
// Flash patterns (one bit per 0.05 s), handed out in turn.
extern const unsigned g_flashPatterns[16];     // 0x003A2638
extern int g_nextFlashPattern;                  // 0x004A1E24

// FUNCTION: 0x0016a830
// Two callers (0x198959, 0x198988, mode 1). Mode 1 flashes half the time, mode 0 one time in ten,
// any other mode always.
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
    float time = 0.5f + (g_aiRandom.Float() * g_k3A2D50);
    m_flashPattern = pattern;
    m_flashStep = g_k3A69BC;
    m_flashing = true;
    m_flashTime = time;
}

// FUNCTION: 0x0016a8c0
// esc144: the rotate is three statements (bit local, `>>= 1`, `|= bit << 31`); one expression folds the `and 1`.
// Caller 0x169582. Steps the pattern; when the flashing ends, waits 25 s before the next.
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
// Three callers in 0x169540. Starts an attack on the owner's target racer if it is AI-driven:
// steer out (state 3) or, when already alongside, slam (state 4).
bool CAIBehaviour::TryAttack()
{
    CAIOwner *owner = m_owner;
    if (owner->m_2450 == 0 && owner->m_target != -1) {
        CRacer *target = g_raceState.racers[owner->m_target];
        if (target && target->progress.kind == 1) {
            m_target = target;
            UpdateGaps();
            m_40 = true;
            float duration;
            if (m_38 > 1.0f) {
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_nextFlashPattern = 0;                              // 0x004A1E24
// ==== end of data ====
