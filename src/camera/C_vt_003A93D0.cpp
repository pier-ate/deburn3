// A camera rig object (config/tu_split.csv, 0x159C00-0x15B670, vtable 0x3A93D0).
// Not decompiled: 0x159C90 (Solve), 0x15A790, 0x15A970 and the rest. Placeholder names.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "core/maths.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "race/flowrecord.h"
#include "assets/vehicledb.h"

extern void __stdcall NormaliseLook(CMatrix *m);    // 0x40AE0 (render/water.cpp)

// FUNCTION: 0x00159c00 ?V03@C_vt_003A93BC@@UAEXH@Z
void C_vt_003A93BC::V03(int)
{
    m_fixed = false;
}

// FUNCTION: 0x00159c10
float __stdcall SlopeAngle(float rise, float run)
{
    float deg = AtanDeg(rise / run);
    return ClampF(deg, g_camSlopeMin, g_camSlopeMax);
}

// The game calls TransformPoint and GetQuat out of line.
#pragma inline_depth(0)
// FUNCTION: 0x00159c90 Solve (NONMATCHING: f arrives in XMM1 and the frame matches, but the stack slots differ: game keeps sc at +0x20, p at +0x10 and the sin/cos temp at +0xC, ours sc +0x10, p +0x20, temps +4/+8/+0xC; tried: inline_depth(0) with Sin/Cos calls, __asm in body, forceinline helpers, sc*=w, intrinsic splat, local order)
// The point (sin f, g, cos f) * dir->w placed in the frame of the basis rows 0-2 with dir as the
// origin row.
void Solve(const CMatrix *basis, CVec4 *out, const CVec4 *dir, float f, float g)
{
    CVec4 p;
    float w = dir->w;
    float rad = f * DEG_TO_RAD;
    CVec4 sc;
    float sn, cosv;                      // Sin/Cos spelled out: inline_depth(0) would call them
#if defined(_M_IX86)
    // HAND-ASM: core/maths.h Sin/Cos expanded (0x159CAC: fld [esp+8]; fsin; fstp [esp+0xC]; the
    // same slot again for fcos); the helpers would be called out of line under inline_depth(0).
    __asm fld rad
    __asm fsin
    __asm fstp sn
    __asm fld rad
    __asm fcos
    __asm fstp cosv
#else
    sn = Sin(rad);
    cosv = Cos(rad);
#endif
    sc.x = sn;
    sc.y = cosv;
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
    out->v = TransformPoint(m, p).v;
}

// FUNCTION: 0x00159d60 ?Start@CCamRig@@QAEXPAUCRigOwner@@HPBUCVec4@@HMHH_N@Z (NONMATCHING: registers, stack args, callees and calls match; the game keeps &m_a0 in EBX and takes &m_mat.row[3] into ESI only after the TransformPoint call, ours hoists that pointer into EBX/ESI before the call and drops the m_a0 pointer, which shifts the register moves and scheduling around the stores; tried: owner/mode declaration order (no effect: mode lands in EAX once m_owner is volatile), pointer local p for row[3] with/without an a0 pointer, direct &m_mat.row[3] at each use)
// Starts the rig on a subject: stores the mode, owner and look point, builds the basis through the
// camera control (Select), puts the rig matrix at the transformed look point, and drops that point to
// the ground (through the key line when `flag` is set); then hands `b` on.
struct CRigOwner { char pad00[0x40]; CShotSubject *m_40; };
struct CRigStartView                    // the fields Start writes that CCamRig does not name
{
    char        pad00[0x84];
    CRigOwner *volatile m_owner;        // +0x84 (reloaded after the stores)
    char        pad88[0xC4 - 0x88];
    int         m_c4;                   // +0xC4 flow record / stream index
    int         m_c8;                   // +0xC8
    char        padCC[0xD0 - 0xCC];
    bool        m_d0;                   // +0xD0 use the key line
};
void CCamRig::Start(CRigOwner *owner, int mode, const CVec4 *pos, int a, float f, int b, int c, bool flag)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(f); CONV_STACK(b); CONV_STACK(c); CONV_STACK(flag);
    CRigStartView *v = (CRigStartView *)this;
    m_mode = mode;
    v->m_owner = owner;
    m_a0.v = pos->v;
    m_b8 = f;
    v->m_c8 = a;
    v->m_c4 = c;
    v->m_d0 = flag;
    ((CCamCtl *)this)->Select(v->m_owner->m_40);
    m_mat.row[0].v = g_vecX.v;
    m_mat.row[1].v = g_vecY.v;
    m_mat.row[2].v = g_vecZ.v;
    m_mat.row[3].v = g_vecOrigin.v;
    CVec4 *a0 = &m_a0;
    m_mat.row[3].v = TransformPoint(m_look, *a0).v;
    CVec4 *p = &m_mat.row[3];
    CVec4 r;
    if (v->m_d0) {
        CFlowRecord *rec = &g_flowRecords[v->m_c4];
        CKeyObj *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
        CVec4 tmp;
        r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)p))->v;
    } else {
        CVec4 g = SnapToGround(p, v->m_c4);
        r.v = g.v;
    }
    p->y = a0->y + r.y;
    Resume(b);
}

