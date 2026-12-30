// The camera rig (CCamRig: a camera placed relative to a car, which it looks at, follows or chases) and the camera class
// that uses it (vtable 0x3A93D0), which can also glide from one placement to the next.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/anglesdeg.h"             // AtanDeg
#include "camera/camerarig.h"
#include "core/conv.h"
#include "core/maths.h"
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"
#include "race/flowrecord.h"
#include "assets/progressiondata.h"
#include "core/rdataconst.h"

extern void __stdcall InvertRigid(CMatrix *m);    // 0x40AE0 (render/viewrender.cpp)

// FUNCTION: 0x00159c00 ?Release@CB3BehaviourAftermath@@UAEXH@Z
void CB3BehaviourAftermath::Release(int)
{
    m_fixed = false;
}

// FUNCTION: 0x00159c10
// The field of view (degrees) that shows `rise` metres at the distance `run`, held between g_camFovMin and g_camFovMax.
float __stdcall FovToShow(float rise, float run)
{
    float deg = AtanDeg(rise / run);
    return ClampF(deg, g_camFovMin, g_camFovMax);
}

// Must stay under inline_depth(0), alone: the game calls TransformPoint here, but expands Sin and Cos.
#pragma inline_depth(0)
static __forceinline void TransformPointOutOfLine(CVec4 *out, const CMatrix &m, const CVec4 &p)
{
    out->v = TransformPoint(m, p).v;
}
#pragma inline_depth()
// FUNCTION: 0x00159c90 Solve
// The point (distance * sin angle, height, distance * cos angle) placed in the frame of the basis rows 0-2 with `dir` as the
// origin row. The angle is in degrees, the distance is dir->w. The order of the parameters must stay.
void Solve(CVec4 *out, const CVec4 *dir, const CMatrix *basis, float angle, float height)
{
    CVec4 p;
    float w = dir->w;
    float rad = angle * DEG_TO_RAD;
    CVec4 sc;
    sc.x = Sin(rad);
    sc.y = Cos(rad);
    float scale = w;
    sc.v = _mm_mul_ps(sc.v, _mm_load1_ps(&scale));
    p.x = sc.x;
    p.y = height;
    p.z = sc.y;
    CMatrix m;
    m.row[0].v = basis->row[0].v;
    m.row[1].v = basis->row[1].v;
    m.row[2].v = basis->row[2].v;
    m.row[3].v = dir->v;
    TransformPointOutOfLine(out, m, p);
}

#pragma inline_depth()

// The cross line's point under ctx (NearestPointOnRoad returns the result slot it is given).
static __forceinline __m128 CrossLinePoint(CRacer *o, CVec4 *ctx)
{
    CVec4 t;
    return ((CVec4 *)NearestPointOnRoad(o, (unsigned)&t, (CWorldPos *)ctx))->v;
}

// FUNCTION: 0x00159d60 ?Start@CCamRig@@QAEXHPAUCRigOwner@@PBUCVec4@@HMHH_N@Z
// Starts the rig at a fixed place beside a car: pos: the place in the car's frame (Select), its y the height above the ground
// (above the road's cross line when onCrossLine is set); aim: ERigAim, aspect: the lens's aspect ratio (raw bits), stream: also
// the crash record. Then turns it to the car (Resume).
struct CRigOwner { char pad00[0x40]; CCarEntity *m_car; };     // CB3ChildBody (race/flowrecord.h)
// ONLY-MATCHING: CCamRig::m_owner as a volatile, so that it is read again where it is used.
#define OWNER_READ_LATE (*(CRigOwner *MATCH_VOLATILE *)&m_owner)
void CCamRig::Start(int mode, CRigOwner *owner, const CVec4 *pos, int aim, float fov, int aspect, int streamIndex, bool onCrossLine)
{
    CONV_STACK_THIS(); CONV_STACK(aim); CONV_STACK(fov); CONV_STACK(aspect); CONV_STACK(streamIndex); CONV_STACK(onCrossLine);
    m_mode = mode;
    OWNER_READ_LATE = owner;
    m_offset = *pos;
    m_fov = fov;
    m_aim = aim;
    m_stream = streamIndex;
    m_onCrossLine = onCrossLine;
    ((CCamCtl *)this)->Select(OWNER_READ_LATE->m_car);
    CMatrix *m = &m_mat;
    m->row[0].v = g_vecX.v;
    m->row[1].v = g_vecY.v;
    m->row[2].v = g_vecZ.v;
    m->row[3].v = g_vecOrigin.v;
    m_mat.row[3] = TransformPoint(m_look, m_offset);
    CVec4 *p = &m_mat.row[3];           // must be taken behind the assignment
    int stream = m_stream;
    CVec4 ground;
    if (m_onCrossLine) {
        CB3CrashAnalyser *rec = &g_flowRecords[stream];
        CRacer *racer = rec->m_entries[rec->m_cur].m_car->m_racer;
        CVec4 tmp;
        ground.v = ((CVec4 *)NearestPointOnRoad(racer, (unsigned)&tmp, (CWorldPos *)p))->v;
    } else {
        ground.v = SnapToGround(p, stream).v;
    }
    m_mat.row[3].y = m_offset.y + ground.y;
    Resume(*(float *)&aspect);
}

