// A camera rig object (config/tu_split.csv, 0x159C00-0x15B670, vtable 0x3A93D0).
// Not decompiled: 0x159C90 (Solve), 0x15A790, 0x15A970 and the rest. Placeholder names.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "core/maths.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "race/flowrecord.h"
#include "assets/vehicledb.h"
#include "core/rdataconst.h"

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

// The game calls TransformPoint out of line: only this forwarding wrapper sits under inline_depth(0), so
// Sin / Cos expand as the header inlines.
#pragma inline_depth(0)
static __forceinline void TransformPointOutOfLine(CVec4 *out, const CMatrix &m, const CVec4 &p)
{
    out->v = TransformPoint(m, p).v;
}
#pragma inline_depth()
// FUNCTION: 0x00159c90 Solve
// The point (sin f, g, cos f) * dir->w placed in the frame of the basis rows 0-2 with dir as the
// origin row.
// w61c: Sin / Cos are the maths.h inlines (the hand-expanded fld/fsin/fstp blocks are gone, same 0): only the
// TransformPoint call sits under depth 0, through a wrapper that writes `*out` itself (a by-value return
// wrapper read the result from its stack slot instead of [eax]: 0 -> 3).
// f2b: parameter order (out, dir, basis, f, g) from the callers' register set-up. Arguments are evaluated
// right to left and the two register arguments keep that order when nothing else decides: basis (`mov eax`)
// then dir (`lea ecx`) at the stack-dir sites 0x15A131 / 0x15A9FE, and `lea ecx,[esi+0x90]` before the out
// push at 0x15A75F. Tried: (basis, out, dir) = lea ecx first at the stack sites (Prepare 6);
// (dir, basis, out) = Prepare matches but 0x15A710 pushes out before the lea (6); a member of a CVec4-derived
// class with this = dir changes the convention (Solve 3, Prepare 33). include/camera/C_vt_003A93D0.h still
// declares the old order (an unused overload; merge item).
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

// esc550: Start, FlowShotSetup and Resume at the normal depth: TransformPoint, Solve, Select, KeyUpdate, SnapToGround
// all stay calls without a wrapper (identical code to the old function-wide inline_depth(0); forwarding wrappers for
// TransformPoint/Solve made FlowShotSetup worse, 21 -> 30).
#pragma inline_depth()

// The key line's point under ctx (KeyUpdate returns the result slot it is given).
static __forceinline __m128 KeyPoint(CKeyObj *o, CVec4 *ctx)
{
    CVec4 t;
    return ((CVec4 *)KeyUpdate(o, (unsigned)&t, (CKeyCtx *)ctx))->v;
}

// FUNCTION: 0x00159d60 ?Start@CCamRig@@QAEXHPAUCRigOwner@@PBUCVec4@@HMHH_N@Z (w2c MATCH 14 -> 0: `m_a0 = *pos` through CVec4's user operator= (the store then stays [edi+0xa0] and the lea ebx,&m_a0 is formed after it instead of being CSE'd in front of the store) and `m_mat.row[3] = TransformPoint(m_look, m_a0)` assigned (the esc179 [eax] read) with `p = &m_mat.row[3]` declared after it (the lea esi lands after the call); history: esc257: ddc's `CMatrix *m = &m_mat` row stores and the TransformPoint result bound to a const reference before p = &row[3] (game reads [eax], not a slot copy), 22 -> 14 (= ddc); left: lea ebx,&m_a0 placement (a raw-offset m_a0 store: same 14). Before: only the lea ebx,&m_a0 / lea esi,&row[3] placement differs: ours forms them before the first store through them, the game after; tried: owner/mode declaration order, pointer locals for a0/row[3], rp-pointer join of both arms (worse); kept: c4 copy local before the branch, SnapToGround result copied straight from the call, harness SnapToGround stand-in fixed to pos=EAX/stream=ECX/stack slot; suspect: scheduling of the lea vs the store, maybe m_a0/row[3] written through a helper; best score 22)
// Starts the rig on a subject: stores the mode, owner and look point, builds the basis through the
// camera control (Select), puts the rig matrix at the transformed look point, and drops that point to
// the ground (through the key line when `flag` is set); then hands `b` on.
struct CRigOwner { char pad00[0x40]; CShotSubject *m_40; };
struct CRigStartView                    // the fields Start writes that CCamRig does not name
{
    char        pad00[0x84];
    CRigOwner *MATCH_VOLATILE m_owner;  // +0x84 (reloaded after the stores; MATCH_VOLATILE: plain scores 22 -> 35)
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
    CVec4 *p = &m_mat.row[3];
    int c4 = v->m_c4;
    CVec4 r;
    if (v->m_d0) {
        CFlowRecord *rec = &g_flowRecords[c4];
        CKeyObj *ko = rec->m_entries[rec->m_cur].m_car->m_driver;
        CVec4 tmp;
        r.v = ((CVec4 *)KeyUpdate(ko, (unsigned)&tmp, (CKeyCtx *)p))->v;
    } else {
        r.v = SnapToGround(p, c4).v;
    }
    m_mat.row[3].y = m_a0.y + r.y;
    Resume(*(float *)&b);
}

