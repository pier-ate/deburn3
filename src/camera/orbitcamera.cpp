// The camera that circles round a car (vtable 0x3A94FC), used after a takedown among others. CChaseState is the same object
// seen by its Setup.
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
const float krChaseLargestAngle  = 35.0f;
const float krChaseLargestHeight = 5.5f;

// The shot subject as SubjectEye sees it.
struct CShotLiveEye
{
    char  pad00[0x30];
    CVec4 m_pos;                // +0x30
};

// The car object of a slot as the camera sees it (the racer holding the lane and segment at +0x13F4, the
// live record whose +0x30 is the position at +0x204), and the lane's segment table.
struct CChaseCar
{
    char          pad00[0x204];
    CShotLiveEye *m_live;       // +0x204
    char          pad208[0x13F4 - 0x208];
    CKeyObj      *m_key;        // +0x13F4
};
struct CLaneSeg                 // 10 bytes
{
    char          pad00[3];
    unsigned char m_type;       // +3 (low 3 bits: 5 = corner)
    unsigned char m_4;          // +4 0xFF = no outer lane
    unsigned char m_5;          // +5 0xFF = no inner lane
    char          pad06[4];
};
struct CLaneTable
{
    char            pad00[8];
    CLaneSeg       *m_segs;     // +8
    unsigned short  m_count;    // +0xC
    bool            m_wrap;     // +0xE
};
struct CLaneHolder { char pad00[4]; CLaneTable *m_table; };

// FUNCTION: 0x0015ef20 ?Setup@CChaseState@@QAEXHH@Z
// Sets the camera up for the car of racer `slot`. The mode gives the angle from straight behind (0: 90 degrees, 1: 0, 2: 90 on
// a road segment of type 5, else 35) and the speed it turns at (60 degrees a second in mode 2, else 0). The side is the one
// with a free lane, or follows from the car's place across the road and whether a segment of type 5 comes next.
void CChaseState::Setup(int slot, int mode)
{
    m_racerSlot = slot;
    m_height = 2.0f;
    m_radius = 6.0f;
    m_lookHeight = 0.0f;
    m_74 = true;
    CChaseCar *car = (CChaseCar *)g_slotCars[slot].car;
    CLaneHolder *lane = (CLaneHolder *)car->m_key->m_road;
    float ang;
    unsigned short idx = car->m_key->m_roadNode;
    if (mode == 2) {
        if ((lane->m_table->m_segs[idx].m_type & 7) == 5)
            ang = 90.0f;
        else
            ang = krChaseLargestAngle;
        m_angularSpeed = 60.0f;
    } else {
        m_angularSpeed = 0.0f;
        if (mode == 1)
            ang = 0.0f;
        else
            ang = 90.0f;
    }
    CLaneSeg *seg = &lane->m_table->m_segs[idx];
    bool inner;
    if (seg->m_4 == 0xFF) {
        inner = false;
    } else if (seg->m_5 == 0xFF) {
        inner = true;
    } else {
        CShotLiveEye *live = car->m_live;
        float d = AILaneOffset((CAISegHolder *)lane, idx, &live->m_pos);
        unsigned short n = 1;
        bool found = false;
        do {
            n--;
            if ((lane->m_table->m_segs[idx].m_type & 7) == 5) {
                found = true;
                break;
            }
            ++idx;
            if (idx >= lane->m_table->m_count) {
                if (!lane->m_table->m_wrap)
                    break;
                idx = 0;
            }
        } while (n != 0);
        if (!found)
            inner = d > 0.5f;
        else
            inner = 0.5f > d;
    }
done:
    m_yawOffset = 180.0f;
    if (inner) {
        m_yawOffset = 180.0f - ang;
        m_sideSign = 1.0f;
    } else {
        m_yawOffset = ang + 180.0f;
        m_sideSign = -1.0f;
    }
}

// FUNCTION: 0x0015f0a0
// Enter: the orbit camera's first pose. Same maths as Update but the basis is built facing along the
// lane (AILaneRight2 + Emit), there is no ground snap and no Place. Which vector is used for what must stay.
bool CB3BehaviourRotate::Prepare(CCamOut *out)
{
    CFollowCar *car = (CFollowCar *)g_slotCars[m_slot].car;
    CFollowLive *live = car->m_live;
    out->m_fov = 60.0f;
    m_angle = m_startAngle;
    CVec4 right;
    AILaneRight2(car->m_drv->m_view, car->m_drv->m_node, &right);
    Emit((CCamCtl *)m_matRaw, (CShotSubject *)car, &right);
    float lim = krChaseLargestHeight - m_height;
    float rise = live->m_pos.y - Mat().row[3].y;
    float h = MinF(rise, lim);
    Mat().row[3].v = live->m_pos.v;
    Mat().row[3].y += h;
    CVec4 p;
    p.x = 0.0f;
    p.y = m_height;
    p.z = m_radius;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), p);
    CVec4 at;
    at.v = live->m_pos.v;
    at.y = m_lookHeight + at.y;
    CVec4 d;
    d = Vec4Sub(at, pose.row[3]);
    d.Normalise();
    CMatrix m = LookBasisCall(d, g_camUp);
    m.row[3] = pose.row[3];
    CMatrix r = m;
    pose = r;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = r.row[3].v;
    return true;
}

// FUNCTION: 0x0015f270 ?Update@CB3BehaviourRotate@@
// Orbits the followed car: the camera sits on a circle (angle m_angle, radius m_radius, height m_height) around the
// car's eye point, snapped onto the ground, and looks at the car; the shot's pose goes to `out`.
void CB3BehaviourRotate::Update(CCamOut *out, float dt)
{
    m_angle += m_side * (m_angularSpeed * dt);
    CFollowCar *car = (CFollowCar *)g_slotCars[m_slot].car;
    CFollowLive *live = car->m_live;
    CVec4 eye;
    SubjectEye((CShotSubject *)car, &eye);
    float &y = eye.y;                   // must stay a reference
    float h = MinF(live->m_pos.y - y, krChaseLargestHeight - m_height);
    Mat().row[3].v = live->m_pos.v;
    y += h;
    Mat().row[3].y = y;
    float rad = m_angle * kDegToRad;
    CVec4 off;
    off.x = Sin(rad);
    off.y = Cos(rad);
    off = off * m_radius;
    CVec4 p;
    p.x = off.x;
    p.y = m_height;
    p.z = off.y;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), p);
    pose.row[3].y -= 1.0f;
    pose.row[3] = SnapToGroundShort(&pose.row[3], m_stream);
    pose.row[3].y += 1.0f;
    CVec4 at;
    at.v = live->m_pos.v;
    at.y = m_lookHeight + at.y;
    CVec4 d;
    d = Vec4Sub(at, pose.row[3]);
    d.Normalise();
    CMatrix m = LookBasisCall(d, g_camUp);
    m.row[3] = pose.row[3];
    CMatrix r = m;
    pose = r;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = r.row[3].v;
    out->m_fov = 60.0f;
    Place((CCamPath *)out, (int)out->m_lens, p.Length() - car->m_radius, m_stream);
}
