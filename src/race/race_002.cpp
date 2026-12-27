// Race management helpers (config/tu_split.csv tu 449, 0x166EB0-0x166F80).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/frametime.h"
#include "race/playerflow.h"
#include "race/placement.h"
#include "core/matrix.h"         // CQuat (was race/quat.h)
#include "game/raceobj.h"

// The file's own constants, in the game's order (row 449 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const float g_k3A1A00 = 120.0f;                   // 0x003A1A00 (q37x: the copy all code reads, none of it in this file; from widgets_007.cpp)
#define krPlacementAngle g_k3A1A00

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants449(float r) { return r * krPlacementAngle; }

// FUNCTION: 0x00166eb0
void CPlayerFlowPart::Reset()
{
    if ((!g_game.flag || !g_paused) && (m_flow->m_flags & PLAYERFLOW_FLAG_400))
        g_game.b2E21E = true;
    m_33 = false;
}

// FUNCTION: 0x00166ee0
// The placement as a matrix: rotation from the packed quaternion, translation from the position
// (the translation row's w is left as CQuat::ToMatrix leaves it).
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
