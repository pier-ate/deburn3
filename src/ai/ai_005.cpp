// AI planner steering state (config/tu_split.csv tu 459, 0x16A9F0-0x16AFD0). Placeholder names.
// The planner is CAIDriver+0x1A00 (include/ai/aiplanner.h); its m_racer is the racer it drives.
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
#include "core/consts/movetime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "ai/aiplanner.h"
#include "ai/aibehaviour.h"
#include "core/rdataconst.h"
#include "ai/aicar.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"         // g_racerSlots
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "core/maths.h"
#include "core/conv.h"

extern int  g_ai3F7290;                 // 0x003F7290 (starts at -1)
extern int  g_ai3F72D8;                 // 0x003F72D8 (starts at -1)
extern int  g_ai3F72C0;                 // 0x003F72C0 (starts at -1)
extern bool g_aiRandomSeeded;           // 0x004A1E28

// FUNCTION: 0x0016a9f0
// Caller 0x170645 (the AI driver set-up).
void AIResetShared()
{
    if (g_ai3F7290 == -1)
        g_ai3F7290 = 0;
    if (g_ai3F72D8 == -1)
        g_ai3F72D8 = 0;
    if (!g_aiRandomSeeded) {
        g_aiRandom.b = 0x02B9D6F8;
        g_aiRandom.a = 0xFD462907;
        g_aiRandomSeeded = true;
    }
    if (g_ai3F72C0 == -1)
        g_ai3F72C0 = 0;
}

// FUNCTION: 0x0016aa50
// Caller 0x1719EB (the planner set-up).
bool CAIPlanner::InitSteering()
{
    m_steerDir.v = _mm_setzero_ps();
    m_steerDist = m_780 = 0.0f;
    m_788 = false;
    m_steering = true;
    m_aheadOfPlayer = 0;
    m_attackMode = 0;
    m_attackTarget = 0;
    m_798 = false;
    if (!Start175A10())
        return false;
    if (((CB3AIAvoidance *)&m_lanes)->Prepare()) {
        return true;
    }
    return false;
}

// The planner fields UpdateSteering reads that ai/aiplanner.h does not name yet.
struct CAIPlannerSteerView
{
    char           pad000[0x1D4];
    CAISegHolder  *m_1d4;               // +0x1D4 the lane
    short          m_1d8;               // +0x1D8
    char           pad1DA[0x75E - 0x1DA];
    unsigned char  m_75e;               // +0x75E
};

// esc65: UpdateSteering holds a CVec4 (and esp); called directly from it, CB3AIAvoidance::Update 0x16C450 took
// EBX away from AddSpan 0x16F400 three levels down in the final link (esc57). A wrapper with no aligned object.
static __forceinline void SteeringUpdateAvoidance(CB3AIAvoidance *a) { a->Update(); }
// esc502: the risk query is written in an inline function (esc500: a call written in an inline candidate carries
// no aligned context), so CalcRiskOfPosition 0x16FB50 keeps lane in EBX under this aligned caller as in the game.
// (direct calls with the real 0x16FB50 body in the driver: lane pushed, ret 0x14, 0x16AAC0 402; through RiskAt
// lane=EBX, ret 0x10, 385.)
static inline int RiskAt(CB3AIAvoidanceMap *map, CAISegHolder *lane, unsigned short seg, const CVec4 *pos,
                         float *a, float *b, float *c)
{
    return map->CalcRiskOfPosition(lane, seg, pos, a, b, c);
}
// h6a: the risk along the racer's path. The game pushes &c, &b, &a, then calls GetDirection (whose result slot becomes
// the pos argument) and loads seg / lane after it, so the whole query is written in the inline function.
static __forceinline int RiskAlong(CB3AIAvoidanceMap *map, CAIPlannerSteerView *view, char *racer,
                                   float *a, float *b, float *c)
{
    return map->CalcRiskOfPosition(view->m_1d4, view->m_1d8,
                                   (const CVec4 *)&(const CVec4Raw &)((CAIPathState *)(racer + 0x1A10))->GetDirection(),
                                   a, b, c);
}

