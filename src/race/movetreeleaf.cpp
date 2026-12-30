// Moves a car in the sphere tree of the crash camera's points of interest (0x163DF0). Also holds the axes and the spline
// matrix that the camera files read.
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
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "world/worldstream.h"          // CWorldStream::ReadyB
#include "core/rdataconst.h"
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/b3game.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/viewrender.h"
#include "world/eventdata.h"
#include "audio/sound3d.h"
#include "cg1/frustum.h"
#include "gamemodes/gamemode.h"
#include "camera/camerarig.h"
#include "camera/cameratuning.h"        // CShotTree (0x1659A0)
#include "vehicle/vehiclesim.h"         // WorldSectionAt, g_worldStreams
#include "vehicle/snapshotbuffer.h"     // g_session
#include "game/eventrequest.h"          // g_game.crashSetup2P
#include "app/appstate.h"               // g_app
#include "app/racetask.h"               // g_onlineStage
#include "core/maths.h"
#include <math.h>

// The file's own constants, in the original's order.
const float krFlowValueA  = 1.5f;                                       // the four: no reader found, the meaning is not known
const float krFlowValue30 = 30.0f;
const float krFlowValue5  = 5.0f;
const float krFlowValueB  = 1.5f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants446(float r) { return r * krFlowValueA + r * krFlowValue30 + r * krFlowValue5 + r * krFlowValueB; }

// FUNCTION: 0x00163df0
// Moves a sphere-tree leaf to `pos`. When its sphere then no longer lies wholly inside its parent's (their centres are further apart
// than the difference of the radii; m_slackSq is that difference squared), it is detached and queued for re-insertion.
void FlowMoveLeaf(const CVec4 *pos, CSphereTree *tree, SSphereNode *node)
{
    node->m_sphere.x = pos->x;
    node->m_sphere.y = pos->y;
    node->m_sphere.z = pos->z;
    SSphereNode *parent = node->m_parent;
    if (parent) {
        CVec4 d = Vec4Sub(*pos, parent->m_sphere);
        if (LengthSq(d) >= node->m_slackSq) {
            tree->RemoveChild(node);
            node->m_link.m_next = tree->m_pending.m_next;
            node->m_link.m_prev = &tree->m_pending;
            tree->m_pending.m_next->m_prev = &node->m_link;
            tree->m_pending.m_next = &node->m_link;
        }
    }
}
#include "core/startvalue.h"
#include "camera/followcamera.h"
#include "camera/pathcamera.h"
CVec4F g_camAxisX(1.0f, 0.0f, 0.0f, 0.0f);               // 0x00414AD0 only camera files read these, but they are this file's data
CVec4F g_camUp(0.0f, 1.0f, 0.0f, 0.0f);                  // 0x00414AE0
CVec4F g_camForward(0.0f, 0.0f, 1.0f, 0.0f);             // 0x00414AF0 nothing reads it
// The Hermite spline matrix, which HermiteBasis uses to move a camera between two key frames.
CVec4F g_hermiteK[4] = {                                 // 0x00414B00
    CVec4F(2.0f, -2.0f, 1.0f, 1.0f), CVec4F(-3.0f, 3.0f, -2.0f, -1.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(1.0f, 0.0f, 0.0f, 0.0f),
};
