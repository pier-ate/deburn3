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
#include "assets/vehicledb.h"
#include "core/rdataconst.h"

extern void __stdcall NormaliseLook(CMatrix *m);    // 0x40AE0 (render/water.cpp)

// FUNCTION: 0x00159c00 ?Release@CB3BehaviourAftermath@@UAEXH@Z
void CB3BehaviourAftermath::Release(int)
{
    m_fixed = false;
}

// FUNCTION: 0x00159c10
// The angle of a slope in degrees, held between g_camSlopeMin and g_camSlopeMax.
float __stdcall SlopeAngle(float rise, float run)
{
    float deg = AtanDeg(rise / run);
    return ClampF(deg, g_camSlopeMin, g_camSlopeMax);
}

// Must stay under inline_depth(0), alone: the game calls TransformPoint here, but expands Sin and Cos.
#pragma inline_depth(0)
static __forceinline void TransformPointOutOfLine(CVec4 *out, const CMatrix &m, const CVec4 &p)
{
    out->v = TransformPoint(m, p).v;
}
#pragma inline_depth()
// FUNCTION: 0x00159c90 Solve
// The point (sin f, g, cos f) * dir->w placed in the frame of the basis rows 0-2 with dir as the
// origin row. f: angle in degrees, dir->w: distance, g: height. The order of the parameters must stay.
void Solve(CVec4 *out, const CVec4 *dir, const CMatrix *basis, float f, float g)
{
    CVec4 p;
    float w = dir->w;
    float rad = f * DEG_TO_RAD;
    CVec4 sc;
    sc.x = Sin(rad);
    sc.y = Cos(rad);
    float scale = w;
    sc.v = _mm_mul_ps(sc.v, _mm_load1_ps(&scale));
    p.x = sc.x;
    p.y = g;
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
static __forceinline __m128 CrossLinePoint(CRacerRoadPlace *o, CVec4 *ctx)
{
    CVec4 t;
    return ((CVec4 *)NearestPointOnRoad(o, (unsigned)&t, (CWorldPos *)ctx))->v;
}

// FUNCTION: 0x00159d60 ?Start@CCamRig@@QAEXHPAUCRigOwner@@PBUCVec4@@HMHH_N@Z
// Starts the rig on a subject: stores the mode, owner and look point, builds the basis through the
// camera control (Select), puts the rig matrix at the transformed look point, and drops that point to
// the ground (through the cross line when `flag` is set); then hands `b` on.
struct CRigCar                          // the car the rig looks at
{
    char     pad00[0x204];
    CMatrix *m_matrix;                  // +0x204 (row 3 = position)
    char     pad208[0x13F4 - 0x208];
    CRacerRoadPlace *m_racer;                   // +0x13F4
};
struct CRigOwner { char pad00[0x40]; CRigCar *m_car; };     // CB3ChildBody (race/flowrecord.h)
// ONLY-MATCHING: CCamRig::m_owner as a volatile, so that it is read again where it is used.
#define OWNER_READ_LATE (*(CRigOwner *MATCH_VOLATILE *)&m_owner)
void CCamRig::Start(int mode, CRigOwner *owner, const CVec4 *pos, int a, float f, int b, int c, bool flag)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(f); CONV_STACK(b); CONV_STACK(c); CONV_STACK(flag);
    m_mode = mode;
    OWNER_READ_LATE = owner;
    m_offset = *pos;
    m_fov = f;
    m_aim = a;
    m_stream = c;
    m_onCrossLine = flag;
    ((CCamCtl *)this)->Select((CShotSubject *)OWNER_READ_LATE->m_car);
    CMatrix *m = &m_mat;
    m->row[0].v = g_vecX.v;
    m->row[1].v = g_vecY.v;
    m->row[2].v = g_vecZ.v;
    m->row[3].v = g_vecOrigin.v;
    m_mat.row[3] = TransformPoint(m_look, m_offset);
    CVec4 *p = &m_mat.row[3];           // must be taken behind the assignment
    int stream = m_stream;
    CVec4 r;
    if (m_onCrossLine) {
        CB3CrashAnalyser *rec = &g_flowRecords[stream];
        CRacerRoadPlace *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
        CVec4 tmp;
        r.v = ((CVec4 *)NearestPointOnRoad(ko, (unsigned)&tmp, (CWorldPos *)p))->v;
    } else {
        r.v = SnapToGround(p, stream).v;
    }
    m_mat.row[3].y = m_offset.y + r.y;
    Resume(*(float *)&b);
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
        float shown = (m_aim == RIGAIM_CHASE) ? g_camScanSpeedA : g_camScanSpeedB;     // metres the picture shows at the car
        Vec4Sub(m_owner->m_car->m_matrix->row[3], m_mat.row[3]).Length();     // the game computes this distance too, and does not use it
        m_fov = (ClampF(AtanDeg(shown / Vec4Sub(m_owner->m_car->m_matrix->row[3], m_mat.row[3]).Length()), g_camSlopeMin, g_camSlopeMax) - m_fov) * g_camSlopeBlend + m_fov;
    }
    float lim, step;
    if (m_aim == RIGAIM_CHASE_FAST) {
        lim = m_fov * g_camLimitB;
        step = m_fov / aspect * g_camStepB;
    } else {
        lim = m_fov * g_camLimitA;
        step = m_fov / aspect * g_camStepA;
    }
    if (Abs(pitch) > step)
        pitch = pitch - UnitSign(pitch) * step;
    else
        pitch = 0.0f;
    if (m_aim == RIGAIM_CHASE || m_aim == RIGAIM_CHASE_FAST) {
        if (m_look.row[0].Dot(d) > 0.0f)
            yaw = yaw - lim;
        else
            yaw = lim + yaw;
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
// Sets a rig up for a flow-camera shot (the sibling of Start): the shot's basis, subject, look
// distances and fov are stored, the rig matrix is put at the transformed look point, and the point is
// dropped to the ground (through the cross line when d0 is set) unless `noGround`; then hands `x74` on.
// fov: really the angle round the car, out: the rig, six: what it looks at (ERigAim), e: the entry of its car, a: height,
// b: distance, c: field of view, d: distance of the point looked at, ctl: the shot's basis, x74: the lens's aspect ratio (raw
// bits), idx: the crash record, one1: use the cross line, one2: `noGround`.
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float fov, CMatrix *out, int six, CB3ChildBody *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2)
{
    CONV_STACK(out); CONV_STACK(six); CONV_STACK(e); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    CONV_STACK(ctl); CONV_STACK(look); CONV_STACK(x74); CONV_STACK(idx); CONV_STACK(one1); CONV_STACK(one2);
    CCamRig *rig = (CCamRig *)out;
    CCamRig *v = (CCamRig *)out;        // must stay a second pointer
    CB3CrashAnalyser *rec;
    rig->m_angle = fov;
    rig->m_fov = c;
    rig->m_mode = mode;
    rig->m_height = a;
    v->m_owner = (CRigOwner *)e;
    rig->m_aimDistance = d;
    rig->m_aimAngle = 180.0f + fov;
    int shot = *(MATCH_VOLATILE int *)&idx;     // ONLY-MATCHING: volatile, read before the matrix copy
    rig->m_look = *(CMatrix *)ctl;
    {
        *(&v->m_aim) = six;         // must stay in a block of its own
    }
    v->m_onCrossLine = one1;
    v->m_stream = shot;

    CVec4 *dir = &rig->m_carPos;
    dir->x = pos->x;
    dir->y = pos->y;
    dir->z = pos->z;
    rig->m_carPos.w = b;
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
        if (!one2) {
            CVec4 r;
            if (rig->m_onCrossLine != 0) {
                rec = &g_flowRecords[rig->m_stream];
                CRacerRoadPlace *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
                CVec4 tmp;
                r.v = ((CVec4 *)NearestPointOnRoad(ko, (unsigned)&tmp, (CWorldPos *)p))->v;
            } else {
                r.v = SnapToGround(p, rig->m_stream).v;
            }
            rig->m_mat.row[3].y = rig->m_offset.y;
            rig->m_mat.row[3].y += r.y;
        }
    }
    rig->Resume(*(float *)&x74);
}

