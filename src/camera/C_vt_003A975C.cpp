// C_vt_003A975C. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/inobject.h"
#include <xmmintrin.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "camera/C_vt_003A94FC.h"
#include "camera/C_vt_003A9C28.h"
#include "camera/C_vt_003A9AB8.h"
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

// The file's own constants, in the game's order (row 438 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShotFovWidest = 115.0f;
const float krShotFovWide   = 90.0f;
const float krShotFovNarrow = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants438(float r) { return r * krShotFovWidest; }

// FUNCTION: 0x0015dc60
bool C_vt_003A975C::Prepare(CShotParams *p)
{
    if (m_slot >= 5 && m_slot <= 7)
        p->m_fov = krShotFovNarrow;
    else
        p->m_fov = krShotFovWide;
    m_carId = ((CShotCar *)g_slotCars[m_racer].car)->m_204;
    return true;
}

// 0x000FF270 CMatrix::Orthonormalise (core/matrix.h; this = ESI), as 0x160080 needs (esc562): after a member call
// VC re-leas `&a` for the next call (the game's lea eax,[esp+0x20]) where a free function's pointer argument stays CSE'd
// in ESI. (esc564 made it the real member tree-wide, replacing esc562's TU-local CMatrixOrthoView.)

// FUNCTION: 0x0015dcb0
// GetQuatOf(q, m) (core/matrix.h): the game sets up the matrix (EAX) before the quat pointer (ECX); a member call sets `this` last (match_m35).
// Places the shot for one of the in-car/chase views (m_slot): the car's matrix with its row 3 moved to the
// eye point and, for the look-at views, turned towards the aim point; the result goes to out as a quaternion
// and position. The CVec4 operators and TransformPoint are called out of line here (inline_depth(0)).
void C_vt_003A975C::V04(CCamOut *out, float dt)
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

// (q38x) A direction and three points in the form of the table's rows; nothing reads them.
CVec4F g_unread413CC0(0.0f, 0.0f, -1.0f, 0.0f);          // 0x00413CC0
CVec4F g_unread413CD0[3] = { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 1.0f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) }; // 0x00413CD0
// (q33x: the two point tables, from core/vecdata.cpp)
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