// FUNCTION: 0x00159e80 FlowShotSetup (NONMATCHING: body near-identical but fov arrives in XMM1 (original XMM0) so the first loads/xmm numbers differ, and the game forms &m_90 in ECX early (z stored through it) which only appears here when a pointer local is used, and that local sends fov to the stack; tried: dir pointer local at x/z/all stores, bool one2 (original reads byte [ebp+0x38]; race_001 decl and stand-in changed to bool), store orders)
// Sets a rig up for a flow-camera shot (the sibling of Start): the shot's basis, subject, look
// distances and fov are stored, the rig matrix is put at the transformed look point, and the point is
// dropped to the ground (through the key line when d0 is set) unless `noGround`; then hands `x74` on.
// Declared with this signature in race/race_001.cpp (mangled name must agree); params there are
// placeholders: out is the rig, e its subject owner, ctl the shot's basis.
struct CFlowEntry;
struct CFlowShotCtl;
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float fov, CMatrix *out, int six, CFlowEntry *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2)
{
    CONV_STACK(out); CONV_STACK(six); CONV_STACK(e); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    CONV_STACK(ctl); CONV_STACK(look); CONV_STACK(x74); CONV_STACK(idx); CONV_STACK(one1); CONV_STACK(one2);
    CCamRig *rig = (CCamRig *)out;
    CRigStartView *v = (CRigStartView *)rig;
    rig->m_b8 = c;
    rig->m_mode = mode;
    rig->m_b0 = fov;
    rig->m_b4 = a;
    v->m_owner = (CRigOwner *)e;
    ((float *)rig)[0xbc / 4] = d;
    ((float *)rig)[0xc0 / 4] = fov + 180.0f;
    rig->m_look.row[0].v = ((CMatrix *)ctl)->row[0].v;
    rig->m_look.row[1].v = ((CMatrix *)ctl)->row[1].v;
    rig->m_look.row[2].v = ((CMatrix *)ctl)->row[2].v;
    rig->m_look.row[3].v = ((CMatrix *)ctl)->row[3].v;
    v->m_c8 = six;
    v->m_d0 = one1;
    v->m_c4 = idx;

    rig->m_90.x = pos->x;
    rig->m_90.y = pos->y;
    rig->m_90.z = pos->z;
    rig->m_90.w = b;
    rig->m_mat.row[0].v = g_vecX.v;
    rig->m_mat.row[1].v = g_vecY.v;
    rig->m_mat.row[2].v = g_vecZ.v;
    rig->m_mat.row[3].v = g_vecOrigin.v;
    CVec4 *p = &rig->m_mat.row[3];
    Solve(&rig->m_look, p, &rig->m_90, rig->m_b0, rig->m_b4);
    rig->m_a0.v = TransformPoint(*look, *p).v;
    if (!one2) {
        CVec4 r;
        if (v->m_d0) {
            CFlowRecord *rec = &g_flowRecords[v->m_c4];
            CKeyObj *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
            CVec4 tmp;
            r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)p))->v;
        } else {
            CVec4 g = SnapToGround(p, v->m_c4);
            r.v = g.v;
        }
        p->y = rig->m_a0.y + r.y;
    }
    rig->Resume(x74);
}

// FUNCTION: 0x0015a710
void CCamRig::UpdateLookPoint()
{
    CMatrix look;
    for (int i = 0; i < 4; i++)
        look.row[i].v = m_look.row[i].v;
    NormaliseLook(&look);
    Solve(&m_look, &m_mat.row[3], &m_90, m_b0, m_b4);
    m_a0.v = TransformPoint(look, m_mat.row[3]).v;
}