// FUNCTION: 0x0015a030 ?Resume@CCamRig@@QAEXM@Z
// Re-aims the rig matrix at what m_aim says; the three chasing kinds turn after the car: the yaw is turned
// toward it by a capped step, the pitch toward its slope, then the roll is levelled. (The body stands behind Start above.)
#pragma inline_depth()
#pragma inline_depth(0)

// FUNCTION: 0x0015a710
// Puts the rig at its angle and distance from the subject, and keeps that place relative to the subject (m_offset).
void CCamRig::UpdateLookPoint()
{
    CMatrix look;
    for (int i = 0; i < 4; i++)
        look.row[i].v = m_look.row[i].v;
    NormaliseLook(&look);
    CVec4 *p = &m_mat.row[3];
    Solve(p, &m_carPos, &m_look, m_angle, m_height);
    m_offset.v = TransformPoint(look, *p).v;
}

#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
extern float g_camDropMax;              // 0x003F7134 (25.0)
extern float g_camDropMaxTour;          // 0x003F7138 (45.0)

// FUNCTION: 0x0015a790 ?Refresh@CCamRig@@QAEXXZ
// Re-seeds the rig from its subject: mode 0 takes the subject's eye (SubjectEye), other modes its live
// position; the look point and the rig position follow, and the rig is dropped onto the ground (the cross
// line in mode 0 when m_onCrossLine is set, snapped otherwise); in mode 1 the drop below the cross line is capped
// (45 for the last of the 100 crash events, 25 otherwise).
#pragma inline_depth()
void CCamRig::Refresh()
{
    {
        CVec4 eye;
        if (m_mode == 0) {
            CShotSubject *s = (CShotSubject *)OWNER_READ_LATE->m_car;
            SubjectEye(s, &eye);
        } else {
            eye.v = m_owner->m_car->m_matrix->row[3].v;
        }
        m_look.row[3].v = eye.v;
        m_carPos.x = eye.x;
        m_carPos.y = eye.y;
        m_carPos.z = eye.z;
    }
    UpdateLookPoint();
    m_mat.row[3] = TransformPoint(m_look, m_offset);
    CVec4 *p = &m_mat.row[3];
    if (m_mode == 0) {
        CVec4 r;
        if (m_onCrossLine) {
            CB3CrashAnalyser *rec = &g_flowRecords[m_stream];
            r.v = CrossLinePoint(rec->m_entries[rec->m_cur].m_car->m_driver, p);
        } else {
            r.v = SnapToGround(p, m_stream).v;
        }
        m_mat.row[3].y = m_offset.y + r.y;
    } else if (m_mode == 1) {
        int idx = FindCrashEventIndex(g_tourEvent) + 1;
        CVec4 r;
        r.v = CrossLinePoint(m_owner->m_car->m_racer, p);
        float d = m_mat.row[3].y - r.y;
        if (idx == 100)
            d = MinF(d, g_camDropMaxTour);
        else
            d = MinF(d, g_camDropMax);
        m_mat.row[3].y = d + r.y;
    }
}
#pragma inline_depth(0)