struct CB3ChildBody;
struct CFlowShotCtl;

// Sign of x as +-1.0 (sign bit with the exponent of 1.0).
static __forceinline float UnitSign(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}
// 0x0015A030; described at its FUNCTION line below. The number of named locals must stay as it is.
void CCamRig::Resume(float aspect)
{
    if (m_aim != RIGAIM_CHASE && m_aim != RIGAIM_CHASE_FAST && m_aim != RIGAIM_CHASE_PITCH) {
        CVec4 eye;
        switch (m_aim) {
        case RIGAIM_CAR_ONCE:
        case RIGAIM_CAR:
            eye = m_owner->m_car->m_matrix->row[3];
            break;
        case RIGAIM_MIRROR: {
            CVec4 p;
            p = m_offset;
            p.x = 0.0f - p.x;
            p.z = 0.0f - p.z;
            eye = TransformPoint(m_look, p);
            break;
        }
        case RIGAIM_POINT: {
            CVec4 dir = m_carPos;
            dir.w = m_aimDistance;
            Solve(&eye, &dir, &m_look, m_aimAngle, 0.0f);
            break;
        }
        }
        m_mat = CamLookAt(&m_mat, &eye, &g_camUp);
        return;
    }
    CVec4 d;
    d.v = _mm_sub_ps(m_owner->m_car->m_matrix->row[3].v, m_mat.row[3].v);
    float len = d.Length();
    float yaw = ATan2(d.x, d.GetZ()) * RAD_TO_DEG;
    float s = d.y / len;
    float pitch;
    if (Abs(1.0f - Abs(s)) <= kNearZero)
        pitch = UnitSign(s) * 90.0f;
    else
        pitch = ATan2(s, Sqrt(1.0f - s * s)) * RAD_TO_DEG;
    pitch = 0.0f - pitch;
    if (m_aim == RIGAIM_CHASE || m_aim == RIGAIM_CHASE_FAST) {
        float shown = (m_aim == RIGAIM_CHASE) ? g_camShownWidthA : g_camShownWidthB;     // metres the picture shows at the car
        Vec4Sub(m_owner->m_car->m_matrix->row[3], m_mat.row[3]).Length();     // the game computes this distance too, and does not use it
        m_fov = (ClampF(AtanDeg(shown / Vec4Sub(m_owner->m_car->m_matrix->row[3], m_mat.row[3]).Length()), g_camFovMin, g_camFovMax) - m_fov) * g_camFovBlend + m_fov;
    }
    float limSide, limUp;
    if (m_aim == RIGAIM_CHASE_FAST) {
        limSide = m_fov * g_camDeadZoneSideB;
        limUp = m_fov / aspect * g_camDeadZoneUpB;
    } else {
        limSide = m_fov * g_camDeadZoneSideA;
        limUp = m_fov / aspect * g_camDeadZoneUpA;
    }
    if (Abs(pitch) > limUp)
        pitch = pitch - UnitSign(pitch) * limUp;
    else
        pitch = 0.0f;
    if (m_aim == RIGAIM_CHASE || m_aim == RIGAIM_CHASE_FAST) {
        if (m_look.row[0].Dot(d) > 0.0f)
            yaw = yaw - limSide;
        else
            yaw = limSide + yaw;
    }
    CVec4 saved;
    saved.v = m_mat.row[3].v;
    m_mat.row[3].v = _mm_setzero_ps();
    CMatrix rot;
    rot = CMatrix::Rotation(m_mat.row[1], yaw);
    {
        CMatrix prod = m_mat * rot;
        m_mat = prod;
    }
    rot = CMatrix::Rotation(m_mat.row[0], pitch);
    {
        CMatrix prod = m_mat * rot;
        m_mat = prod;
    }
    float r = m_mat.row[0].y;
    float roll = ATan2(r, Sqrt(1.0f - r * r)) * RAD_TO_DEG;
    rot = CMatrix::Rotation(m_mat.row[2], 0.0f - roll);
    {
        CMatrix prod = m_mat * rot;
        m_mat = prod;
    }
    m_mat.row[3].v = saved.v;
}

