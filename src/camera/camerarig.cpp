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

// The key line's point under ctx (KeyUpdate returns the result slot it is given).
static __forceinline __m128 KeyPoint(CKeyObj *o, CVec4 *ctx)
{
    CVec4 t;
    return ((CVec4 *)KeyUpdate(o, (unsigned)&t, (CKeyCtx *)ctx))->v;
}

// FUNCTION: 0x00159d60 ?Start@CCamRig@@QAEXHPAUCRigOwner@@PBUCVec4@@HMHH_N@Z
// Starts the rig on a subject: stores the mode, owner and look point, builds the basis through the
// camera control (Select), puts the rig matrix at the transformed look point, and drops that point to
// the ground (through the key line when `flag` is set); then hands `b` on.
struct CRigOwner { char pad00[0x40]; CShotSubject *m_40; };
struct CRigStartView                    // the fields Start writes that CCamRig does not name
{
    char        pad00[0x84];
    CRigOwner *MATCH_VOLATILE m_owner;  // +0x84 (ONLY-MATCHING: volatile, it is read again after the stores)
    char        pad88[0xC4 - 0x88];
    int         m_c4;                   // +0xC4 flow record / stream index
    int         m_c8;                   // +0xC8
    char        padCC[0xD0 - 0xCC];
    bool        m_d0;                   // +0xD0 use the key line
};
void CCamRig::Start(int mode, CRigOwner *owner, const CVec4 *pos, int a, float f, int b, int c, bool flag)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(f); CONV_STACK(b); CONV_STACK(c); CONV_STACK(flag);
    CRigStartView *v = (CRigStartView *)this;
    m_mode = mode;
    v->m_owner = owner;
    m_a0 = *pos;
    m_b8 = f;
    v->m_c8 = a;
    v->m_c4 = c;
    v->m_d0 = flag;
    ((CCamCtl *)this)->Select(v->m_owner->m_40);
    CMatrix *m = &m_mat;
    m->row[0].v = g_vecX.v;
    m->row[1].v = g_vecY.v;
    m->row[2].v = g_vecZ.v;
    m->row[3].v = g_vecOrigin.v;
    m_mat.row[3] = TransformPoint(m_look, m_a0);
    CVec4 *p = &m_mat.row[3];           // must be taken behind the assignment
    int c4 = v->m_c4;
    CVec4 r;
    if (v->m_d0) {
        CB3CrashAnalyser *rec = &g_flowRecords[c4];
        CKeyObj *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
        CVec4 tmp;
        r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)p))->v;
    } else {
        r.v = SnapToGround(p, c4).v;
    }
    m_mat.row[3].y = m_a0.y + r.y;
    Resume(*(float *)&b);
}

struct CB3ChildBody;
struct CFlowShotCtl;

struct CRefreshLive { char pad00[0x30]; CVec4 m_pos; };
struct CRefreshCar { char pad00[0x204]; CRefreshLive *m_live; char pad208[0x13F4 - 0x208]; CKeyObj *m_key; };
struct CRefreshSubj { char pad00[0x40]; CRefreshCar *m_40; };
struct CRigAimView                      // the fields Resume/Prepare read that CCamRig does not name
{
    char        pad00[0x84];
    CRefreshSubj *m_owner;              // +0x84
    char        pad88[0xB8 - 0x88];
    float       m_b8;                   // +0xB8 smoothed pitch (degrees)
    float       m_bc;                   // +0xBC
    float       m_c0;                   // +0xC0
    char        padC4[0xC8 - 0xC4];
    int         m_c8;                   // +0xC8 camera kind
};

