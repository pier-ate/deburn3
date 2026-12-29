// The camera behind the player's car in normal driving (CAMVIEW_BEHIND): it turns with the car, with a delay in yaw and pitch. Its
// place comes from the car's tuning, m_tuning ("Camera/Follow/": by default 6.8 m behind a point 2 m ahead of the car's middle). The
// views from the bumper and backwards are another class (carviewcamera.cpp).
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
const float krFollowFovWide         = 105.0f;
const float krFollowFovNormal       = 90.0f;
const float krFollowFramesPerSecond = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants440(float r) { return r * krFollowFovWide + r * krFollowFovNormal + r * krFollowFramesPerSecond; }

// FUNCTION: 0x0015e060 ?Prepare@CB3BehaviourRaceCarFollow@@
// Puts the camera behind the car at once, without the delay: it takes the car's yaw (m_yaw) and pitch (m_pitch) but not its roll,
// and is tilted up or down by the tuning's own angle.
bool CB3BehaviourRaceCarFollow::Prepare(CCamOut *out)
{
    m_turnYaw = true;
    CMatrix car;
    car = *g_slotCars[m_slot].car->m_matrix;
    if (m_flip) {
        car.row[2] = car.row[2] * -1.0f;
        car.row[0] = car.row[0] * -1.0f;
    }
    // The camera's place, first as if the car stood level and looked along z.
    CVec4 anchor;
    anchor = TransformPoint(car, m_tuning->row[1]);
    CMatrix cam;
    cam.row[0] = g_vecX;
    cam.row[1] = g_vecY;
    cam.row[2] = g_vecZ;
    cam.row[3] = g_vecOrigin;
    cam.row[3] = m_tuning->row[0];
    // Tilt it as the car is tilted up or down the road.
    float slope = car.row[2].y;
    float pitch = ATan2(slope, Sqrt(1.0f - slope * slope)) * kRadToDeg;
    m_yaw = 0.0f;
    m_pitch = pitch;
    CMatrix rot;
    rot = CMatrix::Rotation(g_camAxisX, 0.0f - pitch);
    CMatrix pitched = cam * rot;
    cam = pitched;
    // Turn it to where the car points.
    CVec4 carFwd;
    carFwd.x = car.row[2].x;
    carFwd.y = 0.0f;
    carFwd.z = car.row[2].z;
    CVec4 camFwd;
    camFwd.x = cam.row[2].x;
    camFwd.y = 0.0f;
    camFwd.z = cam.row[2].z;
    carFwd.Normalise();
    camFwd.Normalise();
    float cosine = ClampF(carFwd.Dot(camFwd), -1.0f, 1.0f);
    float ang = (kHalfPi - ATan2(cosine, Sqrt(1.0f - cosine * cosine))) * kRadToDeg;
    if (car.row[2].Dot(cam.row[0]) < 0.0f)
        ang *= -1.0f;
    if (m_turnYaw)
        m_yaw += ang;
    rot = CMatrix::Rotation(g_camUp, ang);
    CMatrix turned = cam * rot;
    cam = turned;
    // Move it to the car, and add the tuning's own angle.
    cam.row[3] = Vec4Add(turned.row[3], anchor);
    rot = CMatrix::Rotation(g_camAxisX, m_tuning->row[3].x);
    CMatrix tilted = rot * cam;
    cam = tilted;
    CVec4 *shot = &out->quat;           // the turn, and behind it the position
    GetQuatOf(*shot, cam);
    shot[1] = cam.row[3];
    GetQuatOf(*shot, cam);
    shot[1] = cam.row[3];
    out->m_fov = g_camFollowFov;
    return true;
}