// FUNCTION: 0x00159e80 FlowShotSetup
// Sets a rig up for a shot of the crash camera, by an angle round the car, a height and a distance (Start takes a place): the
// rig is put there, and unless keepHeight is set its height then counts from the ground (from the cross line when onCrossLine is
// set); then it is turned to its aim (Resume).
// mode: ERigMove, pos: the car's place, angle: round the car in degrees, 180 = behind it, out: the rig, aim: ERigAim, entry: that of
// its car, ctl: the car's frame, look: the inverse of that frame, aspect: the lens's aspect ratio (raw bits), idx: the
// crash record.
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float angle, CMatrix *out, int aim, CB3ChildBody *entry,
                              float height, float distance, float fov, float aimDistance, CFlowShotCtl *ctl, CMatrix *look,
                              int aspect, int idx, bool onCrossLine, bool keepHeight)
{
    CONV_STACK(out); CONV_STACK(aim); CONV_STACK(entry); CONV_STACK(height); CONV_STACK(distance); CONV_STACK(fov);
    CONV_STACK(aimDistance); CONV_STACK(ctl); CONV_STACK(look); CONV_STACK(aspect); CONV_STACK(idx); CONV_STACK(onCrossLine);
    CONV_STACK(keepHeight);
    CCamRig *rig = (CCamRig *)out;
    CCamRig *v = (CCamRig *)out;        // must stay a second pointer
    CB3CrashAnalyser *rec;
    rig->m_angle = angle;
    rig->m_fov = fov;
    rig->m_mode = mode;
    rig->m_height = height;
    v->m_owner = (CRigOwner *)entry;
    rig->m_aimDistance = aimDistance;
    rig->m_aimAngle = 180.0f + angle;
    int shot = *(MATCH_VOLATILE int *)&idx;     // ONLY-MATCHING: volatile, read before the matrix copy
    rig->m_look = *(CMatrix *)ctl;
    {
        *(&v->m_aim) = aim;         // must stay in a block of its own
    }
    v->m_onCrossLine = onCrossLine;
    v->m_stream = shot;

    CVec4 *dir = &rig->m_carPos;
    dir->x = pos->x;
    dir->y = pos->y;
    dir->z = pos->z;
    rig->m_carPos.w = distance;
    {
        CMatrix *m = &rig->m_mat;
        m->row->v = g_vecX.v;
        m->row[1].v = g_vecY.v;
        m->row[2].v = g_vecZ.v;
        m->row[3].v = g_vecOrigin.v;
    }
    {
        CVec4 *p = &rig->m_mat.row[3];
        Solve(p, dir, &rig->m_look, rig->m_angle, rig->m_height);
        rig->m_offset.v = TransformPoint(*look, *p).v;
        if (!keepHeight) {
            CVec4 ground;
            if (rig->m_onCrossLine != 0) {
                rec = &g_flowRecords[rig->m_stream];
                CRacer *racer = rec->m_entries[rec->m_cur].m_car->m_racer;
                CVec4 tmp;
                ground.v = ((CVec4 *)NearestPointOnRoad(racer, (unsigned)&tmp, (CWorldPos *)p))->v;
            } else {
                ground.v = SnapToGround(p, rig->m_stream).v;
            }
            rig->m_mat.row[3].y = rig->m_offset.y;
            rig->m_mat.row[3].y += ground.y;
        }
    }
    rig->Resume(*(float *)&aspect);
}

