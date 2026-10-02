// AI planner reset (config/tu_split.csv tu 473, 0x179760-0x1797F0). See include/ai/aiplanner.h.
#include "ai/aiplanner.h"

// FUNCTION: 0x00179760
// Seven callers: the driver resets (0x1709B0 tail call, 0x1714F0, 0x171650), 0x18C69E.., 0x193852.
void CAIPlanner::Reset()
{
    m_node = -1;
    m_296 = true;
    ResetLanes();
    m_170 = 0;
    m_startTime = g_worldTime;
    m_19c = -1.0f;
    m_190 = false;
    m_191 = false;
    m_192 = false;
    m_state->m_1bf1 = false;
    m_1b8 = 0;
    m_1a8 = 0.0f;
    m_1ac = 0.0f;
    m_1b0 = false;
    m_1b1 = false;
    m_1b2 = false;
}