extern CgsID g_tourEvent;               // 0x00463C30
extern float g_camDropMax;              // 0x003F7134 (25.0)
extern float g_camDropMaxTour;          // 0x003F7138 (45.0)
struct CRefreshLive { char pad00[0x30]; CVec4 m_pos; };
struct CRefreshCar { char pad00[0x204]; CRefreshLive *m_live; char pad208[0x13F4 - 0x208]; CKeyObj *m_key; };
struct CRefreshSubj { char pad00[0x40]; CRefreshCar *m_40; };

// FUNCTION: 0x0015a790 ?Refresh@CCamRig@@QAEXXZ (NONMATCHING: structure, ESI = &m_mat.row[3] (no pointer local) and callees match; SnapToGround stand-in takes its hidden return slot in ESI here (game: pos EAX, slot pushed) so the mode-0 ground call differs, the frame is 0x38 vs 0x28 (eye at +0x10 vs +0x20), MinF as _mm_min_ss intrinsic does not reproduce the game's spill/reload (memory operand minss through a stored limit), idx is spilled instead of kept in EBX; tried: p local vs per-use &row[3], MinF vs intrinsic)
// Re-seeds the rig from its subject: mode 0 takes the subject's eye (SubjectEye), other modes its live
// position; the look point and the rig position follow, and the rig is dropped onto the ground (the key
// line in mode 0 when d0 is set, snapped otherwise); in mode 1 the drop below the key line is capped
// (45 for the 100th vehicle of the tour, 25 otherwise).
void CCamRig::Refresh()
{
    CRigStartView *v = (CRigStartView *)this;
    CVec4 eye;
    if (m_mode == 0)
        SubjectEye((CShotSubject *)((CRefreshSubj *)v->m_owner)->m_40, &eye);
    else
        eye.v = ((CRefreshSubj *)v->m_owner)->m_40->m_live->m_pos.v;
    m_look.row[3].v = eye.v;
    m_90.x = eye.x;
    m_90.y = eye.y;
    m_90.z = eye.z;
    UpdateLookPoint();
    m_mat.row[3].v = TransformPoint(m_look, m_a0).v;
    if (m_mode == 0) {
        CVec4 r;
        if (v->m_d0) {
            CFlowRecord *rec = &g_flowRecords[v->m_c4];
            CKeyObj *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
            CVec4 tmp;
            r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)&m_mat.row[3]))->v;
        } else {
            CVec4 g = SnapToGround(&m_mat.row[3], v->m_c4);
            r.v = g.v;
        }
        m_mat.row[3].y = m_a0.y + r.y;
    } else if (m_mode == 1) {
        int idx = FindVehicleIndex(g_tourEvent) + 1;
        CKeyObj *ko = ((CRefreshSubj *)v->m_owner)->m_40->m_key;
        CVec4 tmp;
        CVec4 r;
        r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)&m_mat.row[3]))->v;
        float d = m_mat.row[3].y - r.y;
        float lim = (idx == 100) ? g_camDropMaxTour : g_camDropMax;
        __m128 mn = _mm_min_ss(_mm_set_ss(d), _mm_set_ss(lim));
        float m;
        _mm_store_ss(&m, mn);
        m_mat.row[3].y = r.y + m;
    }
}

// FUNCTION: 0x0015b100  (NONMATCHING: aligned frame reproduced with a dead CVec4 local, but the game keeps out/this+0x40/out+0x20 in EBX/ESI/EDI across the GetQuat call and re-uses them for the pos copy; ours re-derives them from this/out (ESI/EDI swapped); tried: aligned stand-ins for 0x15A790/0x15A970 with this in EDI, CONV_STACK on the arg, inline_depth(0) for GetQuat)
void CCamRig::Export(CCamOut *out)
{
    CONV_STACK(out);
    CVec4 aligned;                      // reproduces the aligned frame
    (void)aligned;
    if (m_mode == 0 || m_mode == 1)
        Refresh();
    Prepare(out->m_40->m_74);
    out->m_10 = m_b8;
    m_mat.GetQuat(out->quat);
    out->pos.v = m_mat.row[3].v;
}

