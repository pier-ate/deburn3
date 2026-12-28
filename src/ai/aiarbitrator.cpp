// The AI planner's steering: whether a computer driver steers for its target or just cruises on. Names are placeholders.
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

extern int  g_aiArbitratorMonitorId;                 // 0x003F7290 (starts at -1)
extern int  g_aiTargetMonitorId;                 // 0x003F72D8 (starts at -1)
extern int  g_aiAvoidanceMonitorId;                 // 0x003F72C0 (starts at -1)
extern bool g_aiRandomSeeded;           // 0x004A1E28

// FUNCTION: 0x0016a9f0
// Caller 0x170645 (the AI driver set-up).
void AIResetShared()
{
    if (g_aiArbitratorMonitorId == -1)
        g_aiArbitratorMonitorId = 0;
    if (g_aiTargetMonitorId == -1)
        g_aiTargetMonitorId = 0;
    if (!g_aiRandomSeeded) {
        g_aiRandom.b = 0x02B9D6F8;
        g_aiRandom.a = 0xFD462907;
        g_aiRandomSeeded = true;
    }
    if (g_aiAvoidanceMonitorId == -1)
        g_aiAvoidanceMonitorId = 0;
}

// FUNCTION: 0x0016aa50
// Caller 0x1719EB (the planner set-up).
bool CAIPlanner::InitSteering()
{
    m_steerDir.v = _mm_setzero_ps();
    m_steerDist = m_speedLimit = 0.0f;
    m_wantsDrift = false;
    m_steering = true;
    m_aheadOfPlayer = 0;
    m_attackMode = 0;
    m_attackTarget = 0;
    m_ignoreAvoidSpeed = false;
    if (!Prepare())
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
    CAISegHolder  *m_seg;               // +0x1D4 the lane
    short          m_node;               // +0x1D8
    char           pad1DA[0x75E - 0x1DA];
    unsigned char  m_bestChannel;               // +0x75E
};

// The next three wrappers must stay: written directly in UpdateSteering, the calls change the convention of functions
// further down (AddSpan 0x16F400, CalcRiskOfPosition 0x16FB50).
static __forceinline void SteeringUpdateAvoidance(CB3AIAvoidance *a) { a->Update(); }
// The risk at a position of a lane.
static inline int RiskAt(CB3AIAvoidanceMap *map, CAISegHolder *lane, unsigned short seg, const CVec4 *pos,
                         float *a, float *b, float *c)
{
    return map->CalcRiskOfPosition(lane, seg, pos, a, b, c);
}
// The risk along the racer's path.
static __forceinline int RiskAlong(CB3AIAvoidanceMap *map, CAIPlannerSteerView *view, char *racer,
                                   float *a, float *b, float *c)
{
    return map->CalcRiskOfPosition(view->m_seg, view->m_node,
                                   (const CVec4 *)&(const CVec4Raw &)((CAIPathState *)(racer + 0x1A10))->GetTargetPosition(),
                                   a, b, c);
}

// FUNCTION: 0x0016aac0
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
    if (m_ignoreAvoidSpeed)
        m_speedLimit = m_roadSpeed;
    else
        m_speedLimit = MinF(m_roadSpeed, m_avoidSpeed);
    UpdateAheadOfPlayer();
    UpdateAttack();
    bool corner;
    if (m_cornerKind == 0 && (m_cornerStage == 1 || m_cornerStage == 2))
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
        m_wantsDrift = false;
        m_steerDir = m_cruiseDir;
        m_steerDist = m_cruiseDist;
        return;
    }
    if (((CAIAvoidRacer *)m_racer)->m_diverted) {
        RiskAlong(map, view, (char *)m_racer, &a, &b, &c);
        x = a * 0.5f;
        y = b * 0.5f;
    } else {
        RiskAt(map, view->m_seg, m_targetNode, &m_targetPoint, &a, &b, &c);
        y = b;
        x = a;
    }
    // Each side subtracts what the planner already accounts for.
    // ONLY-MATCHING: the equal arms on `corner` and the BLOCK_BORDERs are the only form found.
    if (m_side == 1) {
        if (corner)
            x -= m_leftRisk;
        else
            x -= m_leftRisk;
        if (corner ? x > g_aiTuning.m_cornerRiskThreshold : x > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail1);
            return;
        }
        if (corner)
            y -= m_leftRiskSum;
        else
            y -= m_leftRiskSum;
    } else if (m_side == 2) {
        if (corner)
            x -= m_rightRisk;
        else
            x -= m_rightRisk;
        if (corner ? x > g_aiTuning.m_cornerRiskThreshold : x > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail2);
            return;
        }
        if (corner)
            y -= m_rightRiskSum;
        else
            y -= m_rightRiskSum;
    } else {
        float sideA, sideB, sideC;
        map->GetChannelRisk(view->m_bestChannel, &sideA, &sideB, &sideC);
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
// Steer along the direction the avoidance map chose, not at the target.
void CAIPlanner::CruiseSteering()
{
    m_steering = false;
    m_wantsDrift = false;
    m_steerDir = m_cruiseDir;
    m_steerDist = m_cruiseDist;
}

// FUNCTION: 0x0016ae20
// Steer straight at m_target (distance in seconds once the car moves), or along the path.
void CAIPlanner::TargetSteering()
{
    m_wantsDrift = m_driftCorner;
    m_steering = true;
    CVec4 *dir = &m_steerDir;
    if (m_aimAtTarget) {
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
// with m_fullPhysics set).
void CAIPlanner::UpdateAheadOfPlayer()
{
    if (g_raceState.numLocal == 0) {
        m_aheadOfPlayer = 0;
        return;
    }
    CRacer *racer = m_racer;
    if (racer != &g_raceState.racerPool[0]) {
        CCarEntity *car = AIOwner(racer)->m_car;
        if (car == 0 || !car->m_fullPhysics) {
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
// Picks the chased racer (m_chasedRacer) as the attack target when they are each other's targets, this
// racer is in attack mode (+0x2450), or the target goes at least 100 mph.
void CAIPlanner::UpdateAttack()
{
    m_attackMode = 0;
    if (g_raceState.numLocal)
        if (m_attacking) {
            if (m_chasedRacer == 0)
                return;
            int slot = m_chasedRacer->progress.slot;
            CCarEntity *car = (CCarEntity *)g_racerSlots[slot].m_object;
            int attacking = AIOwner(m_racer)->m_attackMode;
            if (attacking == 0) {
                if (attacking == 0 && AIOwner(m_chasedRacer)->m_boosting)
                    return;
            }
            if (slot != AIOwner(m_racer)->m_target) {
                if (m_racer->progress.slot != AIOwner(m_chasedRacer)->m_target) {
                    if (attacking == 0) {
                        if (car->m_speed * kMpsToMph < kHundred) {
                            return;
                        }
                    }
                }
            }
            m_attackTarget = m_chasedRacer;
            m_attackMode = (m_matchSpeed != 0) + 4;
        }
}

// ==== data this file owns ====
int g_aiArbitratorMonitorId = -1;                                     // 0x003F7290
bool g_aiRandomSeeded = false;                           // 0x004A1E28
// ==== end of data ====
