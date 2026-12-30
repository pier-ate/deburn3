// Two small parts of the player's camera flow (0x166EB0-0x166F80): switching its crash camera off, and a packed placement as a
// matrix.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/frametime.h"
#include "race/playerflow.h"
#include "race/placement.h"
#include "core/matrix.h"         // CQuat
#include "game/b3game.h"

// The file's own constant.
extern const float g_k3A1A00 = 120.0f;                   // 0x003A1A00 other files read this copy, this file does not
#define krPlacementAngle g_k3A1A00

// The original file has this constant too, but where it reads it is not known. This function only keeps it.
inline float UnplacedConstants449(float r) { return r * krPlacementAngle; }

// Switches the crash camera (CB3CrashCameraDirector) off; if it had stopped the world for a glide between two cameras, the world
// runs again.
// FUNCTION: 0x00166eb0
void CPlayerFlowPart::Reset()
{
    if ((!g_game.worldRunning || !g_gameRunning) && (m_flow->m_flags & PLAYERFLOW_BLENDING))
        g_game.runWorldRequest = true;
    m_active = false;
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
