// Boost bar: starting a boost (config/tu_split.csv tu 477, 0x17A5B0-0x17A6B0). See include/score/boostbar.h.
#include "score/boostbar.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "vehicle/carentity.h"
#include "core/maths.h"

// FUNCTION: 0x0017a5b0
// Starts a boost if the bar holds at least the minimum and the recovery time since the last boost
// has passed. Part of the boost already earned towards the next bar carries over. Callers: the
// player car update (0x117F90) and the AI car update (0x105340).
bool CBoostBar::TryStart(CCarEntity *car)
{
    float now = car->m_racer->progress.time;
    if (!m_boosting && m_fill >= m_minFill &&
        (m_endTime < 0.0f || now >= m_endTime + g_minBoostRecoveryTime)) {
        m_flame = 2.0f;
        m_boosting = true;
        m_53 = false;
        m_carried = MinF(m_pending * 0.4f, m_self->m_fill / g_boostBarSizes[3]);
        m_pending = 0.0f;
        // Through a base reference, so the call stays virtual (the game doesn't devirtualise it).
        if (car->m_control == 1)
            static_cast<CStateMachine &>(g_playerFlows[car->m_racer->progress.playerIndex]).Notify(0, 0);
        m_startTime = now;
        return true;
    }
    return false;
}