// FUNCTION: 0x0016aac0
// (history: m10s 1 -> MATCH: a BLOCK_BORDER at the end of each side's CruiseSteering tail keeps VC from merging the total test's
// tail into them; then one shared tail with TargetSteering behind it (two `goto target`; without the borders 88, all three
// needed: 1-52; the ternary form 26; `<=` in place of `!(>)` 34). Before: NONMATCHING 1; i3a unchanged, 623 generated forms (final test, side tests, per-arm subtraction); h7a 22 -> 1: x subtracted per arm of `corner` like the total (22 -> 5, x takes XMM5) and
// x halved before y (5 -> 1). Left: one branch target, the corner total test's `ja` goes to the last of the equal CruiseSteering tails
// in the game, to the third side's in ours; about 60 forms of the final test keep it or are worse (an else-if, `return CruiseSteering();`,
// two separate ifs 1; one shared tail 58; an inline predicate 58-155).
// h6a 221 -> 22, 219 of 219 instructions: RiskAlong; one x test per side as a ternary on
// `corner`, the total subtracted per arm (`y = corner ? y - m : y - m`; a plain `y -= m` 205) and one total test after the
// sides with the non-corner arm first (corner first 168-175); separate variables for the channel's risk (the slot order
// of a/b/c; one set for all four queries 31); the matrix pointer in a local (102 without). Left: x and y in swapped registers (game x XMM5,
// y XMM6) and the two loads after RiskAlong; ~3000 climbed forms (declaration order, x - m in a local, a separate total,
// compare direction, halving order) keep it.
// Before: w50a 274 -> 221: the real GetChannelRisk body in the driver (harness/ai/ai_005.drv.cpp; the opaque
// stand-in made CalcRiskOfPosition take seg in EAX: conv line now SAME, regs[ebx esi edi]); no `racer` local (the game re-reads
// this->m_racer after the first query: frame 0x24 as the game, the racer spill slot gone); the path direction a by-value temporary
// bound to a `const CVec4Raw &` of the RiskAt wrapper (game: GetDirection's result slot is the pos argument); left: the game calls
// GetDirection AFTER pushing &c, &b, &a and loads seg/lane after it (a direct call does that but takes lane on the stack, ret 0x14,
// 321; RiskAt temporaries hoist the call), the game keeps ONE Cruise tail per side shared by the corner and non-corner x tests and one
// shared y test after the sides (ours merges the second arm's tails of all three sides at the end; tried w50a: x and y tests as
// `corner ? x > Tc : x > T` 257 (VC joins the compares), y test after the sides nested 238 / ternary 254, x ternary + y nested 268-274,
// non-corner arm first 244, switch (m_side) 280, if/else with TargetSteering in the else 251), slot order of a/b/c (game c < b < a at
// +0x14/+0x18/+0x1C, ours b < a < c). Earlier w27b 385 -> 274:the early-return test is ONE block (`corner ? c > cornerThr : c > thr`) as the game
// shares it (`je +0x186` / `ja +0x18f`); the same ternary conditions in the six side/corner tests, or one test after
// the side switch (x and y both subtracted first), were worse (312 / 352). Left: CalcRiskOfPosition's seg arrives in
// EAX (game EDI): the driver's copy of the real body is `and esp`-aligned with seg in EAX because only this caller
// cluster exists in the harness (XmmBusy3/1 in AILaneLength/AILanePoint as in ai_014.drv: no change).
// esc502 439 -> 385:the driver's CalcRiskOfPosition 0x16FB50 is now the real body (src/ai/ai_014.cpp) and the three calls go through the inline RiskAt (esc500), so lane is EBX and ret 0x10 as in the game; left: seg arrives in EAX (game EDI) and this ESI is set up differently, frame 0x34 vs 0x24; tried: XmmBusy3 in the AILaneLength stand-in (no change). Earlier: the hand-made stand-in took this/lane/seg on the stack; tried: CONV_STACK_THIS on UpdateSteering only, one 8-attempt-free pass)
// Updates the target, the avoidance map and the heading, then decides between steering at the target and
// cruising: the risk at the car's road position (or, for a racer with +0x1B61 set, along its path direction;
// else at the planner's own point +0x200) is compared with the tuned thresholds, less what the planner already
// accounts for (+0x740..+0x74C, or the map's per-channel risk).
void CAIPlanner::UpdateSteering(bool keep)
{
    CONV_STACK_THIS();
    UpdateTarget();
    CB3AIAvoidanceMap *map = (CB3AIAvoidanceMap *)&m_lanes;
    SteeringUpdateAvoidance((CB3AIAvoidance *)&m_lanes);
    if (m_798)
        m_780 = m_1d0;
    else
        m_780 = MinF(m_1d0, m_738);
    UpdateAheadOfPlayer();
    UpdateAttack();
    bool corner;
    if (m_1fc == 0 && (m_1f8 == 1 || m_1f8 == 2))
        corner = true;
    else
        corner = false;
    if (keep) {
        TargetSteering();
        return;
    }
    CAIPlannerSteerView *view = (CAIPlannerSteerView *)this;
    float a, b, c;
    float x, y;
    {
        CAIAvoidRacer *racer = (CAIAvoidRacer *)m_racer;
        const CMatrix *m = racer->m_car->m_matrix;
        CVec4 here = m->row[3];
        RiskAt(map, racer->m_lane, racer->m_seg, &here, &a, &b, &c);
    }
    if (corner ? c > g_aiTuning.m_currentCornerRiskThreshold : c > g_aiTuning.m_currentRiskThreshold) {
        m_steering = false;
        m_788 = false;
        m_steerDir = m_cruiseDir;
        m_steerDist = m_cruiseDist;
        return;
    }
    if (*((char *)m_racer + 0x1B61)) {
        RiskAlong(map, view, (char *)m_racer, &a, &b, &c);
        x = a * 0.5f;
        y = b * 0.5f;
    } else {
        RiskAt(map, view->m_1d4, m_node210, &m_200, &a, &b, &c);
        y = b;
        x = a;
    }
    // Each side subtracts what the planner already accounts for. Both are subtracted per arm of `corner`: for y that
    // lets VC resolve the shared corner test below at each side (h6a), for x the extra uses give it XMM5 (h7a).
    // The borders keep each side's CruiseSteering tail apart from the total test's (only form found, m10s).
    if (m_side == 1) {
        if (corner)
            x -= m_740;
        else
            x -= m_740;
        if (corner ? x > g_aiTuning.m_cornerRiskThreshold : x > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail1);
            return;
        }
        if (corner)
            y -= m_748;
        else
            y -= m_748;
    } else if (m_side == 2) {
        if (corner)
            x -= m_744;
        else
            x -= m_744;
        if (corner ? x > g_aiTuning.m_cornerRiskThreshold : x > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail2);
            return;
        }
        if (corner)
            y -= m_74c;
        else
            y -= m_74c;
    } else {
        float sideA, sideB, sideC;
        map->GetChannelRisk(view->m_75e, &sideA, &sideB, &sideC);
        if (corner)
            x -= sideA;
        else
            x -= sideA;
        if (corner ? x > g_aiTuning.m_cornerRiskThreshold : x > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail3);
            return;
        }
        if (corner)
            y -= sideB;
        else
            y -= sideB;
    }
    if (!corner) {
        if (!(y > g_aiTuning.m_totalRiskThreshold))
            goto target;
    } else {
        if (!(y > g_aiTuning.m_totalCornerRiskThreshold))
            goto target;
    }
    CruiseSteering();
    return;
