// A camera rig object (config/tu_split.csv, 0x159C00-0x15B670, vtable 0x3A93D0).
// Not decompiled: 0x159C90 (Solve), 0x15A790, 0x15A970 and the rest. Placeholder names.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "core/maths.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "race/flowrecord.h"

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