// Sign of x as +-1.0 (sign bit with the exponent of 1.0).
static __forceinline float UnitSign(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}
// 0x0015A030; described at its FUNCTION line below. The number of named locals must stay as it is.
void CCamRig::Resume(float dt)
{
    CRigAimView *v = (CRigAimView *)this;
    if (v->m_c8 != 1 && v->m_c8 != 2 && v->m_c8 != 3) {
        CVec4 eye;
        switch (v->m_c8) {
        case 0:
        case 4:
            eye = v->m_owner->m_40->m_live->m_pos;
            break;
        case 5: {
            CVec4 p;
            p = m_a0;
            p.x = 0.0f - p.x;
            p.z = 0.0f - p.z;
            eye = TransformPoint(m_look, p);
            break;
        }
        case 6: {
            CVec4 dir = m_90;
            dir.w = v->m_bc;
            Solve(&eye, &dir, &m_look, v->m_c0, 0.0f);
            break;
        }
        }
        m_mat = CamLookAt(&m_mat, &eye, &g_camUp);
        return;
    }
    CVec4 d;
    d.v = _mm_sub_ps(v->m_owner->m_40->m_live->m_pos.v, m_mat.row[3].v);
    float len = d.Length();
    float yaw = ATan2(d.x, d.GetZ()) * RAD_TO_DEG;
    float s = d.y / len;
    float pitch;
    if (Abs(1.0f - Abs(s)) <= g_k384208)
        pitch = UnitSign(s) * 90.0f;
    else
        pitch = ATan2(s, Sqrt(1.0f - s * s)) * RAD_TO_DEG;
    pitch = 0.0f - pitch;
    if (v->m_c8 == 1 || v->m_c8 == 2) {
        float speed = (v->m_c8 == 1) ? g_camScanSpeedA : g_camScanSpeedB;
        Vec4Sub(v->m_owner->m_40->m_live->m_pos, m_mat.row[3]).Length();     // the game computes this distance too, and does not use it
        v->m_b8 = (ClampF(AtanDeg(speed / Vec4Sub(v->m_owner->m_40->m_live->m_pos, m_mat.row[3]).Length()), g_camSlopeMin, g_camSlopeMax) - v->m_b8) * g_camSlopeBlend + v->m_b8;
    }
    float lim, step;
    if (v->m_c8 == 2) {
        lim = v->m_b8 * g_camLimitB;
        step = v->m_b8 / dt * g_camStepB;
    } else {
        lim = v->m_b8 * g_camLimitA;
        step = v->m_b8 / dt * g_camStepA;
    }
    if (Abs(pitch) > step)
        pitch = pitch - UnitSign(pitch) * step;
    else
        pitch = 0.0f;
    if (v->m_c8 == 1 || v->m_c8 == 2) {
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
// dropped to the ground (through the key line when d0 is set) unless `noGround`; then hands `x74` on.
// out: the rig, six: the camera kind (m_c8), e: its subject's owner, a: height, b: distance, c: pitch, ctl: the shot's basis,
// idx: the flow record, one1: use the key line (d0), one2: `noGround`.
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float fov, CMatrix *out, int six, CB3ChildBody *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2)
{
    CONV_STACK(out); CONV_STACK(six); CONV_STACK(e); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    CONV_STACK(ctl); CONV_STACK(look); CONV_STACK(x74); CONV_STACK(idx); CONV_STACK(one1); CONV_STACK(one2);
    CCamRig *rig = (CCamRig *)out;
    CRigStartView *v = (CRigStartView *)((CCamRig *)out);
    CB3CrashAnalyser *rec;
    rig->m_b0 = fov;
    rig->m_b8 = c;
    rig->m_mode = mode;
    rig->m_b4 = a;
    v->m_owner = (CRigOwner *)e;
    ((float *)rig)[0xbc / 4] = d;
    ((float *)rig)[0xc0 / 4] = 180.0f + fov;
    int shot = *(MATCH_VOLATILE int *)&idx;     // ONLY-MATCHING: volatile, read before the matrix copy
    rig->m_look = *(CMatrix *)ctl;
    {
        *(&v->m_c8) = six;          // must stay in a block of its own
    }
    v->m_d0 = one1;
    v->m_c4 = shot;

    CVec4 *dir = &rig->m_90;
    dir->x = pos->x;
    dir->y = pos->y;
    dir->z = pos->z;
    rig->m_90.w = b;
    {
        CMatrix *m = &rig->m_mat;
        m->row->v = g_vecX.v;
        m->row[1].v = g_vecY.v;
        m->row[2].v = g_vecZ.v;
        m->row[3].v = g_vecOrigin.v;
    }
    {
        CVec4 *p = &rig->m_mat.row[3];
        Solve(p, dir, &rig->m_look, rig->m_b0, rig->m_b4);
        rig->m_a0.v = TransformPoint(*look, *p).v;
        if (!one2) {
            CVec4 r;
            if (v->m_d0 != 0) {
                rec = &g_flowRecords[v->m_c4];
                CKeyObj *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
                CVec4 tmp;
                r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)p))->v;
            } else {
                r.v = SnapToGround(p, v->m_c4).v;
            }
            rig->m_mat.row[3].y = rig->m_a0.y;
            rig->m_mat.row[3].y += r.y;
        }
    }
    rig->Resume(*(float *)&x74);
}