// FUNCTION: 0x0015a030 ?Resume@CCamRig@@QAEXM@Z
// Points a rig that has just been placed at what m_aim says. The three chasing kinds turn until the car is a share of the field of
// view (g_camDeadZoneSideA/B, g_camDeadZoneUpA/B) from the middle of the picture, on the side it comes from (RIGAIM_CHASE_PITCH
// only in height), then level the roll. (The body stands behind Start above.)
#pragma inline_depth()
#pragma inline_depth(0)

// FUNCTION: 0x0015a710
// Puts the rig at its angle and distance from the subject, and keeps that place relative to the subject (m_offset).
void CCamRig::PlaceByAngle()
{
    CMatrix look;
    for (int i = 0; i < 4; i++)
        look.row[i].v = m_look.row[i].v;
    InvertRigid(&look);
    CVec4 *p = &m_mat.row[3];
    Solve(p, &m_carPos, &m_look, m_angle, m_height);
    m_offset.v = TransformPoint(look, *p).v;
}

#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
extern float g_camDropMax;              // 0x003F7134 (25.0)
extern float g_camDropMaxTour;          // 0x003F7138 (45.0)

// FUNCTION: 0x0015a790 ?Refresh@CCamRig@@QAEXXZ
// Moves the rig with its car. RIGMOVE_ROAD: with the car's place on the road, at its height above the ground or the cross line;
// RIGMOVE_CAR: with the car itself, but at most 25 m above the road (45 m for the last of the 100 crash events).
#pragma inline_depth()
void CCamRig::Refresh()
{
    {
        CVec4 eye;
        if (m_mode == RIGMOVE_ROAD) {
            CCarEntity *s = OWNER_READ_LATE->m_car;
            SubjectEye(s, &eye);
        } else {
            eye.v = m_owner->m_car->m_matrix->row[3].v;
        }
        m_look.row[3].v = eye.v;
        m_carPos.x = eye.x;
        m_carPos.y = eye.y;
        m_carPos.z = eye.z;
    }
    PlaceByAngle();
    m_mat.row[3] = TransformPoint(m_look, m_offset);
    CVec4 *p = &m_mat.row[3];
    if (m_mode == RIGMOVE_ROAD) {
        CVec4 r;
        if (m_onCrossLine) {
            CB3CrashAnalyser *rec = &g_flowRecords[m_stream];
            r.v = CrossLinePoint(rec->m_entries[rec->m_cur].m_car->m_racer, p);
        } else {
            r.v = SnapToGround(p, m_stream).v;
        }
        m_mat.row[3].y = m_offset.y + r.y;
    } else if (m_mode == RIGMOVE_CAR) {
        int idx = FindCrashEventIndex(g_tourEvent) + 1;
        CVec4 r;
        r.v = CrossLinePoint(m_owner->m_car->m_racer, p);
        float height = m_mat.row[3].y - r.y;
        if (idx == 100)
            height = MinF(height, g_camDropMaxTour);
        else
            height = MinF(height, g_camDropMax);
        m_mat.row[3].y = height + r.y;
    }
}
#pragma inline_depth(0)

