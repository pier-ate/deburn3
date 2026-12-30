// The free camera a player steers with the pad (vtable 0x3A9514), probably a tool for the developers: it stands still, moves
// with a car, turns with it, or circles round it.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <string.h>
#include "camera/flyaroundcamera.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "audio/soundmgr.h"
#include "frontend/online/lobbypage.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/rdataconst.h"
#include "camera/pathcamera.h"
#include "render/viewrender.h"

// The file's own constants, in the game's order.
const float krDebugCamMoveScale   = 0.3f;
const float krDebugCamStrafeScale = 0.6f;
const float krDebugCamAxisY       = 1.0f;
const float krDebugCamAxisZ       = 1.0f;
const float krDebugCamLiftScale   = 20.0f;
const float krDebugCamFovStep     = 1.0f;
const float krDebugCamFovScale    = 1.0f;
const float krDebugCamFovMax      = 120.0f;
const float krDebugCamFovMin      = 2.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants435(float r) { return r * krDebugCamFovStep + r * krDebugCamFovScale; }

// The game calls the matrix product and GetQuat out of line, and copies matrices row by row.
#pragma inline_depth(0)
#define CopyMatrix(d, s) do { const CMatrix &s_ = (s); (d).row[0].v = s_.row[0].v; (d).row[1].v = s_.row[1].v;     (d).row[2].v = s_.row[2].v; (d).row[3].v = s_.row[3].v; } while (0)

// FUNCTION: 0x0015bd10 ?Setup@CB3BehaviourFlyAround@@
// Prepares circling round the car (mode 3): distance, yaw and pitch (degrees) of the camera as the car sees it.
// `d` must be declared at the top and assigned.
#pragma inline_depth(255)
void CB3BehaviourFlyAround::Setup(CCamOut *out)
{
    CMatrix look;
    const CMatrix *car = g_slotCars[m_racerSlot].car->m_matrix;
    CVec4 d;
    look = ((CQuatPos *)&out->quat)->ToMatrix();
    look = CamLookAt(&look, (const CVec4 *)&car->row[3], &g_camUp);
    CMatrix basis;
    basis = *car;
    InvertRigid(&basis);
    d = TransformPoint(basis, look.row[3]);
    float l = d.Length();
    float s = d.y / l;
    m_distance = l;
    float rsq = Sqrt(kUnity - s * s);
    m_pitch = ATan2(s, rsq) * kRadToDeg;
    m_yaw = ATan2(0.0f - d.x, 0.0f - d.z) * kRadToDeg;
}

#pragma inline_depth(0)

// The camera's quat/pos re-based from the car in the old slot to the car in the new one (Update's slot change).
// The slot must be read again from c->m_racerSlot behind ToMatrix.
// FUNCTION: 0x0015bef0
void CB3BehaviourFlyAround::Retarget(int slot, CCamOut *out, CB3BehaviourFlyAround *cam)
{
    CB3BehaviourFlyAround *c = cam;
    c->m_racerSlot = slot;
    CQuatPos *qp = (CQuatPos *)&out->quat;
    CMatrix m;
#if defined(_M_IX86) && _MSC_VER < 1400
    const CMatrix *qm = &qp->ToMatrix();    // VC 7.1 leaves the temporary's slot alone; other compilers may reuse it
#else
    const CMatrix &qmRef = qp->ToMatrix();  // a reference keeps the temporary alive
    const CMatrix *qm = &qmRef;
#endif
    CopyMatrix(m, *qm);
    CCarEntity *to = g_slotCars[c->m_racerSlot].car;
    CopyMatrix(m, m * g_slotCars[c->m_prevRacerSlot].car->m_invMatrix);
    CopyMatrix(m, m * *to->m_matrix);
    c->m_prevRacerSlot = c->m_racerSlot;
    GetQuatOf(qp->rot, m);
    qp->pos.v = m.row[3].v;
}

