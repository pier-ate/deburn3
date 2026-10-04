// A camera rig object (config/tu_split.csv, 0x159C00-0x15B670, vtable 0x3A93D0).
// Not decompiled: 0x159C90 (Solve), 0x15A790, 0x15A970 and the rest. Placeholder names.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "core/maths.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"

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

// Sin/Cos expanded inline (the game calls TransformPoint out of line, so inline_depth is 0 below).
static __forceinline float SinInl(float x)
{
    float r;
    __asm fld x
    __asm fsin
    __asm fstp r
    return r;
}
static __forceinline float CosInl(float x)
{
    float r;
    __asm fld x
    __asm fcos
    __asm fstp r
    return r;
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
    __asm fld rad
    __asm fsin
    __asm fstp sn
    __asm fld rad
    __asm fcos
    __asm fstp cosv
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
#pragma inline_depth()

// FUNCTION: 0x0015b160 ?V00@C_vt_003A93D0@@UAEXXZ
// Shared by the vtables 0x3A9384, 0x3A93D0, 0x3A94FC and 0x3A975C (clears the byte at +4).
void C_vt_003A93D0::V00()
{
    ((char *)this)[4] = 0;     // (the vtable-0x3A93D0 view pads the vptr to 16; the byte is at +4)
}
