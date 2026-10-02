// AI behaviour: headlight flashing and starting an attack (config/tu_split.csv tu 458,
// 0x16A830-0x16A9F0). Placeholder names.
#include "ai/aibehaviour.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_worldTime, g_frameTime

// Flash patterns (one bit per 0.05 s), handed out in turn.
extern const unsigned g_flashPatterns[16];     // 0x003A2638
extern int g_nextFlashPattern;                  // 0x004A1E24

// FUNCTION: 0x0016a830  (NONMATCHING: only the epilogue: the game stores m_flashTime (fstp) before pop edi, this build after)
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
        if (g_aiRandom.Float() < 0.1f)
            return;
    }
    unsigned pattern = g_flashPatterns[g_nextFlashPattern];
    g_nextFlashPattern = (g_nextFlashPattern + 1) & 15;
    float time = g_aiRandom.Float() * 2.5f + 0.5f;
    m_flashPattern = pattern;
    m_flashStep = 0.05f;
    m_flashing = true;
    m_flashTime = time;
}

// FUNCTION: 0x0016a8c0  (NONMATCHING: the game keeps the redundant `and edx,1` of the rotate and tests/stores the bit with immediates; this build folds both)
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
            m_flashStep += 0.05f;
            m_flashPattern = (m_flashPattern >> 1) | ((m_flashPattern & 1) << 31);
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