// FUNCTION: 0x0015a030 ?Resume@CCamRig@@QAEXM@Z
// Re-aims the rig matrix. Kinds 0 and 4 look at the subject's position, 5 at the mirrored look point,
// 6 at the point Solve gives for the stored direction; kinds 1-3 chase the subject: the yaw is turned
// toward it by a capped step, the pitch toward its slope, then the roll is levelled. (The body stands behind Start above.)
#pragma inline_depth()
#pragma inline_depth(0)

// FUNCTION: 0x0015a710
// Puts the rig at its angle and distance from the subject, and keeps that place relative to the subject (m_a0).
void CCamRig::UpdateLookPoint()
{
    CMatrix look;
    for (int i = 0; i < 4; i++)
        look.row[i].v = m_look.row[i].v;
    NormaliseLook(&look);
    CVec4 *p = &m_mat.row[3];
    Solve(p, &m_90, &m_look, m_b0, m_b4);
    m_a0.v = TransformPoint(look, *p).v;
}

#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
extern float g_camDropMax;              // 0x003F7134 (25.0)
extern float g_camDropMaxTour;          // 0x003F7138 (45.0)

// FUNCTION: 0x0015a790 ?Refresh@CCamRig@@QAEXXZ
// Re-seeds the rig from its subject: mode 0 takes the subject's eye (SubjectEye), other modes its live
// position; the look point and the rig position follow, and the rig is dropped onto the ground (the key
// line in mode 0 when d0 is set, snapped otherwise); in mode 1 the drop below the key line is capped
// (45 for the 100th vehicle of the tour, 25 otherwise).
#pragma inline_depth()
void CCamRig::Refresh()
{
    CRigStartView *v = (CRigStartView *)this;
    {
        CVec4 eye;
        if (m_mode == 0) {
            CShotSubject *s = (CShotSubject *)((CRefreshSubj *)v->m_owner)->m_40;
            SubjectEye(s, &eye);
        } else {
            eye.v = ((CRefreshSubj *)v->m_owner)->m_40->m_live->m_pos.v;
        }
        m_look.row[3].v = eye.v;
        m_90.x = eye.x;
        m_90.y = eye.y;
        m_90.z = eye.z;
    }
    UpdateLookPoint();
    m_mat.row[3] = TransformPoint(m_look, m_a0);
    CVec4 *p = &m_mat.row[3];
    if (m_mode == 0) {
        CVec4 r;
        if (v->m_d0) {
            CB3CrashAnalyser *rec = &g_flowRecords[v->m_c4];
            r.v = KeyPoint(rec->m_entries[rec->m_cur].m_car->m_driver, p);
        } else {
            r.v = SnapToGround(p, v->m_c4).v;
        }
        m_mat.row[3].y = m_a0.y + r.y;
    } else if (m_mode == 1) {
        int idx = FindCrashEventIndex(g_tourEvent) + 1;
        CVec4 r;
        r.v = KeyPoint(((CRefreshSubj *)v->m_owner)->m_40->m_key, p);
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
// Brings the rig matrix up to date for this frame (dt = f): kinds 4-6 look at their point like Resume;
// kinds 1-3 chase the subject by steps: the yaw and pitch toward the subject are capped by the
// smoothed slope angle, the roll is levelled, and the basis is re-orthonormalised (0xFF270).
// Must stay: the products in blocks of their own, and the angles through q and ang.
#pragma inline_depth()
void CCamRig::Prepare(float f)
{
    CRigAimView *v = (CRigAimView *)this;
    if (v->m_c8 == 0)
        return;
    if (v->m_c8 == 1 || v->m_c8 == 2 || v->m_c8 == 3) {
        CRefreshLive *live = v->m_owner->m_40->m_live;
        CMatrix look;
        look = m_mat;
        NormaliseLook(&look);
        CVec4 *lp = &live->m_pos;
        CVec4 d;
        d.v = TransformPoint(look, *lp).v;
        float len = d.Length();
        float yaw = ATan2(d.x, d.GetZ()) * RAD_TO_DEG;
        float s = d.y / len;
        float pdeg = ATan2(s, Sqrt(1.0f - s * s)) * RAD_TO_DEG;
        float pn = 0.0f - pdeg;     // must stay a statement of its own, or the compiler folds the sign into the factor
        float lim, step;
        if (v->m_c8 == 2) {
            lim = g_camLimitB * v->m_b8;
            step = g_camStepB * (v->m_b8 / f);
        } else {
            lim = g_camLimitA * v->m_b8;
            step = g_camStepA * (v->m_b8 / f);
        }
        if (v->m_c8 == 1 || v->m_c8 == 2) {
            float speed = (v->m_c8 == 1) ? g_camScanSpeedA : g_camScanSpeedB;
            CVec4 d3;
            d3.v = _mm_sub_ps(lp->v, m_mat.row[3].v);
            v->m_b8 = (SlopeAngle(speed, d3.Length()) - v->m_b8) * g_camSlopeBlend + v->m_b8;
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
        if (Abs(m_mat.row[0].y) <= g_k384208) {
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
        switch (v->m_c8) {
        case 4:
            eye = v->m_owner->m_40->m_live->m_pos;
            break;
        case 5: {
            CVec4 p;
            p = m_a0;
            p.x = 0.0f - p.x;
            p.z = 0.0f - p.z;
            eye = TransformPoint(m_look, p);
            break;
        }
        case 6: {
            CVec4 dir = m_90;
            dir.w = v->m_bc;
            Solve(&eye, &dir, &m_look, v->m_c0, 0.0f);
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
// Brings the rig up to date and writes its pose and pitch to `out`. Must stay under inline_depth(1): FromMatrix is expanded,
// the GetQuat inside it is called.
void CCamRig::Export(CCamOut *out)
{
    CONV_STACK(out);
    CamExportAlign16();
    if (m_mode == 0 || m_mode == 1)
        Refresh();
    Prepare(out->m_40->m_74);
    out->m_10 = m_b8;
    out->Pose().FromMatrix(m_mat);
}
#pragma inline_depth(0)

// FUNCTION: 0x0015b270
// Fills the output record from the rig's pose; while the rig is not frozen, re-places the output
// along its view direction by the distance to the target.
bool CB3BehaviourCluster::Prepare(CCamOut *out)
{
    CMatrix *m = &m_mat;
    GetQuatOf(out->quat, *m);
    out->pos.v = m->row[3].v;
    out->m_10 = m_c8;
    if (m_dc == 0) {
        m_1d0.v = _mm_setzero_ps();
        CVec4 d;
        d.v = _mm_sub_ps(m_target.v, m_mat.row[3].v);
        __m128 sq = _mm_mul_ps(m_mat.row[2].v, d.v);      // Dot, expanded by hand (inline_depth(0))
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        float dist;
        _mm_store_ss(&dist, len);
        m_1e1 = false;
        m_1e0 = Place((CCamPath *)out, (int)out->m_40, dist, m_d4);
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
// Critically damped step (Game Programming Gems 4's SmoothCD) of the pose (m_ac, m_c0, m_c4, m_c8) towards the
// goal (m_18c, m_1a0, m_1a4, m_1a8) with velocity m_1d0. When following (m_1e1) the angle goal is wrapped to within
// 180 degrees of the current angle. `step` must be one variable that is set twice, and `wrap` a statement of its own.
void CamReseed(CB3BehaviourCluster *cam, float dt)
{
    CVec4 cur;
    cur.x = cam->m_ac;
    cur.y = cam->m_c0;
    cur.z = cam->m_c4;
    cur.w = cam->m_c8;
    CVec4 goal;
    if (cam->m_1e1) {
        float d = cam->m_1a0 - cam->m_c0;
        if (Abs(d) >= 180.0f) {
            float wrap = UnitSign(d) * -360.0f;
            d = wrap + d;
        }
        goal.x = cam->m_18c;
        goal.y = cam->m_c0 + d;
        goal.z = cam->m_1a4;
        goal.w = cam->m_1a8;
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
    step = Vec4Add(cam->m_1d0, step) * dt;
    cam->m_1d0 = Vec4Sub(cam->m_1d0, step * omega) * decay;
    CVec4 pose = Vec4Add(goal, Vec4Add(change, step) * decay);
    cam->m_ac = pose.x;
    cam->m_c0 = pose.y;
    cam->m_c4 = pose.z;
    cam->m_c8 = pose.w;
}

#pragma inline_depth(0)
// FUNCTION: 0x0015b540 ?Update@CB3BehaviourCluster@@UAEXPAUCCamOut@@M@Z
// Updates the camera for one frame: exports the rig pose, re-places the output along its view
// direction by the distance to the followed car's eye (stored in m_1e0), and while following (mode 3) pulls
// the rig position to the output position (0.1 m along the line to it unless it is already there).
// The maths is written out because the function stands under inline_depth(0): CVec4::Normalise and IsNearZero are called.
struct CRigEyeLive { char pad00[0x30]; CVec4 m_pos; };
struct CRigEyeSubj { char pad00[0x204]; CRigEyeLive *m_live; };
struct CRigEyeOwner { char pad00[0x40]; CRigEyeSubj *m_40; };
void CB3BehaviourCluster::Update(CCamOut *out, float dt)
{
    if (m_dc == 0) {
        CamReseed(this, dt);
        m_1e1 = false;
    }
    ((CCamRig *)((char *)this + 0x10))->Export(out);
    const CVec4 *eye = &(*(CRigEyeOwner **)((char *)this + 0x94))->m_40->m_live->m_pos;
    CVec4 d;
    d.v = _mm_sub_ps(m_mat.row[3].v, eye->v);
    __m128 sq = _mm_mul_ps(d.v, d.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    CVec4 t;
    t.v = _mm_add_ss(len, zwxy);
    t.v = _mm_sqrt_ss(t.v);
    float dist;
    _mm_store_ss(&dist, t.v);
    m_1e0 = Place((CCamPath *)out, (int)out->m_40, dist, m_d4);
    if (m_1e0 && m_dc == 3) {
        CVec4 pos;
        pos.v = out->pos.v;
        CVec4 diff;
        diff.v = _mm_sub_ps(pos.v, m_mat.row[3].v);
        if (IsNearZero(diff)) {
            m_mat.row[3].v = pos.v;
        } else {
            diff.Normalise();
            float step = g_k3A69C4;
            __m128 s = _mm_load1_ps(&step);
            m_mat.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(diff.v, s));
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