// FUNCTION: 0x0015e550 ?Update@CB3BehaviourRaceCarFollow@@UAEXPAUCCamOut@@M@Z
// The damped version of Prepare: m_pitch and m_yaw follow the car's by 1 - c^n, where n = floor(60 dt + 0.5) is the number
// of frames of this step and c = 1 - the tuning's rate (PAL: raised to 1.2; for the pitch also times the speed / 50 mph, at
// most 1). The field of view grows from 90 to 110 degrees when the car boosts (m_boostRamp), and the camera then moves
// forward so that the car does not look smaller. Below 50 mph the camera is also kept out of the scenery (PlaceAt, for
// a point 5 m ahead).
void CB3BehaviourRaceCarFollow::Update(CCamOut *out, float dt)
{
    CRacer *racer = g_raceState.racers[m_slot];
    CCarEntity *car = g_slotCars[m_slot].car;
    CMatrix carPose;
    carPose = *car->m_matrix;
    // How much of the car's movement the camera follows in this step.
    float mph = car->m_speed * 2.2369363f;   // must stay a statement of its own: the game multiplies twice
    float speedShare = mph * 0.02f;
    if (speedShare > 1.0f)
        speedShare = 1.0f;
    int frames = (int)Floor(g_camFramesPerSec * dt + 0.5f);
    float pitchLag = (1.0f - m_tuning->row[2].x) * speedShare;
    float yawLag = 1.0f - m_tuning->row[2].y;
    float pitchBlend = 1.0f, yawBlend = 1.0f;
    if (g_pal50Hz) {
        // 50 Hz has fewer frames in a second (6/5). The game's exponent is (double)1.2f (0x3B1DB8).
        pitchLag = pow(pitchLag, 1.2f);
        yawLag = pow(yawLag, 1.2f);
    }
    for (int i = 0; i < frames; i++) {
        pitchBlend = pitchBlend * pitchLag;
        yawBlend = yawBlend * yawLag;
    }
    pitchBlend = 1.0f - pitchBlend;     // from here on: how far this step follows the car
    yawBlend = 1.0f - yawBlend;
    if (m_flip) {
        carPose.row[2] = carPose.row[2] * -1.0f;
        carPose.row[0] = carPose.row[0] * -1.0f;
    }
    // The camera's place, tilted and turned as far as the last frame.
    CVec4 anchor = TransformPoint(carPose, m_tuning->row[1]);
    CMatrix cam;
    cam.row[0] = g_vecX;
    cam.row[1] = g_vecY;
    cam.row[2] = g_vecZ;
    cam.row[3] = g_vecOrigin;
    cam.row[3] = m_tuning->row[0];
    float slope = carPose.row[2].y;
    m_pitch = (ATan2(slope, Sqrt(1.0f - slope * slope)) * kRadToDeg - m_pitch) * pitchBlend + m_pitch;
    CMatrix rot;
    rot = CMatrix::Rotation(g_camAxisX, 0.0f - m_pitch);
    CMatrix pitched = cam * rot;
    cam = pitched;
    rot = CMatrix::Rotation(g_camUp, m_yaw);
    CMatrix turnedBefore = cam * rot;
    cam = turnedBefore;
    // Turn it a part of the way to where the car points now.
    CVec4 carDir;
    carDir.x = carPose.row[2].x;
    carDir.y = 0.0f;
    carDir.z = carPose.row[2].z;
    CVec4 camDir;
    camDir.x = cam.row[2].x;
    camDir.y = 0.0f;
    camDir.z = cam.row[2].z;
    carDir.Normalise();
    camDir.Normalise();
    CVec4 carFwd = carDir;              // the copies must stay
    CVec4 camFwd = camDir;
    float cosine = ClampF(carFwd.Dot(camFwd), -1.0f, 1.0f);
    float ang = (kHalfPi - ATan2(cosine, Sqrt(1.0f - cosine * cosine))) * kRadToDeg;
    if (carPose.row[2].Dot(cam.row[0]) < 0.0f)
        ang *= -1.0f;
    ang *= yawBlend;                // the step turns by the damped angle
    if (m_turnYaw)
        m_yaw += ang;
    rot = CMatrix::Rotation(g_camUp, ang);
    CMatrix turned = cam * rot;
    cam = turned;
    // Move it to the car, and add the tuning's own angle.
    cam.row[3] = Vec4Add(turned.row[3], anchor);
    rot = CMatrix::Rotation(g_camAxisX, m_tuning->row[3].x);
    CMatrix tilted = rot * cam;
    cam = tilted;
    // While the car boosts the view is wider and the camera nearer.
    float rampLeft = racer->progress.boostBar.m_boostRamp - 1.0f;
    float fov = (1.0f - rampLeft * rampLeft) * (g_camFollowFovHigh - g_camFollowFov) + g_camFollowFov;
    out->m_fov = fov;
    float halfFov = fov * 0.5f;         // must stay a statement of its own, or the compiler joins the two factors
    float pull = g_camFollowPull - (1.0f / Tan(halfFov * DEG_TO_RAD)) * g_camFollowPull;
    cam.row[3].v = _mm_add_ps(cam.row[3].v, _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&pull)));   // ONLY-MATCHING: pull through its address
    out->Pose().FromMatrix(cam);
    // At low speed it could stand in a wall: keep it out.
    if (car->m_speed * 2.2369363f < g_camFollowSpeedMax) {   // the game reads the speed again
        CVec4 fromCar;
        fromCar.v = _mm_sub_ps(out->pos.v, car->m_matrix->row[3].v);
        float dist = fromCar.Length();  // computed in the game too, and not used
        (void)dist;
        CMatrix view;
        CQuatPos *pose = &out->Pose();  // must stay: the position is read again through it
        view = pose->rot.ToMatrix();
        view.row[3] = pose->pos;
        CMatrix placed = view;
        CVec4 ahead;
        ahead.v = _mm_add_ps(placed.row[3].v, (placed.row[2] * 5.0f).v);
        // `out` itself is the path (its pose is at +0x20), out->m_lens the lens.
        PlaceAt((CCamPath *)out, &ahead, (CCamLens *)out->m_lens, racer->progress.playerIndex);
    }
}