struct CFlowEntry;
struct CFlowShotCtl;

// FUNCTION: 0x00159e80 FlowShotSetup (NONMATCHING w2c 16 -> 2 (permuter 300 s + one fix): `v` cast from `out` directly (`(CRigStartView *)((CCamRig *)out)`, not from rig: 21 -> 2), the m_c8 store `*(&v->m_c8) = six` in its own block, the matrix rows and the Solve/TransformPoint/ground tail in two scoped blocks (esc667 rule), `rec` declared at the top, `row[3].y = a0.y; row[3].y += r.y`, `180.0f + fov`, `m_90.w = b` without the `w` copy; left: the byte m_d0 store and the dword m_c4 store are swapped (source order d0, c4: 4); older: esc626 21 -> 16: `int *c8 = &v->m_c8` keeps m_c8 after the m_look copy; left: the b load (game before the m_c8 store) and the idx load; tried: `float w = b` before the slot 16, a bool slot on m_d0 19; esc257: ddc's body, fov stored first, m_c4 before m_d0, `CVec4 *dir = &m_90` + `float w = b` copy, `CMatrix *m` row stores, the result stored through rig->m_mat.row[3].y, 81 -> 21 (= ddc); left 3 load-schedule moves (idx load, look.row[3] store); m_d0 first 22; esc298: the game stores look.row[3] before the m_c8 store, ours after m_d0; source order of the int stores is honoured (m_c4 first 34), so tried: c8/d0/c4 (22), `float w = b` before the int stores (21), a `const CMatrix *src` local (21), an idx copy local (22), `m_look = *ctl` (69: operator= out of line at depth 0). Before: body near-identical but fov arrives in XMM1 (original XMM0) so the first loads/xmm numbers differ, and the game forms &m_90 in ECX early (z stored through it) which only appears here when a pointer local is used, and that local sends fov to the stack; tried: dir pointer local at x/z/all stores, bool one2 (original reads byte [ebp+0x38]; race_001 decl and stand-in changed to bool), store orders; this session: fov copy local (f0) and fov stored first, both score 81 or worse, no gain; the variant builds of --variants failed with C3861 'x74' in this session, so those were run as Edit + tryfn; suspect: fov gets XMM1 at entry (game XMM0, c takes XMM1 after it), an allocation tie LTCG picks differently, not store order; best score 81)
// f1c (still 2, ~130 more variants, docs/research/batches/f1c.md): the three GPR copies six/idx/one1 take their
// scratch registers by position, eax, ecx, eax (each avoids the one before it, EDX is pos), and the ECX load is
// then hoisted into the matrix copy; the game has six eax, one1 al, idx ecx with the stores c8, d0, c4. Source
// order c8, d0, c4 gives eax, cl, eax (4) in every IL-equivalent form (inline setters by value / reference /
// member, locals, pointer locals, casts, volatile reads or stores, an int or 1-byte struct one1, no CONV_STACK
// pins). Only a GPR user between the c8 and d0 statements gives one1 al + idx ecx (`v->m_owner = e` or
// `m_mode = mode` moved there: right registers, but that store then sits there too; `dir` declared there
// keeps ECX, so idx gets eax). Not found: what holds ECX at the d0 statement in the game and frees it for idx.
// w49f: re-checked source order c8, d0, c4 in this exact form (block store, stack pins): 4 (cl for one1, eax for idx,
// the idx load not hoisted); c8, c4, d0 stays 2 and the only diff is the d0/c4 store pair. The game hoists the idx
// load (`mov ecx,[ebp+0x30]`) above the third movaps of the look copy and loads one1 into al right before its store:
// the order of the three loads is idx, six, one1 in both builds; only the stores' order differs.
// Sets a rig up for a flow-camera shot (the sibling of Start): the shot's basis, subject, look
// distances and fov are stored, the rig matrix is put at the transformed look point, and the point is
// dropped to the ground (through the key line when d0 is set) unless `noGround`; then hands `x74` on.
// Declared with this signature in race/race_001.cpp (mangled name must agree); params there are
// placeholders: out is the rig, e its subject owner, ctl the shot's basis.
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float fov, CMatrix *out, int six, CFlowEntry *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2)
{
    CONV_STACK(out); CONV_STACK(six); CONV_STACK(e); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    CONV_STACK(ctl); CONV_STACK(look); CONV_STACK(x74); CONV_STACK(idx); CONV_STACK(one1); CONV_STACK(one2);
    CCamRig *rig = (CCamRig *)out;
    CRigStartView *v = (CRigStartView *)((CCamRig *)out);
    CFlowRecord *rec;
    rig->m_b0 = fov;
    rig->m_b8 = c;
    rig->m_mode = mode;
    rig->m_b4 = a;
    v->m_owner = (CRigOwner *)e;
    ((float *)rig)[0xbc / 4] = d;
    ((float *)rig)[0xc0 / 4] = 180.0f + fov;
    rig->m_look = *(CMatrix *)ctl;      // esc550: operator= expands at the normal depth (was four row copies)
    {
        *(&v->m_c8) = six;          // w2c (permuter 16 -> 2): the store in its own block
    }
    v->m_c4 = idx;
    v->m_d0 = one1;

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

// FUNCTION: 0x0015a030 ?Resume@CCamRig@@QAEXM@Z (NONMATCHING f2b 86 -> 80: Solve's parameter order (out, dir, basis), which fixes the `mov eax,edi` / `lea ecx,&dir` rows named below; w19a 134 -> 86 (`d.GetZ()` for the yaw, as 0x160080: same score as the `dz` copy; the same `mov eax,edi` / `lea ecx,&dir` order rows as Prepare remain; SlopeAngle(speed, d2.Length()) instead of the inline ClampF(AtanDeg) calls it out of line: 301): each `m_mat = m_mat * rot` is `{ CMatrix prod = m_mat * rot; m_mat = prod; }`: the game reads the product through its stack slot (not [eax]) and the three products share ONE slot, which also puts the first matrix temp at +0x80 (a plain assignment gave one temp per statement and +0xa0). Left (86): the slope block's second d2.Length() (see esc420 below: the game does not CSE d2*d2 across the two inline Lengths; ours does, so xmm numbering shifts from there). esc420 195 -> 134:`float dz = d.z;` passed to ATan2 (the game copies d.z to its own slot before `fld`, d.x is read from d; the copy also repacked the frame). Left: the slope block's two d2.Length() calls: the game recomputes d2*d2 for the second (no CSE, d2 kept in xmm1), ours CSEs the multiply and interleaves the shuffles (XMM numbering shifts from there); the kind 5/6 temporaries sit 0x40 lower than the game's. Before esc420: structure, calls, constants and the first half (kinds 0/4/5/6 up to CamLookAt) match; the frame layout differs: the game puts the operator*/Rotation return temporaries at +0x80/+0xe0/+0x120 with the Rotation copy at +0x40 and the length temp at +0x30, d at +0x20, ours packs them differently, which also shifts XMM numbering (d in xmm4 vs xmm3, RAD_TO_DEG in xmm6 vs xmm5); tried: eye scoped inside the first block, d/eye order, CMatrix rot local (as the game: copy of Rotation then operator*), inline SlopeAngle as ClampF(AtanDeg), reloading the kind from [edi+0xC8])
// Re-aims the rig matrix. Kinds 0 and 4 look at the subject's position, 5 at the mirrored look point,
// 6 at the point Solve gives for the stored direction; kinds 1-3 chase the subject: the yaw is turned
// toward it by a capped step, the pitch toward its slope, then the roll is levelled.
#pragma inline_depth()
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
    if (Abs(1.0f - Abs(s)) <= 1.5258789e-05f)
        pitch = UnitSign(s) * 90.0f;
    else
        pitch = ATan2(s, Sqrt(1.0f - s * s)) * RAD_TO_DEG;
    float pitchNeg = 0.0f - pitch;
    if (v->m_c8 == 1 || v->m_c8 == 2) {
        float speed = (v->m_c8 == 1) ? g_camScanSpeedA : g_camScanSpeedB;
        CVec4 d2;
        d2.v = _mm_sub_ps(v->m_owner->m_40->m_live->m_pos.v, m_mat.row[3].v);
        float unused = d2.Length();
        (void)unused;
        float dist = d2.Length();
        v->m_b8 = (ClampF(AtanDeg(speed / dist), g_camSlopeMin, g_camSlopeMax) - v->m_b8) * g_camSlopeBlend + v->m_b8;
    }
    float lim, step;
    if (v->m_c8 == 2) {
        lim = v->m_b8 * g_camLimitB;
        step = v->m_b8 / dt * g_camStepB;
    } else {
        lim = v->m_b8 * g_camLimitA;
        step = v->m_b8 / dt * g_camStepA;
    }
    if (Abs(pitchNeg) > step)
        pitchNeg = pitchNeg - UnitSign(pitchNeg) * step;
    else
        pitchNeg = 0.0f;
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
    rot = CMatrix::Rotation(m_mat.row[0], pitchNeg);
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
#pragma inline_depth(0)

// FUNCTION: 0x0015a710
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

extern CgsID g_tourEvent;               // 0x00463C30
extern float g_camDropMax;              // 0x003F7134 (25.0)
extern float g_camDropMaxTour;          // 0x003F7138 (45.0)

// FUNCTION: 0x0015a790 ?Refresh@CCamRig@@QAEXXZ
// esc608: matched (was 12). The row is assigned with CVec4::operator= before p is taken (a `p->v =` store through
// the pointer hoists lea esi above the call); the capped drop is clamped into d per branch and added once
// (`d + r.y`: the per-branch `MinF(..) + r.y` put the sum in the MinF register).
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
            CFlowRecord *rec = &g_flowRecords[v->m_c4];
            r.v = KeyPoint(rec->m_entries[rec->m_cur].m_car->m_driver, p);
        } else {
            r.v = SnapToGround(p, v->m_c4).v;
        }
        m_mat.row[3].y = m_a0.y + r.y;
    } else if (m_mode == 1) {
        int idx = FindVehicleIndex(g_tourEvent) + 1;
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

// 0xFF270 CMatrix::Orthonormalise (core/matrix.h; net/C_vt_003AC6E8.cpp; the matrix in ESI)

// FUNCTION: 0x0015a970 ?Prepare@CCamRig@@QAEXM@Z (f2b MATCH: Solve's parameter order is (out, dir, basis, f, g), so the call evaluates basis (`mov eax,edi`) before `&dir` (`lea ecx`); see the note at Solve. Before: w19a 213 -> 6,written after its matched twin 0x160080 (cameratuning.cpp; found with lookalike.py --source): block-scoped products (213 -> 168), the angles as `q.z = 0; q.x = pn; q.y = yaw; CVec4 ang; ang.v = q.v;` then Rotation(.., ang.y) / (.., ang.x) (168 -> 71: the game's z, x, y stores and the movaps copy, and the eye/dir/d slots follow), `d.GetZ()` for the yaw (71 -> 36), the roll as `(Dot(g_camUp) < 0.0f) ? 180.0f : 0.0f` (36 -> 14), `live` loaded before the look copy and `&live->m_pos` after NormaliseLook (14 -> 6). Left (6, 2 moved rows): in case 6 the game sets `mov eax,edi` (&m_look) before `lea ecx,&dir`, ours the reverse (the same two rows differ in Resume 0x15A030); a `CMatrix *basis = &m_look` local changed nothing. Intermediate text, 213 -> 168: the three `m_mat = m_mat * rot` as block-scoped `CMatrix prod = m_mat * rot; m_mat = prod;` (as Resume 0x15A030): the matrix temps now sit at the game's +0xC0/+0x120 slots, 0 rows differ in the Rotation/operator* tail. Left (168): eye/dir swapped (game eye +0x20 sharing d's slot, dir +0x30; ours eye +0x30, dir +0x20), pn/lim/step slots ([esp+0x10/0x14/0x18] in the game, ours rotated), the game keeps q = (pn, yaw, 0) in memory (z, x, y stores, then a movaps self-copy [esp+0x20] -> [esp+0x20]) where ours keeps the three in registers. Tried w19a: `float dz = d.z` before ATan2 (Resume's form; moved d to +0x30: 174), block-scoped eye (neutral), step declared before lim (neutral), q from a forceinline returning-by-value helper (GPR copies: 184), a TurnBy(CMatrix*, const CVec4 &q) helper (344). Earlier esc433: 290 -> 213:`look = m_mat` (CMatrix assignment: rows through ESI = &m_mat, as the game) with lp computed before it (a `live` local with &live->m_pos after NormaliseLook: 256), `g * (m_b8 / f)` operand order, and both `0.0f - ATan2(..) * RAD_TO_DEG` split into a named product then `0.0f - p` (one expression folds to `* -57.29578f`, constset ours-only -57.2958). Left: the 64 stack-slot rows (eye/dir +0x20/+0x30 swapped in kinds 5/6, the game's CamLookAt/TransformPoint result temps 0x40 higher). The SlopeAngle Length is out of line in ours too now. Earlier: kind dispatch (test, cmp 1-3, sub/dec chain), reloads of [edi+0xC8] and the first half match; differs: the game calls CVec4::Length out of line for the SlopeAngle argument (0x13C10) while inline for the first and last Length, ours inlines all three (inline_depth(0) also stops Abs/ATan2/Sqrt/Dot expanding, so no depth setting gives the game's mix), eye/dir stack slots swapped (+0x20/+0x30), temporaries layout; tried: inline_depth(0) with __forceinline wrappers, default depth, switch vs if-chain, eye at function scope, block-scoped eye)
// Brings the rig matrix up to date for this frame (dt = f): kinds 4-6 look at their point like Resume;
// kinds 1-3 chase the subject by steps: the yaw and pitch toward the subject are capped by the
// smoothed slope angle, the roll is levelled, and the basis is re-orthonormalised.
#pragma inline_depth()
// w20b (6, before f2b's Solve parameter order): case 6 `mov eax,edi` / `lea ecx,&dir` order (the game's callers 0x15A131
// and 0x15A9FE both do eax first for a stack dir, 0x15A762 does lea ecx first for a heap dir): `const CVec4 *dp = &dir` 6,
// dir declared with eye at switch scope and assigned in the arm 164 (worse). f2b tries with the old order: a forceinline
// SolveFrom(basis, out, from, f, w) that copies the direction 6, the w store through a pointer local 34.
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
        float pn = 0.0f - pdeg;     // esc433: `0.0f - a * K` folded to `a * -K` (the game keeps xorps/subss)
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
        if (Abs(m_mat.row[0].y) <= 1.5258789e-05f) {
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

// esc593: the aligned frame of 0x15B100 from a call-free forceinline helper, not a dead CVec4 in the body
// (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void CamExportAlign16()
{
    CVec4 aligned;                      // reproduces the aligned frame
    (void)aligned;
}

// FUNCTION: 0x0015b100
// esc298: the pose goes through CQuatPos::FromMatrix (out->Pose()) under inline_depth(1), so the helper
// inlines while its GetQuat call stays out of line (the game keeps out+0x20 in EDI across that call).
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
bool C_vt_003A93D0::Fill(CCamOut *out)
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
#define SPLAT_MUL(a, s) (sc = (s), _mm_mul_ps((a), _mm_load1_ps(&sc)))

#pragma inline_depth()
// FUNCTION: 0x0015b320 ?CamReseed@@YAXPAVC_vt_003A93D0@@M@Z (NONMATCHING f10b 87 -> 82: the new velocity as a `newVel` local stored after np (the m_1d0 load now sits after `cur - goal` as in the game; its store is 6 rows late). Left: the game takes `lea r,[esp+0xc]` afresh for each of the five splats (five inline-call temporaries in one slot), ours reuses one address (`mov ecx,edx`). esc538 98 -> 87: the splat stores to sc follow the game's order t, dt, t, e, e: `dv = diff*t` as its own statement (inside the dt splat the comma stored dt first) and the m_1d0 update before np. Left: ours hoists the m_1d0 load above the poly and stores m_1d0 before np, the game loads it after `cur - goal` and interleaves; tried esc538: a forceinline SplatMul with its own float per call (106: slots split to [esp+8]), m_1d0 read at both uses (87, unchanged), vel declared after dv (87). esc435: the angle wrap is fixed by a named product `wrap = s * -360; d = wrap + d` (mulss [-360] + addss as the game): 108 -> 98; older note:structure, constants, poly and the splat slots all [esp+0xc] match the shape, but the angle wrap compiles to subss (d - sign*360) where the game has addss of sign*-360, the Abs/union temporaries use [esp+8] where the game uses [esp+0xc], and the damping multiplies schedule differently (game forms tmp*t right after tmp, ours defers it); tried: CVec4 operator form (dt moved to xmm3), intrinsic ScaleBy helper, shared splat float, separate-statement poly (now matches), s*-360+d vs d+=s*-360; esc385 checked: the game reads -360 at 0x3B1A00 and adds (xmm1 = s*-360; xmm1 += d), ours folds to d - s*360; no lookalike exists)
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
            float wrap = s.f * -360.0f;
            d = wrap + d;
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
    __m128 dv = SPLAT_MUL(diff, t);
    __m128 vel = cam->m_1d0.v;
    __m128 tmp = SPLAT_MUL(_mm_add_ps(vel, dv), dt);
    __m128 tt = SPLAT_MUL(tmp, t);
    diff = _mm_add_ps(diff, tmp);
    __m128 newVel = SPLAT_MUL(_mm_sub_ps(vel, tt), e);
    CVec4 np;
    np.v = _mm_add_ps(goal.v, SPLAT_MUL(diff, e));
    cam->m_1d0.v = newVel;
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
            float step = g_k3A69C4;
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
// f40a: `extern inline` (esc514 COMDAT form, as the race_001 stand-in already was): the game's
// caller Func_166790 0x166790 reloads its two float locals from the stack after this call though
// the body writes only XMM0; with a plain definition the whole-program link kept them in XMM1/XMM2
// (link score 38 -> 0, relink f40a_b2).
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

extern inline __declspec(noinline) void CFlowSnapshot::Apply(void *dst)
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
