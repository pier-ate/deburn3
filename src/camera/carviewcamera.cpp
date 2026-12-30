// The camera with a fixed place on a car (vtable 0x3A975C): the views from the bumper and to the rear, and five kinds of
// shots at the car from outside.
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
#include "core/inobject.h"
#include <xmmintrin.h>
#include "core/rdataconst.h"
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"
#include "camera/orbitcamera.h"
#include "camera/followcamera.h"
#include "camera/roadsidecamera.h"
#include "race/flowrecord.h"
#include "world/trafficsystem.h"
#include "traffic/trafficcar.h"
#include "render/viewrender.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/b3game.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "input/options.h"
#include <stdio.h>

// The file's own constants, in the game's order.
const float krShotFovWidest = 115.0f;
const float krShotFovWide   = 90.0f;
const float krShotFovNarrow = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants438(float r) { return r * krShotFovWidest; }

// FUNCTION: 0x0015dc60
bool CB3BehaviourOffset::Prepare(CShotParams *p)
{
    if (m_slot >= CARVIEW_START_1 && m_slot <= CARVIEW_START_3)
        p->m_fov = krShotFovNarrow;
    else
        p->m_fov = krShotFovWide;
    m_carMatrix = g_slotCars[m_racer].car->m_matrix;
    return true;
}

// FUNCTION: 0x0015dcb0
// The pose of the view that m_slot names (ECarView), from the car's own; the bumper view also widens by up to 25 degrees with the
// boost. The result goes to out as a quaternion and position.
void CB3BehaviourOffset::Update(CCamOut *out, float dt)
{
    if (m_slot == CARVIEW_NONE)
        return;
    CMatrix m;
    m = *m_carMatrix;
    CVec4 point;                        // the camera's own place in the car's frame, or what it looks at
    switch (m_slot) {
    case CARVIEW_REAR:
        point = *m_shotPoints;
        point.y += 0.25f;
        m.row[2] *= -1.0f;
        m.row[0] *= -1.0f;
        m.row[3] = TransformPoint(*m_carMatrix, point);
        break;
    case CARVIEW_BUMPER:
        m.row[3] = TransformPoint(*m_carMatrix, *m_shotPoints);
        {
            float missing = g_raceState.racers[m_racer]->progress.boostBar.m_boostRamp - 1.0f;
            out->m_fov = (1.0f - missing * missing) * kTwentyFive + krShotFovWide;
        }
        break;
    case CARVIEW_POINTS:
        point = TransformPoint(*m_carMatrix, m_shotPoints[1]);
        m.row[3] = TransformPoint(*m_carMatrix, m_shotPoints[0]);
        m = CamLookAt(&m, &point, &g_camUp);
        break;
    case CARVIEW_POINT_LEVEL:
        point = TransformPoint(*m_carMatrix, m_shotPoints[1]);
        m.row[3] += *m_shotPoints;
        m = CamLookAt(&m, &point, &g_camUp);
        break;
    case CARVIEW_START_1:
        point = TransformPoint(*m_carMatrix, g_camAimPts[m_point][0]);
        m.row[3] = TransformPoint(*m_carMatrix, g_camEyePts[m_point][0]);
        m = CamLookAt(&m, &point, &g_camUp);
        break;
    case CARVIEW_START_2:
        point = TransformPoint(*m_carMatrix, g_camAimPts[m_point][1]);
        m.row[3] = TransformPoint(*m_carMatrix, g_camEyePts[m_point][1]);
        m = CamLookAt(&m, &point, &g_camUp);
        break;
    case CARVIEW_START_3:
        point = TransformPoint(*m_carMatrix, g_camAimPts[m_point][2]);
        m.row[3] = TransformPoint(*m_carMatrix, g_camEyePts[m_point][2]);
        m = CamLookAt(&m, &point, &g_camUp);
        break;
    }
    CQuatPos *pose = (CQuatPos *)&out->quat;
    GetQuatOf(pose->rot, m);
    pose->pos.v = m.row[3].v;
}
extern const float g_k3A795C;

// A direction and three points in the form of the table's rows; nothing reads them.
CVec4F g_unread413CC0(0.0f, 0.0f, -1.0f, 0.0f);          // 0x00413CC0
CVec4F g_unread413CD0[3] = { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 1.0f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) }; // 0x00413CD0
// Where the camera stands and where it looks, in the car's space: 12 sets (m_point) for the views 5, 6 and 7.
CVec4F g_camEyePts[12][3] = {                            // 0x00413D00
    { CVec4F(-2.0f, 1.0f, 4.0f, 0.0f), CVec4F(2.0f, 1.0f, 3.0f, 0.0f), CVec4F(-2.0f, 2.0f, 3.0f, 0.0f) },
    { CVec4F(2.0f, 1.0f, 4.0f, 0.0f), CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 2.0f, 3.0f, 0.0f) },
    { CVec4F(1.0f, 1.0f, 4.5f, 0.0f), CVec4F(1.0f, 1.5f, 2.0f, 0.0f), CVec4F(2.0f, 2.0f, -0.5f, 0.0f) },
    { CVec4F(-1.0f, 1.0f, 4.5f, 0.0f), CVec4F(-1.0f, 1.5f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, -0.5f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 6.0f, 0.0f), CVec4F(0.0f, 0.0f, 4.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 6.0f, 0.0f), CVec4F(0.0f, 0.0f, 4.0f, 0.0f), CVec4F(2.0f, 2.0f, 2.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 4.0f, 0.0f), CVec4F(0.0f, 1.0f, 5.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 4.0f, 0.0f), CVec4F(0.0f, 1.0f, 5.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(3.0f, 1.0f, -2.0f, 0.0f), CVec4F(0.0f, 3.0f, -6.0f, 0.0f), CVec4F(-3.0f, 1.0f, -2.0f, 0.0f) },
    { CVec4F(-3.0f, 1.0f, -2.0f, 0.0f), CVec4F(0.0f, 3.0f, -6.0f, 0.0f), CVec4F(3.0f, 1.0f, -2.0f, 0.0f) },
    { CVec4F(3.0f, 2.0f, 4.0f, 0.0f), CVec4F(-3.0f, 2.0f, 4.0f, 0.0f), CVec4F(-5.0f, 2.0f, 0.0f, 0.0f) },
    { CVec4F(-3.0f, 2.0f, 4.0f, 0.0f), CVec4F(3.0f, 2.0f, 4.0f, 0.0f), CVec4F(5.0f, 2.0f, 0.0f, 0.0f) },
};
#define AIM_BACK { CVec4F(0.0f, 0.0f, -1.0f, 0.0f), CVec4F(0.0f, 0.0f, -1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f) }
CVec4F g_camAimPts[12][3] = {                            // 0x00413F40
    AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK,
    { CVec4F(0.0f, 1.0f, 3.0f, 0.0f), CVec4F(0.0f, 0.0f, 2.0f, 0.0f), CVec4F(0.0f, 0.0f, 3.0f, 0.0f) },
    { CVec4F(0.0f, 1.0f, 3.0f, 0.0f), CVec4F(0.0f, 0.0f, 2.0f, 0.0f), CVec4F(0.0f, 0.0f, 3.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.5f, 0.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.5f, 0.0f, 0.0f) },
};
#undef AIM_BACK