// FUNCTION: 0x0015a970 ?Prepare@CCamRig@@QAEXM@Z
// Brings the rig matrix up to date for this frame: the fixed kinds look at their point like Resume;
// the chasing kinds turn after the car by steps: the yaw and pitch towards it are capped by shares of the
// field of view, the roll is levelled, and the basis is re-orthonormalised (0xFF270).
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
        NormaliseLook(&look);
        CVec4 *lp = &car->row[3];
        CVec4 d;
        d.v = TransformPoint(look, *lp).v;
        float len = d.Length();
        float yaw = ATan2(d.x, d.GetZ()) * RAD_TO_DEG;
        float s = d.y / len;
        float pdeg = ATan2(s, Sqrt(1.0f - s * s)) * RAD_TO_DEG;
        float pn = 0.0f - pdeg;     // must stay a statement of its own, or the compiler folds the sign into the factor
        float lim, step;
        if (m_aim == RIGAIM_CHASE_FAST) {
            lim = g_camLimitB * rig->m_fov;
            step = g_camStepB * (rig->m_fov / aspect);
        } else {
            lim = g_camLimitA * rig->m_fov;
            step = g_camStepA * (rig->m_fov / aspect);
        }
        if (m_aim == RIGAIM_CHASE || m_aim == RIGAIM_CHASE_FAST) {
            float shown = (m_aim == RIGAIM_CHASE) ? g_camScanSpeedA : g_camScanSpeedB;
            CVec4 d3;
            d3.v = _mm_sub_ps(lp->v, m_mat.row[3].v);
            m_fov = (SlopeAngle(shown, d3.Length()) - m_fov) * g_camSlopeBlend + m_fov;
            if (Abs(yaw) > lim)
                yaw = yaw - UnitSign(yaw) * lim;
            else
                yaw = 0.0f;
        }
        if (Abs(pn) > step) {
            pn = pn - UnitSign(pn) * step;
        } else {
            float r = m_mat.row[2].y;
            float p2 = ATan2(r, Sqrt(1.0f - r * r)) * RAD_TO_DEG;
            float x2 = UnitSign(p2) * step + pn;
            pn = (Abs(p2) > Abs(x2)) ? x2 : p2;
        }
        CVec4 saved;
        saved.v = m_mat.row[3].v;
        CVec4 d4;
        d4.v = _mm_sub_ps(lp->v, saved.v);
        float unused = d4.Length();
        (void)unused;
        CVec4 q;
        q.z = 0.0f;
        q.x = pn;
        q.y = yaw;
        CVec4 ang;
        ang.v = q.v;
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
    if (m_mode == 0 || m_mode == 1)
        Refresh();
    Prepare(out->m_lens->m_aspect);
    out->m_fov = m_fov;
    out->Pose().FromMatrix(m_mat);
}
#pragma inline_depth(0)