target:
    TargetSteering();
}

// FUNCTION: 0x0016adf0
// Four call sites in UpdateSteering.
void CAIPlanner::CruiseSteering()
{
    m_steering = false;
    m_788 = false;
    m_steerDir = m_cruiseDir;
    m_steerDist = m_cruiseDist;
}

// FUNCTION: 0x0016ae20
// Steer straight at m_target (distance in seconds once the car moves), or along the path.
void CAIPlanner::TargetSteering()
{
    m_788 = (char)m_212;
    m_steering = true;
    CVec4 *dir = &m_steerDir;
    if (m_190) {
        *dir = Vec4Sub(m_target, m_driver->m_pos);
        float dist = dir->NormaliseLength();
        float speed = m_driver->m_car->m_speed;
        if (speed > 1.0f) {
            m_steerDist = dist / speed;
            return;
        }
        m_steerDist = dist;
    } else {
        m_steerDist = m_path.Direction(&m_steerDir);
    }
}

// FUNCTION: 0x0016aea0
// Whether this racer is ahead of local player 0 on the lap (not for player 0 itself, or a car
// with m_1550 set).
void CAIPlanner::UpdateAheadOfPlayer()
{
    if (g_raceState.numLocal == 0) {
        m_aheadOfPlayer = 0;
        return;
    }
    CRacer *racer = m_racer;
    if (racer != &g_raceState.racerPool[0]) {
        CCarEntity *car = AIOwner(racer)->m_car;
        if (car == 0 || !car->m_1550) {
            float player = g_raceState.racerPool[0].progress.LapDistance();
            if (player > racer->progress.LapDistance())
                m_aheadOfPlayer = 2;
            else
                m_aheadOfPlayer = 1;
            return;
        }
    }
    m_aheadOfPlayer = 0;
}

// FUNCTION: 0x0016af10
// Picks the chased racer (m_1b8) as the attack target when they are each other's targets, this
// racer is in attack mode (+0x2450), or the target goes at least 100 mph.
void CAIPlanner::UpdateAttack()
{
    m_attackMode = 0;
    if (g_raceState.numLocal)
        if (m_191) {
            if (m_1b8 == 0)
                return;
            int slot = m_1b8->progress.slot;
            CCarEntity *car = (CCarEntity *)g_racerSlots[slot].m_object;
            int attacking = AIOwner(m_racer)->m_2450;
            if (attacking == 0) {
                if (attacking == 0 && AIOwner(m_1b8)->m_11ee)
                    return;
            }
            if (slot != AIOwner(m_racer)->m_target) {
                if (m_racer->progress.slot != AIOwner(m_1b8)->m_target) {
                    if (attacking == 0) {
                        if (car->m_speed * g_k38994C < g_k3A2928) {
                            return;
                        }
                    }
                }
            }
            m_attackTarget = m_1b8;
            m_attackMode = (m_192 != 0) + 4;
        }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_ai3F7290 = -1;                                     // 0x003F7290
int g_ai3F72C0 = -1;                                     // 0x003F72C0
int g_ai3F72D8 = -1;                                     // 0x003F72D8
bool g_aiRandomSeeded = false;                           // 0x004A1E28
// ==== end of data ====