// FUNCTION: 0x0015bff0
void CB3BehaviourFlyAround::Init(int player, int startStill)
{
    m_player = player;
    m_posed = false;
    m_racerSlot = g_raceState.racerPool[player].progress.slot;
    m_startStill = startStill;
    if (player == 0)
        strcpy(m_name, "Player 1");
    else
        strcpy(m_name, "Player 2");
    m_padIndex = 0;
    m_invertPitch = false;
    m_autoOrbit = false;
}

// FUNCTION: 0x0015c070
// Switches the camera on: it keeps the car's matrix, chooses the pad to read and begins by circling round the car, or
// with m_startStill set, standing still. The pad is the second one, or the first if the player drives with the second: so
// somebody else steers the camera.
bool CB3BehaviourFlyAround::Begin(CCamOut *out)
{
    __declspec(align(16)) CMatrix frame;    // ONLY-MATCHING: unused, gives the game's aligned stack
    unsigned char who;
    if (!g_game.input.padAssigned[(signed char)m_player])
        who = -1;
    else
        who = (unsigned char)(&g_padOfPlayer1)[(signed char)m_player];
    // The pointer local must stay: m_racerSlot is then read again behind the copy.
    CMatrix *dst = (CMatrix *)m_carMatrix;
    CopyMatrix(*dst, *g_slotCars[m_racerSlot].car->m_matrix);
    m_prevRacerSlot = m_racerSlot;
    m_autoOrbit = false;
    m_padIndex = who != 1;
    if (m_startStill == 0) {
        m_moveMode = MOVE_ORBIT;
        Setup(out);
        out->m_fov = 90.0f;
    } else {
        m_moveMode = MOVE_FREE;
    }
    return true;
}

// The pad record behind g_pads[i] (stride 0x188, +4 the pad state, +0x184 the time of the
// last meaningful input); only what Update reads is named.
struct CCamPad
{
    char  pad00[8];
    bool  m_active;                     // +0x08
    char  pad09[0x17 - 9];
    bool  m_leftThumbWasDown;                         // +0x17
    bool  m_rightThumbWasDown;                         // +0x18
    char  pad19[0x33 - 0x19];
    bool  m_leftThumbDown;                         // +0x33
    bool  m_rightThumbDown;                         // +0x34
    char  pad35[0x7c - 0x35];
    float m_leftThumb;                         // +0x7C
    float m_rightThumb;                         // +0x80
    char  pad84[0xa0 - 0x84];
    float m_rightTrigger;                         // +0xA0
    float m_leftStickX;                         // +0xA4
    float m_leftStickY;                         // +0xA8
    float m_rightStickX;                         // +0xAC
    float m_rightStickY;                         // +0xB0
};
// A player of the console (an entry of g_pads) as the camera reads him: his pad, and when he last touched it.
struct CCamPlayerRec
{
    char     pad00[4];
    CCamPad *m_pad;                     // +0x04
    char     pad08[0x184 - 8];
    float    m_lastInput;               // +0x184
};
typedef char CheckSize_CCamPlayerRec[sizeof(CCamPlayerRec) == 0x188 ? 1 : -1];

#pragma inline_depth(255)
// Sign of x as +-1.0 (sign bit with the exponent of 1.0).
static __forceinline float UnitSignF(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}
// Rotates m about `axis` by the stick value `in` (squared, sign kept) with the translation held out (zeroed around
// the product). The angle must be computed behind `saved`.
// ONLY-MATCHING: the two equal arms of `car ? .. : ..`, for the choice of registers.
static __forceinline void Turn(CMatrix &m, const CVec4 &axis, float in, float dt, const CMatrix *car)
{
    CVec4 saved = m.row[3];
    m.row[3].v = _mm_setzero_ps();
    CMatrix rot;                        // must be copied from the result row by row, through a pointer
#if defined(_M_IX86) && _MSC_VER < 1400
    const CMatrix *rt = &CMatrix::Rotation(axis, car ? UnitSignF(in) * in * in * dt * 90.0f
                                                     : UnitSignF(in) * in * in * dt * 90.0f);
#else
    const CMatrix &rtRef = CMatrix::Rotation(axis, UnitSignF(in) * in * in * dt * 90.0f);   // keeps it alive
    const CMatrix *rt = &rtRef;
#endif
    rot.row[0].v = rt->row[0].v;
    rot.row[1].v = rt->row[1].v;
    rot.row[2].v = rt->row[2].v;
    rot.row[3].v = rt->row[3].v;
    CopyMatrix(m, m * rot);
    m.row[3].v = saved.v;
}
// Must stay a wrapper: a direct call from Update changes how Retarget takes its arguments.
static __forceinline void RetargetCall(int slot, CCamOut *out, CB3BehaviourFlyAround *cam)
{
    CB3BehaviourFlyAround::Retarget(slot, out, cam);
}