// FUNCTION: 0x0015b270
// Fills the output record from the rig's pose; while the rig is not frozen, re-places the output
// along its view direction by the distance to the target.
bool CB3BehaviourCluster::Prepare(CCamOut *out)
{
    CMatrix *m = &m_rig.m_mat;
    GetQuatOf(out->quat, *m);
    out->pos.v = m->row[3].v;
    out->m_fov = m_rig.m_fov;
    if (m_rig.m_mode == 0) {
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

// The 0xD1 bytes of a CB3ClusterRig as FlowSnapCopy (0x0015B170, at the end of the file) copies them.
struct SSnapView
{
    CVec4 v[8];                 // +0x00
    int   i80, i84;             // +0x80
    char  pad88[8];
    struct { int a, b, c, d; } q;   // +0x90
    CVec4 w;                    // +0xA0
    int   t[8];                 // +0xB0
    char  last;                 // +0xD0
};
// FUNCTION: 0x0015b320 ?CamReseed@@YAXPAVCB3BehaviourCluster@@M@Z
// Critically damped step (Game Programming Gems 4's SmoothCD) of the rig's distance, angle, height and field of view towards
// those of m_goal, with velocity m_glideVelocity; without a goal the movement dies away. The angle goal is wrapped to within
// 180 degrees of the current angle. `step` must be one variable that is set twice, and `wrap` a statement of its own.
void CamReseed(CB3BehaviourCluster *cam, float dt)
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
// Updates the camera for one frame: exports the rig pose, re-places the output along its view
// direction by the distance to the followed car's eye, and while following (mode 3) pulls
// the rig position to the output position (0.1 m along the line to it unless it is already there).
// The maths is written out because the function stands under inline_depth(0): CVec4::Normalise and IsNearZero are called.
void CB3BehaviourCluster::Update(CCamOut *out, float dt)
{
    if (m_rig.m_mode == 0) {
        CamReseed(this, dt);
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
    if (m_moved && m_rig.m_mode == 3) {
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
    const SSnapView *s = (const SSnapView *)src;
    SSnapView *d = (SSnapView *)dst;
    for (int i = 0; i < 8; i++)
        d->v[i] = s->v[i];
    d->i80 = s->i80;
    d->i84 = s->i84;
    d->q = s->q;
    d->w = s->w;
    for (int i = 0; i < 8; i++)
        d->t[i] = s->t[i];
    d->last = s->last;
    return dst;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
float g_camLimitA = 0.3f;                                // 0x003F7110
float g_camStepA = 0.1f;                                 // 0x003F7114
float g_camScanSpeedA = 15.0f;                           // 0x003F7118
float g_camLimitB = 0.1f;                                // 0x003F711C
float g_camStepB = 0.1f;                                 // 0x003F7120
float g_camScanSpeedB = 40.0f;                           // 0x003F7124
float g_camSlopeMin = 25.0f;                             // 0x003F7128
float g_camSlopeMax = 90.0f;                             // 0x003F712C
float g_camSlopeBlend = 0.2f;                            // 0x003F7130
float g_camDropMax = 25.0f;                              // 0x003F7134
float g_camDropMaxTour = 45.0f;                          // 0x003F7138
float g_camDampTime = 1.0f;                              // 0x003F713C
// ==== end of data ====