// FUNCTION: 0x0015a970 ?Prepare@CCamRig@@QAEXM@Z
// Brings the rig matrix up to date for this frame: the fixed kinds look at their point like Resume;
// the chasing kinds turn after the car only as far as it is out of a zone round the middle of the picture (shares of the
// field of view); while it is inside, the pitch goes back to level. The roll is levelled, and the basis is re-orthonormalised (0xFF270).
// Must stay: the products in blocks of their own, and the angles through q and ang.
#pragma inline_depth()
void CCamRig::Prepare(float aspect)
{
    CCamRig *rig = this;                // must stay a second pointer
    if (m_aim == RIGAIM_CAR_ONCE)
        return;
    if (m_aim == RIGAIM_CHASE || m_aim == RIGAIM_CHASE_FAST || m_aim == RIGAIM_CHASE_PITCH) {
        CMatrix *car = m_owner->m_car->m_matrix;
        CMatrix look;
        look = m_mat;
        InvertRigid(&look);
        CVec4 *carPos = &car->row[3];
        // Where the car stands in the picture, in degrees from its middle.
        CVec4 toCar;
        toCar.v = TransformPoint(look, *carPos).v;
        float len = toCar.Length();
        float yaw = ATan2(toCar.x, toCar.GetZ()) * RAD_TO_DEG;
        float s = toCar.y / len;
        float up = ATan2(s, Sqrt(1.0f - s * s)) * RAD_TO_DEG;
        float pitch = 0.0f - up;    // must stay a statement of its own, or the compiler folds the sign into the factor
        // How far from the middle it may be before the camera turns.
        float limSide, limUp;
        if (m_aim == RIGAIM_CHASE_FAST) {
            limSide = g_camDeadZoneSideB * rig->m_fov;
            limUp = g_camDeadZoneUpB * (rig->m_fov / aspect);
        } else {
            limSide = g_camDeadZoneSideA * rig->m_fov;
            limUp = g_camDeadZoneUpA * (rig->m_fov / aspect);
        }
        // Zoom with the distance, and turn by what is over the limits.
        if (m_aim == RIGAIM_CHASE || m_aim == RIGAIM_CHASE_FAST) {
            float shown = (m_aim == RIGAIM_CHASE) ? g_camShownWidthA : g_camShownWidthB;
            CVec4 way;
            way.v = _mm_sub_ps(carPos->v, m_mat.row[3].v);
            m_fov = (FovToShow(shown, way.Length()) - m_fov) * g_camFovBlend + m_fov;
            if (Abs(yaw) > limSide)
                yaw = yaw - UnitSign(yaw) * limSide;
            else
                yaw = 0.0f;
        }
        if (Abs(pitch) > limUp) {
            pitch = pitch - UnitSign(pitch) * limUp;
        } else {
            float r = m_mat.row[2].y;
            float toLevel = ATan2(r, Sqrt(1.0f - r * r)) * RAD_TO_DEG;
            float most = UnitSign(toLevel) * limUp + pitch;     // more would take the car out of the zone
            pitch = (Abs(toLevel) > Abs(most)) ? most : toLevel;
        }
        CVec4 saved;
        saved.v = m_mat.row[3].v;
        CVec4 way2;
        way2.v = _mm_sub_ps(carPos->v, saved.v);
        float unused = way2.Length();
        (void)unused;
        CVec4 q;
        q.z = 0.0f;
        q.x = pitch;
        q.y = yaw;
        CVec4 ang;
        ang.v = q.v;
        // Turn the camera on the spot, then level it.
        m_mat.row[3].v = _mm_setzero_ps();
        CMatrix rot;
        rot = CMatrix::Rotation(m_mat.row[1], ang.y);
        {
            CMatrix prod = m_mat * rot;
            m_mat = prod;
        }
        rot = CMatrix::Rotation(m_mat.row[0], ang.x);
        {
            CMatrix prod = m_mat * rot;
            m_mat = prod;
        }
        float roll;
        if (Abs(m_mat.row[0].y) <= kNearZero) {
            roll = (m_mat.row[1].Dot(g_camUp) < 0.0f) ? 180.0f : 0.0f;
        } else {
            float r = m_mat.row[0].y;
            float rdeg = ATan2(r, Sqrt(1.0f - r * r)) * RAD_TO_DEG;
            roll = 0.0f - rdeg;
        }
        rot = CMatrix::Rotation(m_mat.row[2], roll);
        {
            CMatrix prod = m_mat * rot;
            m_mat = prod;
        }
        m_mat.row[3].v = saved.v;
        m_mat.Orthonormalise();
    } else {
        CVec4 eye;
        switch (m_aim) {
        case RIGAIM_CAR:
            eye = m_owner->m_car->m_matrix->row[3];
            break;
        case RIGAIM_MIRROR: {
            CVec4 p;
            p = m_offset;
            p.x = 0.0f - p.x;
            p.z = 0.0f - p.z;
            eye = TransformPoint(m_look, p);
            break;
        }
        case RIGAIM_POINT: {
            CVec4 dir = m_carPos;
            dir.w = m_aimDistance;
            Solve(&eye, &dir, &m_look, m_aimAngle, 0.0f);
            break;
        }
        }
        m_mat = CamLookAt(&m_mat, &eye, &g_camUp);
    }
}
#pragma inline_depth(1)

