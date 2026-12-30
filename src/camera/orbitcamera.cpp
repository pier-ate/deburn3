// The camera that circles round a car (vtable 0x3A94FC), used after a takedown (race/incamerastate.cpp). CChaseState is the same
// object seen by its Setup.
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
const float krChaseLargestAngle  = 35.0f;
const float krChaseLargestHeight = 5.5f;

// FUNCTION: 0x0015ef20 ?Setup@CChaseState@@QAEXHH@Z
// Sets the camera up for the car of racer `slot`. The mode (EChaseSetup) gives the angle from straight behind (circling starts at
// 90 degrees on a blocked piece of road, else at 35) and the speed it turns at. The side is the one with a free lane, or follows
// from the car's place across its lane, the other way round on a blocked piece. The camera starts on that side and swings round
// behind the car to the other. The search along the road goes over one node only, the car's own (n is 1).
void CChaseState::Setup(int slot, int mode)
{
    m_racerSlot = slot;
    m_height = 2.0f;
    m_radius = 6.0f;
    m_lookHeight = 0.0f;
    m_74 = true;
    CCarEntity *car = g_slotCars[slot].car;
    CRoadSeg *lane = car->m_racer->progress.roadSegment;
    float angle;
    unsigned short idx = car->m_racer->progress.roadNode;
    // The angle from straight behind, and whether it turns.
    if (mode == CHASE_CIRCLE) {
        if ((lane->m_track->m_nodes[idx].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
            angle = 90.0f;
        else
            angle = krChaseLargestAngle;
        m_angularSpeed = 60.0f;
    } else {
        m_angularSpeed = 0.0f;
        if (mode == CHASE_FROM_BEHIND)
            angle = 0.0f;
        else
            angle = 90.0f;
    }
    // The side of the car.
    CRoadNode *node = &lane->m_track->m_nodes[idx];
    bool onLeft;
    if (node->m_seg[0] == 0xFF) {
        onLeft = false;
    } else if (node->m_seg[1] == 0xFF) {
        onLeft = true;
    } else {
        const CMatrix *live = car->m_matrix;
        float across = AILaneOffset(lane, idx, &live->row[3]);
        unsigned short n = 1;
        bool found = false;
        do {
            n--;
            if ((lane->m_track->m_nodes[idx].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
                found = true;
                break;
            }
            ++idx;
            if (idx >= lane->m_track->m_count) {
                if (!lane->m_track->m_loops)
                    break;
                idx = 0;
            }
        } while (n != 0);
        if (!found)
            onLeft = across > 0.5f;
        else
            onLeft = 0.5f > across;
    }
done:
    m_yawOffset = 180.0f;
    if (onLeft) {
        m_yawOffset = 180.0f - angle;
        m_sideSign = 1.0f;
    } else {
        m_yawOffset = angle + 180.0f;
        m_sideSign = -1.0f;
    }
}

// FUNCTION: 0x0015f0a0
// Enter: takes the direction of the lane as the frame that the circle lies in (Emit), which Update keeps, and works out a first
// pose. That pose is not the one Update starts from: it is straight in front of the car, whatever m_angle says, and `lift` is
// added to the car's height instead of the road's (sic). No ground snap and no Place. Which vector is used for what must stay.
bool CB3BehaviourRotate::Prepare(CCamOut *out)
{
    CCarEntity *car = g_slotCars[m_slot].car;
    const CMatrix *live = car->m_matrix;
    out->m_fov = 60.0f;
    m_angle = m_startAngle;
    CVec4 laneDir;
    AILaneForward((CAILaneView *)car->m_racer->progress.roadSegment, car->m_racer->progress.roadNode, &laneDir);
    Emit((CCamCtl *)m_matRaw, car, &laneDir);
    float lim = krChaseLargestHeight - m_height;
    float rise = live->row[3].y - Mat().row[3].y;
    float lift = MinF(rise, lim);
    Mat().row[3].v = live->row[3].v;
    Mat().row[3].y += lift;
    // Its place on the circle, and from there the look at the car.
    CVec4 fromCar;
    fromCar.x = 0.0f;
    fromCar.y = m_height;
    fromCar.z = m_radius;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), fromCar);
    CVec4 at;
    at.v = live->row[3].v;
    at.y = m_lookHeight + at.y;
    CVec4 look;
    look = Vec4Sub(at, pose.row[3]);
    look.Normalise();
    CMatrix basis = LookBasisCall(look, g_camUp);
    basis.row[3] = pose.row[3];
    CMatrix placed = basis;
    pose = placed;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = placed.row[3].v;
    return true;
}

// FUNCTION: 0x0015f270 ?Update@CB3BehaviourRotate@@
// Orbits the followed car: the camera sits on a circle (angle m_angle, 180 = behind; radius m_radius, height m_height) around the
// car, lifted where the ground rises, and looks at the car; the shot's pose goes to `out`. A car that flies is followed up only
// until the camera is krChaseLargestHeight above the road.
void CB3BehaviourRotate::Update(CCamOut *out, float dt)
{
    m_angle += m_side * (m_angularSpeed * dt);
    CCarEntity *car = g_slotCars[m_slot].car;
    const CMatrix *live = car->m_matrix;
    CVec4 eye;
    SubjectEye(car, &eye);
    float &y = eye.y;                   // must stay a reference
    float lift = MinF(live->row[3].y - y, krChaseLargestHeight - m_height);
    Mat().row[3].v = live->row[3].v;
    y += lift;
    Mat().row[3].y = y;
    // Its place on the circle, at least a metre above the ground (SnapToGroundShort only ever lifts a point).
    float rad = m_angle * kDegToRad;
    CVec4 onCircle;
    onCircle.x = Sin(rad);
    onCircle.y = Cos(rad);
    onCircle = onCircle * m_radius;
    CVec4 fromCar;
    fromCar.x = onCircle.x;
    fromCar.y = m_height;
    fromCar.z = onCircle.y;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), fromCar);
    pose.row[3].y -= 1.0f;
    pose.row[3] = SnapToGroundShort(&pose.row[3], m_stream);
    pose.row[3].y += 1.0f;
    // From there it looks at the car.
    CVec4 at;
    at.v = live->row[3].v;
    at.y = m_lookHeight + at.y;
    CVec4 look;
    look = Vec4Sub(at, pose.row[3]);
    look.Normalise();
    CMatrix basis = LookBasisCall(look, g_camUp);
    basis.row[3] = pose.row[3];
    CMatrix placed = basis;
    pose = placed;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = placed.row[3].v;
    out->m_fov = 60.0f;
    Place((CCamPath *)out, (int)out->m_lens, fromCar.Length() - car->m_boundRadius, m_stream);
}
