// The AI planner's steering: whether a computer driver steers for its target or just cruises on. The function names are ours.
// The planner is CRacer+0x1A00 (include/ai/aiplanner.h); its m_racer is the racer it drives.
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
#include "ai/cargap.h"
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
// What all AI drivers share is set up once: the random numbers' seed and the monitor ids, probably of counters for the running
// time, which only their set-up touches. Called from ResetAIDriver (0x1705F0) for each of them.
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
// The start of a race for one driver: steers at nothing, attacks nobody, then prepares the planner and the avoidance map.
bool CAIPlanner::InitSteering()
{
    m_steerDir.v = _mm_setzero_ps();
    m_steerTime = m_speedLimit = 0.0f;
    m_wantsDrift = false;
    m_steering = true;
    m_aheadOfPlayer = 0;
    m_attackMode = ATTACK_NONE;
    m_attackTarget = 0;
    m_ignoreAvoidSpeed = false;
    if (!Prepare())
        return false;
    if (Avoidance().Prepare()) {
        return true;
    }
    return false;
}

// The next three wrappers must stay: written directly in UpdateSteering, the calls change the convention of functions
// further down (AddSpan 0x16F400, CalcRiskOfPosition 0x16FB50).
static __forceinline void SteeringUpdateAvoidance(CB3AIAvoidance *a) { a->Update(); }
// The risk at a position of a lane.
static inline int RiskAt(CB3AIAvoidanceMap *map, CRoadSeg *lane, unsigned short seg, const CVec4 *pos,
                         float *average, float *crowded, float *largest)
{
    return map->CalcRiskOfPosition(lane, seg, pos, average, crowded, largest);
}
// The risk along the racer's path.
static __forceinline int RiskAlong(CB3AIAvoidanceMap *map, CAIPlanner *planner, CRacer *racer,
                                   float *average, float *crowded, float *largest)
{
    return map->CalcRiskOfPosition(planner->m_seg, planner->m_node,
                                   (const CVec4 *)&(const CVec4Raw &)racer->progress.Planner().m_spline.GetTargetPosition(),
                                   average, crowded, largest);
}

// FUNCTION: 0x0016aac0
// Updates the target, the avoidance map and the heading, then decides between steering at the target and
// cruising. It cruises when the greatest risk where the car is now is over a threshold, or when steering at the target is
// too much riskier than the way the avoidance chose: the risk at m_targetPoint (half of that along the path while it is
// diverted) less the risk of the chosen side (m_leftRisk .. m_rightRiskSum, or the map's risk of the best channel). A risk is
// 8 less the seconds of free road, so 8 is the greatest; `crowded` and the two RiskSums add up several and can be more. With `keep`
// it steers at the target whatever the risk; no caller sets it.
void CAIPlanner::UpdateSteering(bool keep)
{
    CONV_STACK_THIS();
    UpdateTarget();
    CB3AIAvoidanceMap *map = &Avoidance();
    SteeringUpdateAvoidance(&Avoidance());
    if (m_ignoreAvoidSpeed)
        m_speedLimit = m_roadSpeed;
    else
        m_speedLimit = MinF(m_roadSpeed, m_avoidSpeed);
    UpdateAheadOfPlayer();
    UpdateAttack();
    bool corner;
    if (m_cornerKind == CORNER_REAL && (m_cornerStage == CORNERSTAGE_APEX || m_cornerStage == CORNERSTAGE_END))
        corner = true;
    else
        corner = false;
    if (keep) {
        TargetSteering();
        return;
    }
    float average, crowded, largest;        // the three risks (CalcRiskOfPosition)
    float moreAverage, moreCrowded;         // how much riskier the target is than the way the avoidance chose
    {
        CRacer *racer = m_racer;
        const CMatrix *m = racer->progress.car->m_matrix;
        CVec4 here = m->row[3];
        RiskAt(map, racer->progress.roadSegment, racer->progress.roadNode, &here, &average, &crowded, &largest);
    }
    if (corner ? largest > g_aiTuning.m_currentCornerRiskThreshold : largest > g_aiTuning.m_currentRiskThreshold) {
        m_steering = false;
        m_wantsDrift = false;
        m_steerDir = m_cruiseDir;
        m_steerTime = m_cruiseTime;
        return;
    }
    if (m_racer->progress.Planner().m_spline.m_diverted) {
        RiskAlong(map, this, m_racer, &average, &crowded, &largest);
        moreAverage = average * 0.5f;
        moreCrowded = crowded * 0.5f;
    } else {
        RiskAt(map, m_seg, m_targetNode, &m_targetPoint, &average, &crowded, &largest);
        moreCrowded = crowded;
        moreAverage = average;
    }
    // Less the risk of the side the avoidance chose.
    // ONLY-MATCHING: the equal arms on `corner` and the BLOCK_BORDERs are the only form found.
    if (m_side == AVOID_LEFT) {
        if (corner)
            moreAverage -= m_leftRisk;
        else
            moreAverage -= m_leftRisk;
        if (corner ? moreAverage > g_aiTuning.m_cornerRiskThreshold : moreAverage > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail1);
            return;
        }
        if (corner)
            moreCrowded -= m_leftRiskSum;
        else
            moreCrowded -= m_leftRiskSum;
    } else if (m_side == AVOID_RIGHT) {
        if (corner)
            moreAverage -= m_rightRisk;
        else
            moreAverage -= m_rightRisk;
        if (corner ? moreAverage > g_aiTuning.m_cornerRiskThreshold : moreAverage > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail2);
            return;
        }
        if (corner)
            moreCrowded -= m_rightRiskSum;
        else
            moreCrowded -= m_rightRiskSum;
    } else {
        float bestAverage, bestCrowded, bestLargest;        // of the best channel
        map->GetChannelRisk(Avoidance().m_leftChannel, &bestAverage, &bestCrowded, &bestLargest);
        if (corner)
            moreAverage -= bestAverage;
        else
            moreAverage -= bestAverage;
        if (corner ? moreAverage > g_aiTuning.m_cornerRiskThreshold : moreAverage > g_aiTuning.m_riskThreshold) {
            CruiseSteering();
            BLOCK_BORDER(sideTail3);
            return;
        }
        if (corner)
            moreCrowded -= bestCrowded;
        else
            moreCrowded -= bestCrowded;
    }
    if (!corner) {
        if (!(moreCrowded > g_aiTuning.m_totalRiskThreshold))
            goto target;
    } else {
        if (!(moreCrowded > g_aiTuning.m_totalCornerRiskThreshold))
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
    m_steerTime = m_cruiseTime;
}

