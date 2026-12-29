// The reset of the AI planner (include/ai/aiplanner.h).
#include "ai/aiplanner.h"
#include "game/racers.h"

// FUNCTION: 0x00179760
// Called when an AI car is restarted or put back on the road (0x1709B0, 0x1714F0, 0x171650; 0x18C820 for a player's car that the
// AI drives) and when the AI takes over a player's car: for the rolling start (0x1935F0), after the finish (0x18C510) or on
// demand (0x18CB60).
void CAIPlanner::Reset()
{
    m_node = 0xFFFF;
    m_forceTarget = true;
    ResetLanes();
    m_behaviourState = 0;
    m_startTime = g_worldTime;
    m_behaviourEndTime = -1.0f;
    m_aimAtTarget = false;
    m_attacking = false;
    m_matchSpeed = false;
    m_owner->progress.Planner().m_restrictedAllowed = false;
    m_chasedRacer = 0;
    m_sideGap = 0.0f;
    m_aheadGap = 0.0f;
    m_linedUp = false;
    m_canBlock = false;
    m_canMatchSpeed = false;
}
