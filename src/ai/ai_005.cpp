// AI planner steering state (config/tu_split.csv tu 459, 0x16A9F0-0x16AFD0). Placeholder names.
// The planner is CAIDriver+0x1A00 (include/ai/aiplanner.h); its m_racer is the racer it drives.
#include "ai/aiplanner.h"
#include "ai/aibehaviour.h"
#include "ai/aicar.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"         // g_racerSlots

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

// FUNCTION: 0x0016aa50 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Caller 0x1719EB (the planner set-up).
bool CAIPlanner::InitSteering()
{
    m_steerDir.v = _mm_setzero_ps();
    m_780 = 0.0f;
    m_steerDist = 0.0f;
    m_788 = false;
    m_steering = true;
    m_aheadOfPlayer = 0;
    m_attackMode = 0;
    m_attackTarget = 0;
    m_798 = false;
    if (!Start175A10())
        return false;
    return m_lanes.Init();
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

// FUNCTION: 0x0016ae20 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Steer straight at m_target (distance in seconds once the car moves), or along the path.
void CAIPlanner::TargetSteering()
{
    m_788 = (char)m_212;
    m_steering = true;
    if (m_190) {
        m_steerDir = Vec4Sub(m_target, m_driver->m_pos);
        float dist = m_steerDir.NormaliseLength();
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

// FUNCTION: 0x0016aea0 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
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

// FUNCTION: 0x0016af10 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Picks the chased racer (m_1b8) as the attack target when they are each other's targets, this
// racer is in attack mode (+0x2450), or the target goes at least 100 mph.
void CAIPlanner::UpdateAttack()
{
    m_attackMode = 0;
    if (g_raceState.numLocal == 0)
        return;
    if (!m_191)
        return;
    CRacer *target = m_1b8;
    if (target == 0)
        return;
    int slot = target->progress.slot;
    CCarEntity *car = (CCarEntity *)g_racerSlots[slot].m_object;
    CRacer *racer = m_racer;
    int attacking = AIOwner(racer)->m_2450;
    if (attacking == 0 && AIOwner(target)->m_11ee)
        return;
    if (slot == AIOwner(racer)->m_target || racer->progress.slot == AIOwner(target)->m_target
        || attacking != 0 || car->m_speed * 2.2369363f >= 100.0f) {
        m_attackTarget = target;
        m_attackMode = (m_192 != 0) + 4;
    }
}
