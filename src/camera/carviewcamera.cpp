// The camera with a fixed place on a car (vtable 0x3A975C): the views from the bumper and to the rear, and eight kinds of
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
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"
#include "camera/orbitcamera.h"
#include "camera/mountcamera.h"
#include "camera/roadsidecamera.h"
#include "race/flowrecord.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "render/water.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/raceobj.h"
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
    if (m_slot >= 5 && m_slot <= 7)
        p->m_fov = krShotFovNarrow;
    else
        p->m_fov = krShotFovWide;
    m_carId = ((CShotCar *)g_slotCars[m_racer].car)->m_matrix;
    return true;
}

// FUNCTION: 0x0015dcb0
// Places the shot for one of the in-car/chase views (m_slot): the car's matrix with its row 3 moved to the
// eye point and, for the look-at views, turned towards the aim point; the result goes to out as a quaternion
// and position. m_carId is really a pointer to the car's matrix.
void CB3BehaviourOffset::Update(CCamOut *out, float dt)
{
    if (m_slot == 4)
        return;
    CMatrix m;
    m = *(CMatrix *)m_carId;
    CVec4 v;
    switch (m_slot) {
    case 1:
        v = *m_0c;
        v.y += 0.25f;
        m.row[2] *= -1.0f;
        m.row[0] *= -1.0f;
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, v);
        break;
    case 0:
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, *m_0c);
        {
            float d = ((CShotRacer *)g_raceState.racers[m_racer])->m_boost - 1.0f;
            out->m_10 = (1.0f - d * d) * g_k3A795C + krShotFovWide;
        }
        break;
    case 2:
        v = TransformPoint(*(CMatrix *)m_carId, m_0c[1]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, m_0c[0]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 3:
        v = TransformPoint(*(CMatrix *)m_carId, m_0c[1]);
        m.row[3] += *m_0c;
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 5:
        v = TransformPoint(*(CMatrix *)m_carId, g_camAimPts[m_08][0]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, g_camEyePts[m_08][0]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 6:
        v = TransformPoint(*(CMatrix *)m_carId, g_camAimPts[m_08][1]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, g_camEyePts[m_08][1]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 7:
        v = TransformPoint(*(CMatrix *)m_carId, g_camAimPts[m_08][2]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, g_camEyePts[m_08][2]);
        m = CamLookAt(&m, &v, &g_camUp);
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
// Where the camera stands and where it looks, in the car's space: 12 sets (m_08) for the views 5, 6 and 7.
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