// Must stay a helper: the game aligns the stack in Export 0x15B100 to 16 bytes, and the unused vector here gives that.
static __forceinline void CamExportAlign16()
{
    CVec4 aligned;
    (void)aligned;
}

// FUNCTION: 0x0015b100
// Brings the rig up to date and writes its pose and field of view to `out`. Must stay under inline_depth(1): FromMatrix is expanded,
// the GetQuat inside it is called.
void CCamRig::Export(CCamOut *out)
{
    CONV_STACK(out);
    CamExportAlign16();
    if (m_mode == RIGMOVE_ROAD || m_mode == RIGMOVE_CAR)
        Refresh();
    Prepare(out->m_lens->m_aspect);
    out->m_fov = m_fov;
    out->Pose().FromMatrix(m_mat);
}
#pragma inline_depth(0)

// FUNCTION: 0x0015b270
// Fills the output record from the rig's pose. With RIGMOVE_ROAD the camera is also moved forward if scenery hides
// the car from it (Place).
bool CB3BehaviourCluster::Prepare(CCamOut *out)
{
    CMatrix *m = &m_rig.m_mat;
    GetQuatOf(out->quat, *m);
    out->pos.v = m->row[3].v;
    out->m_fov = m_rig.m_fov;
    if (m_rig.m_mode == RIGMOVE_ROAD) {
        m_glideVelocity.v = _mm_setzero_ps();
        CVec4 d;
        d.v = _mm_sub_ps(m_rig.m_look.row[3].v, m_rig.m_mat.row[3].v);
        __m128 sq = _mm_mul_ps(m_rig.m_mat.row[2].v, d.v);      // Dot, expanded by hand (inline_depth(0))
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        float dist;
        _mm_store_ss(&dist, len);
        m_hasGoal = false;
        m_moved = Place((CCamPath *)out, (int)out->m_lens, dist, m_rig.m_stream);
    }
    return true;
}

#pragma inline_depth()

// FUNCTION: 0x0015b160 ?Construct@CCameraBase@@UAEXXZ
// Shared by the vtables 0x3A9384, 0x3A93D0, 0x3A94FC, 0x3A975C, 0x3A9C28 and 0x3AA0C4 (clears the byte at +4).
void CCameraBase::Construct()
{
    ((char *)this)[4] = 0;
}

// FUNCTION: 0x0015b320 ?GlideToGoal@@YAXPAVCB3BehaviourCluster@@M@Z
// Critically damped step (Game Programming Gems 4's SmoothCD) of the rig's distance, angle, height and field of view towards
// those of m_goal, with velocity m_glideVelocity; without a goal the movement dies away. The angle goal is wrapped to within
// 180 degrees of the current angle. `step` must be one variable that is set twice, and `wrap` a statement of its own.
void GlideToGoal(CB3BehaviourCluster *cam, float dt)
{
    CVec4 cur;
    cur.x = cam->m_rig.m_carPos.w;
    cur.y = cam->m_rig.m_angle;
    cur.z = cam->m_rig.m_height;
    cur.w = cam->m_rig.m_fov;
    CVec4 goal;
    if (cam->m_hasGoal) {
        float d = cam->m_goal.m_angle - cam->m_rig.m_angle;
        if (Abs(d) >= 180.0f) {
            float wrap = UnitSign(d) * -360.0f;
            d = wrap + d;
        }
        goal.x = cam->m_goal.m_carPos.w;
        goal.y = cam->m_rig.m_angle + d;
        goal.z = cam->m_goal.m_height;
        goal.w = cam->m_goal.m_fov;
    } else {
        goal.v = cur.v;
    }
    float omega = 2.0f / g_camDampTime;
    float w = omega * dt;
    float w2 = w * w;
    float quad = w2 * 0.48f;
    float cube = w2 * w;
    cube = cube * 0.235f;
    float poly = cube + quad;
    poly = poly + w;
    poly = poly + 1.0f;
    float decay = 1.0f / poly;
    CVec4 change = Vec4Sub(cur, goal);
    CVec4 step = change * omega;
    step = Vec4Add(cam->m_glideVelocity, step) * dt;
    cam->m_glideVelocity = Vec4Sub(cam->m_glideVelocity, step * omega) * decay;
    CVec4 pose = Vec4Add(goal, Vec4Add(change, step) * decay);
    cam->m_rig.m_carPos.w = pose.x;
    cam->m_rig.m_angle = pose.y;
    cam->m_rig.m_height = pose.z;
    cam->m_rig.m_fov = pose.w;
}