// FUNCTION: 0x0015ef00
// Gives the camera tuning of the car back.
void CB3BehaviourRaceCarFollow::Destruct()
{
    ReleaseSlot(m_tuningCar);
}
float g_camFramesPerSec = 60.0f;                         // 0x003F720C
float g_camFollowFovHigh = 110.0f;                        // 0x003F7210
float g_camFollowFov = 90.0f;                             // 0x003F7214
float g_camFollowPull = 2.3f;                             // 0x003F7218
float g_camFollowSpeedMax = 50.0f;                        // 0x003F721C

// Two tables in the form of carviewcamera.cpp's g_camEyePts / g_camAimPts with other values: where a camera stands beside the car and what it looks
// at, three points for each of twelve shots. Nothing reads them, nor the direction and the three points in front.
#include "core/vec4init.h"
CVec4F g_unread4142C0(0.0f, 0.0f, -1.0f, 0.0f);          // 0x004142C0
CVec4F g_unread4142D0[3] = { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 1.0f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) }; // 0x004142D0
CVec4F g_unreadEyePts[12][3] = {                       // 0x00414300
    { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 1.0f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) },
    { CVec4F(2.0f, 1.0f, 3.0f, 0.0f), CVec4F(-2.0f, 1.0f, 2.0f, 0.0f), CVec4F(2.0f, 2.0f, 2.0f, 0.0f) },
    { CVec4F(0.5f, 1.0f, 3.0f, 0.0f), CVec4F(1.0f, 1.5f, 2.0f, 0.0f), CVec4F(2.0f, 2.0f, 0.0f, 0.0f) },
    { CVec4F(-0.5f, 1.0f, 3.0f, 0.0f), CVec4F(-1.0f, 1.5f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 0.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f), CVec4F(-2.0f, 3.0f, -2.0f, 0.0f) },
    { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f), CVec4F(2.0f, 3.0f, -2.0f, 0.0f) },
    { CVec4F(1.8f, 0.0f, 0.5f, 0.0f), CVec4F(1.8f, 0.0f, 0.5f, 0.0f), CVec4F(1.8f, 0.0f, -1.0f, 0.0f) },
    { CVec4F(-1.8f, 0.0f, 0.5f, 0.0f), CVec4F(-1.8f, 0.0f, 0.5f, 0.0f), CVec4F(-1.8f, 0.0f, -1.0f, 0.0f) },
};
#define AIM_BACK { CVec4F(0.0f, 0.0f, -1.0f, 0.0f), CVec4F(0.0f, 0.0f, -1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f) }
CVec4F g_unreadAimPts[12][3] = {                       // 0x00414540
    AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK,
    { CVec4F(1.8f, 0.0f, 1.0f, 0.0f), CVec4F(1.8f, 0.0f, 1.0f, 0.0f), CVec4F(1.8f, 0.0f, 1.0f, 0.0f) },
    { CVec4F(-1.8f, 0.0f, 1.0f, 0.0f), CVec4F(-1.8f, 0.0f, 1.0f, 0.0f), CVec4F(-1.8f, 0.0f, 1.0f, 0.0f) },
};
#undef AIM_BACK
