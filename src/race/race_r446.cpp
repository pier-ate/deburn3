// race_r446. Part of race_001.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/rdataconst.h"            // g_k3A7F34
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/water.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "cg1/frustum.h"
#include "gamemodes/gamemode.h"
#include "camera/C_vt_003A93D0.h"
#include "camera/cameratuning.h"        // CShotTree (0x1659A0)
#include "vehicle/vehiclesim.h"         // WorldSectionAt, g_worldStreams
#include "vehicle/netsnapshot.h"        // g_session
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "app/appstate.h"               // g_app
#include "app/racetask.h"               // g_fe_5A3759
#include "core/maths.h"
#include <math.h>

// The file's own constants, in the game's order (row 446 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFlowValueA  = 1.5f;                                       // the four: no reader found, the meaning is not known
const float krFlowValue30 = 30.0f;
const float krFlowValue5  = 5.0f;
const float krFlowValueB  = 1.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants446(float r) { return r * krFlowValueA + r * krFlowValue30 + r * krFlowValue5 + r * krFlowValueB; }

// FUNCTION: 0x00163df0
// Moves a sphere-tree leaf to `pos`; once it has drifted out of its parent's slack it is detached
// and queued for re-insertion (tree=EDI, node=ESI, pos=EAX).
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
#include "camera/C_vt_003A9C28.h"
#include "camera/C_vt_003A93BC.h"
CVec4F g_camRight(1.0f, 0.0f, 0.0f, 0.0f);               // 0x00414AD0 (q33x: from core/vecdata.cpp; only camera files read them, but the
CVec4F g_camUp(0.0f, 1.0f, 0.0f, 0.0f);                  // 0x00414AE0  address is among this file's data, row 446)
CVec4F g_camForward(0.0f, 0.0f, 1.0f, 0.0f);             // 0x00414AF0 (q38x: nothing reads it)
// (q38x: from camera/cameratuning.cpp, for the same reason; q27x) All 16 numbers: only the first was there, so HermiteBasis read 15 numbers of the
// neighbours and a camera between two key frames stood anywhere.
CVec4F g_hermiteK[4] = {                                 // 0x00414B00 (q34x: vectors with a constructor, as its block says)
    CVec4F(2.0f, -2.0f, 1.0f, 1.0f), CVec4F(-3.0f, 3.0f, -2.0f, -1.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(1.0f, 0.0f, 0.0f, 0.0f),
};
