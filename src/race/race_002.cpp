// Race management helpers (config/tu_split.csv tu 449, 0x166EB0-0x166F80).
#include "race/playerflow.h"
#include "race/placement.h"
#include "race/quat.h"
#include "game/raceobj.h"

// MERGE ITEM (include/game/raceobj.h): really CRaceObj's byte at +0x2E21E, set by several flow
// handlers (gamemodes_007, render_008, race_001/003). Placeholder name.
extern bool g_race2E21E;                // 0x004D53BE

// FUNCTION: 0x00166eb0
void CPlayerFlowPart::Reset()
{
    if ((!g_race.flag || !g_paused) && (m_flow->m_flags & PLAYERFLOW_FLAG_400))
        g_race2E21E = true;
    m_33 = false;
}

// FUNCTION: 0x00166ee0
// The placement as a matrix: rotation from the packed quaternion, translation from the position
// (the translation row's w is left as QuatToMatrix leaves it).
CMatrix CPlacement::GetMatrix() const
{
    CQuat q;
    q = UnpackQuat(m_rot);
    CMatrix m;
    m = q.ToMatrix();
    m.row[3].x = m_pos[0];
    m.row[3].y = m_pos[1];
    m.row[3].z = m_pos[2];
    return m;
}