#pragma inline_depth(255)
// FUNCTION: 0x0015c130 ?Update@CB3BehaviourFlyAround@@UAEXPAUCCamOut@@M@Z
// Per-frame update of the player-controlled free camera: the sticks move and turn the pose in `out`. The left thumb button
// switches the circling (MOVE_ORBIT) on and off, the right one changes between the two ways of going with the car; while the right
// trigger is held the sticks give height, roll and field of view.
void CB3BehaviourFlyAround::Update(CCamOut *out, float dt)
{
    float absTmp;
    float fwd = 0.0f, side = 0.0f, yawIn = 0.0f, pitchIn = 0.0f, liftIn = 0.0f, zoomIn = 0.0f, rollIn = 0.0f;
    if (m_prevRacerSlot != m_racerSlot)
        RetargetCall(m_racerSlot, out, this);
    // The pad: each stick, trigger and button that is used also resets the time of the player's last input.
    CCamPlayerRec *rec = (CCamPlayerRec *)&g_pads[(signed char)m_padIndex];
    float leftY = 0.0f;
    if (rec->m_pad->m_active)
        leftY = rec->m_pad->m_leftStickY;
    absTmp = Abs(leftY);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    float leftX = 0.0f;
    if (rec->m_pad->m_active)
        leftX = rec->m_pad->m_leftStickX;
    absTmp = Abs(leftX);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    float rightY = 0.0f;
    if (rec->m_pad->m_active)
        rightY = rec->m_pad->m_rightStickY;
    absTmp = Abs(rightY);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    float rightX = 0.0f;
    if (rec->m_pad->m_active)
        rightX = rec->m_pad->m_rightStickX;
    absTmp = Abs(rightX);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    float trigger = 0.0f;
    if (rec->m_pad->m_active)
        trigger = rec->m_pad->m_rightTrigger;
    absTmp = Abs(trigger);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    if (trigger != 0.0f) {
        liftIn = leftY;
        rollIn = leftX;
        zoomIn = rightY;
    } else {
        fwd = leftY;
        side = leftX;
        pitchIn = rightY;
        yawIn = rightX;
    }
    // The thumb buttons change the way it moves.
    float leftThumb = 0.0f;
    if (rec->m_pad->m_active) {
        leftThumb = rec->m_pad->m_leftThumb;
        if (!rec->m_pad->m_leftThumbDown || rec->m_pad->m_leftThumbWasDown)
            leftThumb = 0.0f;
    }
    absTmp = Abs(leftThumb);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    if (leftThumb != 0.0f) {
        if (m_moveMode != MOVE_ORBIT) {
            m_moveMode = MOVE_ORBIT;
            Setup(out);
        } else {
            m_moveMode = MOVE_FREE;
        }
    }
    float rightThumb = 0.0f;
    if (rec->m_pad->m_active) {
        rightThumb = rec->m_pad->m_rightThumb;
        if (!rec->m_pad->m_rightThumbDown || rec->m_pad->m_rightThumbWasDown)
            rightThumb = 0.0f;
    }
    absTmp = Abs(rightThumb);
    if (absTmp > 0.15f)
        rec->m_lastInput = g_audioTime;
    if (rightThumb != 0.0f) {
        switch (m_moveMode) {
        case MOVE_BESIDE_CAR:
            m_moveMode = MOVE_ON_CAR;
            break;
        default:
            m_moveMode = MOVE_BESIDE_CAR;
            break;
        }
    }
    // Carry the camera along with the car, as far as the mode asks for it.
    const CMatrix *car = g_slotCars[m_racerSlot].car->m_matrix;
    CMatrix cur;
    cur = out->Pose().ToMatrix();
    switch (m_moveMode) {
    case MOVE_ORBIT:
        CopyMatrix(cur, *car);
        break;
    case MOVE_BESIDE_CAR:
        cur.row[3] -= ((CMatrix *)m_carMatrix)->row[3];
        cur.row[3] += car->row[3];
        break;
    case MOVE_ON_CAR: {
        CMatrix look;
        CopyMatrix(look, Mat());
        InvertRigid(&look);
        CopyMatrix(cur, cur * look);
        CopyMatrix(cur, cur * *car);
        break;
    }
    }
    CMatrix *dst = &Mat();
    dst->row[0] = car->row[0];
    dst->row[1] = car->row[1];
    dst->row[2] = car->row[2];
    dst->row[3] = car->row[3];
    if (!m_invertPitch)
        pitchIn = 0.0f - pitchIn;
    // Then what the sticks ask for: a place on the circle round the car, or steps and turns of the camera itself.
    if (m_moveMode == MOVE_ORBIT) {
        CVec4 back;
        if (m_autoOrbit) {
            m_orbitAngle = m_orbitAngle + 3.0f;
            back = cur.row[2] * (0.0f - m_distance);
            cur.row[3].v = back.v;
            CMatrix rot;
            rot = CMatrix::Rotation(car->row[1], m_yaw);
            CopyMatrix(cur, cur * rot);
            rot = CMatrix::Rotation(cur.row[0], m_pitch);
            CopyMatrix(cur, cur * rot);
            rot = CMatrix::Rotation(g_camUp, m_orbitAngle);
            CopyMatrix(cur, cur * rot);
            cur.row[3] += car->row[3];      // must be written in both arms
        } else {
            m_distance = m_distance - fwd * krDebugCamMoveScale;
            m_yaw = yawIn + m_yaw;
            m_pitch = m_pitch + pitchIn;
            back = cur.row[2] * (0.0f - m_distance);
            cur.row[3].v = back.v;
            CMatrix rot;
            rot = CMatrix::Rotation(car->row[1], m_yaw);
            CopyMatrix(cur, cur * rot);
            rot = CMatrix::Rotation(cur.row[0], m_pitch);
            CopyMatrix(cur, cur * rot);
            cur.row[3] += car->row[3];
        }
    } else {
        float strafe = 0.0f - side;
        float turn = 0.0f - yawIn;
        if (fwd != 0.0f)
            cur.row[3] += cur.row[2] * (fwd * dt * 50.0f) * krDebugCamMoveScale;
        if (strafe != 0.0f)
            cur.row[3] += cur.row[0] * (strafe * dt * 50.0f) * krDebugCamStrafeScale;
        if (turn != 0.0f) {
            CVec4 axis;
            axis.x = 0.0f; axis.y = krDebugCamAxisY; axis.z = 0.0f;
            Turn(cur, axis, turn, dt, car);
        }
        if (pitchIn != 0.0f)
            Turn(cur, cur.row[0], pitchIn, dt, car);
        if (rollIn != 0.0f) {
            CVec4 axis;
            axis.x = 0.0f; axis.y = 0.0f; axis.z = krDebugCamAxisZ;
            Turn(cur, axis, rollIn, dt, car);
        } else if (liftIn != 0.0f) {
            cur.row[3] += cur.row[1] * liftIn * dt * krDebugCamLiftScale;
        }
    }
    if (zoomIn != 0.0f) {
        out->m_fov = out->m_fov - zoomIn;
        if (out->m_fov < krDebugCamFovMin)
            out->m_fov = krDebugCamFovMin;
        else if (out->m_fov > krDebugCamFovMax)
            out->m_fov = krDebugCamFovMax;
    }
    cur.Orthonormalise();
    out->Pose().FromMatrix(cur);
}
#pragma inline_depth(0)