// FUNCTION: 0x0016ae20
// Steer straight at m_target (distance in seconds once the car moves), or along the path.
void CAIPlanner::TargetSteering()
{
    m_wantsDrift = m_driftCorner;
    m_steering = true;
    CVec4 *dir = &m_steerDir;
    if (m_aimAtTarget) {
        *dir = Vec4Sub(m_target, m_driver->Position());
        float dist = dir->NormaliseLength();
        float speed = m_driver->progress.car->m_speed;
        if (speed > 1.0f) {
            m_steerTime = dist / speed;
            return;
        }
        m_steerTime = dist;
    } else {
        m_steerTime = m_spline.Direction(&m_steerDir);
    }
}

// FUNCTION: 0x0016aea0
// Notes whether this racer is ahead of the first local player in the race, all laps counted (1), or behind (2); 0 for that player
// and for a car that is simulated in full. No reader of the result was found.
void CAIPlanner::UpdateAheadOfPlayer()
{
    if (g_raceState.numLocal == 0) {
        m_aheadOfPlayer = 0;
        return;
    }
    CRacer *racer = m_racer;
    if (racer != &g_raceState.racerPool[0]) {
        CCarEntity *car = racer->progress.car;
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
// Picks the chased racer (m_chasedRacer) as the attack target when one of the two rubs along the other, this
// is a road rage, or the target goes at least 100 mph. Outside road rage a target that boosts is left alone.
void CAIPlanner::UpdateAttack()
{
    m_attackMode = ATTACK_NONE;
    if (g_raceState.numLocal)
        if (m_attacking) {
            if (m_chasedRacer == 0)
                return;
            int slot = m_chasedRacer->progress.slot;
            CCarEntity *car = (CCarEntity *)g_racerSlots[slot].m_object;
            int mode = m_racer->progress.attackMode;
            if (mode == AIMODE_NORMAL) {
                if (mode == AIMODE_NORMAL && m_chasedRacer->progress.boostBar.m_boosting)
                    return;
            }
            if (slot != m_racer->progress.rubbingSlot) {
                if (m_racer->progress.slot != m_chasedRacer->progress.rubbingSlot) {
                    if (mode == AIMODE_NORMAL) {
                        if (car->m_speed * kMpsToMph < kHundred) {
                            return;
                        }
                    }
                }
            }
            m_attackTarget = m_chasedRacer;
            m_attackMode = (m_matchSpeed != 0) + 4;      // ATTACK_CATCH_UP or ATTACK_MATCH_SPEED
        }
}

// ==== data this file owns ====
int g_aiArbitratorMonitorId = -1;                                     // 0x003F7290
bool g_aiRandomSeeded = false;                           // 0x004A1E28
// ==== end of data ====
