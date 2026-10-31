// Stand-ins for CAIBehaviour::UpdateFlash (0x16A8C0, this=EAX) and TryAttack (0x16A950, this=ESI, result AL),
// the callees of CAIBehaviour::Update (0x169540).
#include "ai/aibehaviour.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_worldTime

static void (*volatile g_fpFlash)();
static volatile int g_sinkFlash;
static void *volatile g_keepFlash;

void CAIBehaviour::UpdateFlash()
{
    g_sinkFlash = (int)this;
    g_fpFlash();
}

// TryAttack: the real body (src/auto/b3_ai_ai_004.cpp), so the link gives it the game's this=ESI.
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
                m_state = 4;
                duration = g_aiTuning.m_slamTimeSeconds;
            } else {
                m_state = 3;
                duration = g_aiTuning.m_steerOutTimeSeconds;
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