// FUNCTION: 0x0015b270
// Fills the output record from the rig's pose; while the rig is not frozen, re-places the output
// along its view direction by the distance to the target.
bool C_vt_003A93D0::Fill(CCamOut *out)
{
    CMatrix *m = &m_mat;
    m->GetQuat(out->quat);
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
#define SPLAT_MUL(a, s) (sc = (s), _mm_mul_ps((a), _mm_load1_ps(&sc)))

#pragma inline_depth()
// FUNCTION: 0x0015b320 ?CamReseed@@YAXPAVC_vt_003A93D0@@M@Z (NONMATCHING: structure, constants, poly and the splat slots all [esp+0xc] match the shape, but the angle wrap compiles to subss (d - sign*360) where the game has addss of sign*-360, the Abs/union temporaries use [esp+8] where the game uses [esp+0xc], and the damping multiplies schedule differently (game forms tmp*t right after tmp, ours defers it); tried: CVec4 operator form (dt moved to xmm3), intrinsic ScaleBy helper, shared splat float, separate-statement poly (now matches), s*-360+d vs d+=s*-360)
// Critically damped step of the pose (m_ac, m_c0, m_c4, m_c8) towards the goal (m_18c, m_1a0, m_1a4,
// m_1a8) with velocity m_1d0. When following (m_1e1) the angle goal is wrapped to within 180 degrees
// of the current angle. dt arrives in XMM5.
void CamReseed(C_vt_003A93D0 *cam, float dt)
{
    float sc;
    CVec4 cur;
    cur.x = cam->m_ac;
    cur.y = cam->m_c0;
    cur.z = cam->m_c4;
    cur.w = cam->m_c8;
    CVec4 goal;
    if (cam->m_1e1) {
        float d = cam->m_1a0 - cam->m_c0;
        if (Abs(d) >= 180.0f) {
            union { float f; unsigned int u; } s;
            s.f = d;
            s.u = (s.u & 0xbf800000) | 0x3f800000;
            d += s.f * -360.0f;
        }
        goal.x = cam->m_18c;
        goal.y = cam->m_c0 + d;
        goal.z = cam->m_1a4;
        goal.w = cam->m_1a8;
    } else {
        goal.v = cur.v;
    }
    float t = 2.0f / g_camDampTime;
    float w = t * dt;
    float w2 = w * w;
    float quad = w2 * 0.48f;
    float cube = w2 * w;
    cube = cube * 0.235f;
    float poly = cube + quad;
    poly = poly + w;
    poly = poly + 1.0f;
    float e = 1.0f / poly;
    __m128 diff = _mm_sub_ps(cur.v, goal.v);
    __m128 vel = cam->m_1d0.v;
    __m128 tmp = SPLAT_MUL(_mm_add_ps(vel, SPLAT_MUL(diff, t)), dt);
    __m128 tt = SPLAT_MUL(tmp, t);
    diff = _mm_add_ps(diff, tmp);
    CVec4 np;
    np.v = _mm_add_ps(goal.v, SPLAT_MUL(diff, e));
    cam->m_1d0.v = SPLAT_MUL(_mm_sub_ps(vel, tt), e);
    cam->m_ac = np.x;
    cam->m_c0 = np.y;
    cam->m_c4 = np.z;
    cam->m_c8 = np.w;
}

#pragma inline_depth(0)
// FUNCTION: 0x0015b540 ?V04@C_vt_003A93D0@@UAEXPAUCCamOut@@M@Z
// Updates the camera for one frame: exports the rig pose, re-places the output along its view
// direction by the distance to the followed car's eye (stored in m_1e0), and while following (mode 3) pulls
// the rig position to the output position (0.1 m along the line to it unless it is already there).
// CVec4::Normalise, IsNearZero and the rest are called out of line here; the maths is spelled out.
struct CRigEyeLive { char pad00[0x30]; CVec4 m_pos; };
struct CRigEyeSubj { char pad00[0x204]; CRigEyeLive *m_live; };
struct CRigEyeOwner { char pad00[0x40]; CRigEyeSubj *m_40; };
void C_vt_003A93D0::V04(CCamOut *out, float dt)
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
            float step = 0.1f;
            __m128 s = _mm_load1_ps(&step);
            m_mat.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(diff.v, s));
        }
    }
}

#pragma inline_depth()

// FUNCTION: 0x0015b160 ?V00@C_vt_003A93D0@@UAEXXZ
// Shared by the vtables 0x3A9384, 0x3A93D0, 0x3A94FC and 0x3A975C (clears the byte at +4).
void C_vt_003A93D0::V00()
{
    ((char *)this)[4] = 0;     // (the vtable-0x3A93D0 view pads the vptr to 16; the byte is at +4)
}

// FUNCTION: 0x0015b170 ?Apply@CFlowSnapshot@@QAEXPAX@Z
// Copies a 0xD1-byte flow snapshot (this = source in ECX, dst in EAX). Field view of the data.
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

void CFlowSnapshot::Apply(void *dst)
{
    const SSnapView *s = (const SSnapView *)this;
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
}