#pragma inline_depth(0)
// FUNCTION: 0x0015b540 ?Update@CB3BehaviourCluster@@UAEXPAUCCamOut@@M@Z
// Updates the camera for one frame: exports the rig pose, moves the output forward if scenery hides the followed car from it
// (Place), and with RIGMOVE_STILL_PUSHED then moves the rig itself to 0.1 m past the place that Place found.
// The maths is written out because the function stands under inline_depth(0): CVec4::Normalise and IsNearZero are called.
void CB3BehaviourCluster::Update(CCamOut *out, float dt)
{
    if (m_rig.m_mode == RIGMOVE_ROAD) {
        GlideToGoal(this, dt);
        m_hasGoal = false;
    }
    m_rig.Export(out);
    const CVec4 *eye = &m_rig.m_owner->m_car->m_matrix->row[3];
    CVec4 d;
    d.v = _mm_sub_ps(m_rig.m_mat.row[3].v, eye->v);
    __m128 sq = _mm_mul_ps(d.v, d.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    CVec4 t;
    t.v = _mm_add_ss(len, zwxy);
    t.v = _mm_sqrt_ss(t.v);
    float dist;
    _mm_store_ss(&dist, t.v);
    m_moved = Place((CCamPath *)out, (int)out->m_lens, dist, m_rig.m_stream);
    if (m_moved && m_rig.m_mode == RIGMOVE_STILL_PUSHED) {
        CVec4 pos;
        pos.v = out->pos.v;
        CVec4 diff;
        diff.v = _mm_sub_ps(pos.v, m_rig.m_mat.row[3].v);
        if (IsNearZero(diff)) {
            m_rig.m_mat.row[3].v = pos.v;
        } else {
            diff.Normalise();
            float step = kTenth;
            __m128 s = _mm_load1_ps(&step);
            m_rig.m_mat.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(diff.v, s));
        }
    }
}

#pragma inline_depth()

// FUNCTION: 0x0015b170 ?FlowSnapCopy@@YAPAXPAXPBUCB3ClusterRig@@@Z
// Copies a flow snapshot and returns dst. Must stay `extern inline` with the source last: the caller GetBestFitRigRotate 0x166790
// depends on it.
extern inline __declspec(noinline) void *FlowSnapCopy(void *dst, const CB3ClusterRig *src)
{
    // Must stay: m_carPos and the eight numbers from m_angle on are copied as integers.
    struct SFourInts { int a, b, c, d; };
    CB3ClusterRig *d = (CB3ClusterRig *)dst;
    for (int i = 0; i < 8; i++)                             // m_look and m_mat
        (&d->m_look.row[0])[i] = (&src->m_look.row[0])[i];
    d->m_80 = src->m_80;
    d->m_owner = src->m_owner;
    *(SFourInts *)&d->m_carPos = *(const SFourInts *)&src->m_carPos;
    d->m_offset = src->m_offset;
    for (int i = 0; i < 8; i++)                             // m_angle to m_mode
        ((int *)&d->m_angle)[i] = ((const int *)&src->m_angle)[i];
    d->m_onCrossLine = src->m_onCrossLine;
    return dst;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
float g_camDeadZoneSideA = 0.3f;                                // 0x003F7110
float g_camDeadZoneUpA = 0.1f;                                 // 0x003F7114
float g_camShownWidthA = 15.0f;                           // 0x003F7118
float g_camDeadZoneSideB = 0.1f;                                // 0x003F711C
float g_camDeadZoneUpB = 0.1f;                                 // 0x003F7120
float g_camShownWidthB = 40.0f;                           // 0x003F7124
float g_camFovMin = 25.0f;                             // 0x003F7128
float g_camFovMax = 90.0f;                             // 0x003F712C
float g_camFovBlend = 0.2f;                            // 0x003F7130
float g_camDropMax = 25.0f;                              // 0x003F7134
float g_camDropMaxTour = 45.0f;                          // 0x003F7138
float g_camDampTime = 1.0f;                              // 0x003F713C
// ==== end of data ====
