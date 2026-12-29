// Differential test kernels for the no-asm configuration (tools/portnoasm.py --diff).
//
// tools/portnoasm.py expands this template twice: config A with the src/ / include/ text as it is (the inline asm)
// and config B with the no-asm transform (tools/portnoasm.py noasm_text: guards off, SUBST bodies). Directives:
//   @FUNC <file> <regex>@   the function starting at the first line matching regex, to its closing `}` at column 0
//   @GUARD <file> <regex>@  the first `#if defined(_M_IX86)` .. `#endif` region at or after the regex line
//   @GUARDUP <file> <regex>@  the last such region starting at or before the regex line
//   @BLOCK <file> <regex>@  the run of `__asm` lines after the regex line (an unguarded site)
// so both configs test the code the builds compile, not copies. Each kernel takes its inputs from `in` (floats; ints
// bit-cast) and writes its results to `out`; tools/portnoasm_diff/main.cpp compares A and B bit for bit.
// Not part of the port build (it is outside port/).

#define K(name) static void name(const float *in, float *out)
static inline int I(const float *p) { int v; memcpy(&v, p, 4); return v; }
static inline unsigned U(const float *p) { unsigned v; memcpy(&v, p, 4); return v; }
static inline void PI_(float *p, int v) { memcpy(p, &v, 4); }
static inline CVec4 V(const float *p) { CVec4 r; r.x = p[0]; r.y = p[1]; r.z = p[2]; r.w = p[3]; return r; }
static inline void PV(float *p, const CVec4 &v) { p[0] = v.x; p[1] = v.y; p[2] = v.z; p[3] = v.w; }
static inline CMatrix M(const float *p) { CMatrix m; for (int i = 0; i < 4; i++) m.row[i] = V(p + 4 * i); return m; }
static inline void PM(float *p, const CMatrix &m) { for (int i = 0; i < 4; i++) PV(p + 4 * i, m.row[i]); }

// ---- core/maths.h, core/ftoi.h (included whole) ----
K(k_Min) { PI_(out, Min(I(in), I(in + 1))); }
K(k_Max) { PI_(out, Max(I(in), I(in + 1))); }
K(k_Clamp) { PI_(out, Clamp(I(in), I(in + 1), I(in + 2))); }
K(k_AbsInt) { PI_(out, AbsInt(I(in))); }
K(k_Abs) { out[0] = Abs(in[0]); }
K(k_Sin) { out[0] = Sin(in[0]); }
K(k_Cos) { out[0] = Cos(in[0]); }
K(k_Tan) { out[0] = Tan(in[0]); }
K(k_ATan2) { out[0] = ATan2(in[0], in[1]); }
K(k_AtanDeg) { out[0] = AtanDeg(in[0]); }
K(k_MinF) { out[0] = MinF(in[0], in[1]); }
K(k_MaxF) { out[0] = MaxF(in[0], in[1]); }
K(k_ClampF) { out[0] = ClampF(in[0], in[1], in[2]); }
K(k_Floor) { out[0] = Floor(in[0]); }
K(k_Sqrt) { out[0] = Sqrt(in[0]); }
K(k_IsNearZero) { PI_(out, IsNearZero(in[0]) ? 1 : 0); }
K(k_FloatToInt) { PI_(out, FloatToInt(in[0])); }

// ---- audio/dspfilter.h, render/carmeshdraw.h, vehicle/collisionhull.h (their asm helpers only) ----
namespace dsp1 {
@FUNC include/audio/dspfilter.h ^inline float MinSS@
@GUARD include/audio/dspfilter.h ^// cvttss2si in inline asm@
}
K(k_MinSS) { out[0] = dsp1::MinSS(in[0], in[1]); }
K(k_TruncSS) { PI_(out, dsp1::TruncSS(in[0])); }
namespace rb1 {
@FUNC include/render/carmeshdraw.h ^inline float CosF@
}
K(k_CosF) { out[0] = rb1::CosF(in[0]); }
namespace ch1 {
@FUNC include/vehicle/collisionhull.h ^inline CVec4 Vec4Min@
@FUNC include/vehicle/collisionhull.h ^inline CVec4 Vec4Max@
}
K(k_Vec4Min) { PV(out, ch1::Vec4Min(V(in), V(in + 4))); }
K(k_Vec4Max) { PV(out, ch1::Vec4Max(V(in), V(in + 4))); }

// ---- core/vec4.h, core/matrix.h ----
K(k_Vec4Neg) { CVec4 a = V(in); PV(out, -a); }
K(k_Lerp) { PV(out, Lerp(V(in), V(in + 4), in[8])); }
K(k_LerpCall) { PV(out, LerpCall(V(in), V(in + 4), in[8])); }
K(k_MatMul) { CMatrix a = M(in), b = M(in + 16); PM(out, a * b); }
K(k_MatMulEq) { CMatrix a = M(in), b = M(in + 16); CMatrix r = (a *= b); PM(out, a); PM(out + 16, r); }
K(k_TransformPoint) { PV(out, TransformPoint(M(in), V(in + 16))); }
K(k_TransformDirection) { PV(out, TransformDirection(M(in), V(in + 16))); }
K(k_TransformPointsInline)
{
    CMatrix m = M(in);
    CVec4 src[3], dst[3];
    for (int i = 0; i < 3; i++) src[i] = V(in + 16 + 4 * i);
    TransformPointsInline(&m, dst, src, 3);
    for (int i = 0; i < 3; i++) PV(out + 4 * i, dst[i]);
}

// ---- src/ helpers ----
namespace net1 {
@FUNC src/net/networkplayer.cpp ^CVec4 AbsVec\(const CVec4 &a\)@
@FUNC src/net/networkplayer.cpp ^static __forceinline CVec4 ClampVec@
}
K(k_AbsVec) { PV(out, net1::AbsVec(V(in))); }
K(k_ClampVec) { CVec4 v = V(in), lo = V(in + 4), hi = V(in + 8); PV(out, net1::ClampVec(&v, &lo, &hi)); }
namespace m1 {
__declspec(align(16)) CVec4 g_zeroVec4;
struct CBoxBasis { CVec4 edge[3]; CVec4 origin; };
struct CBoxCorners { CVec4 corner[8]; void Build(const CBoxBasis *box); };
@FUNC src/cg1/math/intersection.cpp ^inline CVec4 AbsVec4@
@FUNC src/cg1/math/intersection.cpp ^inline CVec4 MaxZeroVec4@
@FUNC src/cg1/math/intersection.cpp ^static __forceinline float MaxF3@
@FUNC src/cg1/math/intersection.cpp ^void CBoxCorners::Build@
@FUNC src/cg1/math/intersection.cpp ^static __forceinline CVec4 LerpDirect@
@GUARDUP src/cg1/math/intersection.cpp ^// FUNCTION: 0x001b23f0@
}
K(k_AbsVec4) { PV(out, m1::AbsVec4(V(in))); }
K(k_MaxZeroVec4) { m1::g_zeroVec4.v = _mm_setzero_ps(); PV(out, m1::MaxZeroVec4(V(in))); }
K(k_MaxF3) { out[0] = m1::MaxF3(in[0], in[1], in[2]); }
K(k_BoxCornersBuild)
{
    m1::CBoxBasis b;
    for (int i = 0; i < 3; i++) b.edge[i] = V(in + 4 * i);
    b.origin = V(in + 12);
    m1::CBoxCorners c;
    c.Build(&b);
    for (int i = 0; i < 8; i++) PV(out + 4 * i, c.corner[i]);
}
K(k_LerpDirect) { PV(out, m1::LerpDirect(V(in), V(in + 4), in[8])); }
K(k_FrustumTest)
{
    __declspec(align(16)) float f[24];
    __declspec(align(16)) float c[32];
    memcpy(f, in, sizeof f);
    memcpy(c, in + 24, sizeof c);
    PI_(out, m1::FrustumTest(f, c));
}
namespace g10 {
@FUNC src/hud/stylisedtext2d.cpp ^static __forceinline CVec4 LerpSpillA@
@FUNC src/hud/stylisedtext2d.cpp ^static __forceinline CVec4 LerpAB@
}
K(k_LerpSpillA) { CVec4 a = V(in), b = V(in + 4); PV(out, g10::LerpSpillA(a, b, in[8])); }
K(k_LerpAB) { CVec4 a = V(in), b = V(in + 4); PV(out, g10::LerpAB(a, b, in[8])); }
namespace cam1 {
@FUNC src/camera/blendcamera.cpp ^static inline float Dot4@
}
K(k_Dot4) { CVec4 a = V(in), b = V(in + 4); out[0] = cam1::Dot4(&a, &b); }
namespace r2d6 {
@FUNC src/cg1/render2d/batch2d.cpp ^static __forceinline unsigned MinU\(unsigned a, unsigned b\)$@
}
K(k_MinU) { PI_(out, (int)r2d6::MinU(U(in), U(in + 1))); }
namespace fe4 {
inline CVec4 Vec4Min(const CVec4 &a, const CVec4 &b) { return ch1::Vec4Min(a, b); }
@FUNC src/frontend/render/textsprites.cpp ^static inline CVec4 FeVec4Min@
}
K(k_FeVec4Min) { PV(out, fe4::FeVec4Min(V(in), V(in + 4))); }
namespace w5a8 {
@FUNC src/frontend/widgets/onscreenkeyboard.cpp ^extern inline __declspec\(noinline\) bool FeVec4Equal@
}
K(k_FeVec4Equal) { PI_(out, w5a8::FeVec4Equal(V(in), V(in + 4)) ? 1 : 0); }
namespace r7 {
@FUNC src/render/streaks.cpp ^static __forceinline float StreakMin3@
}
K(k_StreakMin3) { out[0] = r7::StreakMin3(in[0], in[1], in[2]); }
namespace r6 {
@FUNC src/render/lensflare.cpp ^void TransformVec3Array@
}
K(k_TransformVec3Array)
{
    CVec4 m[3], src[3], dst[3];
    for (int i = 0; i < 3; i++) { m[i] = V(in + 4 * i); src[i] = V(in + 12 + 4 * i); }
    r6::TransformVec3Array(m, dst, src, 3);
    for (int i = 0; i < 3; i++) PV(out + 4 * i, dst[i]);
}
namespace r8 {
@FUNC src/render/trailend.cpp ^void TransformPointsSSE@
}
K(k_TransformPointsSSE)
{
    CMatrix m = M(in);
    CVec4 src[3], dst[3];
    for (int i = 0; i < 3; i++) src[i] = V(in + 16 + 4 * i);
    r8::TransformPointsSSE(&m, dst, src, 3);
    for (int i = 0; i < 3; i++) PV(out + 4 * i, dst[i]);
}
namespace wat {
@FUNC src/render/viewrender.cpp ^extern inline void __stdcall InvertRigid@
}
K(k_InvertRigid) { CMatrix m = M(in); wat::InvertRigid(&m); PM(out, m); }
namespace v1108 {
@FUNC src/vehicle/rigidbody.cpp ^static __forceinline CVec4 AbsOf\(@
}
K(k_AbsOf) { PV(out, v1108::AbsOf(V(in))); }
namespace rum {
@FUNC src/vehicle/playercarphysics.cpp ^static __forceinline CVec4 AbsOfQ@
}
K(k_AbsOfQ) { PV(out, rum::AbsOfQ(V(in))); }
namespace v12 {
struct CTagV3 { float x, y, z; };
struct CTagV4 { float x, y, z, w; };
@FUNC src/vehicle/cartags.cpp ^static __forceinline void TagTransformPoint@
}
K(k_TagTransformPoint)
{
    CMatrix m = M(in);
    v12::CTagV3 v = { in[16], in[17], in[18] };
    v12::CTagV4 o;
    v12::TagTransformPoint(&o, &v, &m);
    out[0] = o.x; out[1] = o.y; out[2] = o.z; out[3] = o.w;
}
namespace ws {
@FUNC src/world/worldstream.cpp ^inline int AbsIntCopy@
}
K(k_AbsIntCopy) { PI_(out, ws::AbsIntCopy(I(in))); }
namespace tm1 {
@FUNC src/world/trafficsystem.cpp ^static __forceinline int MinForced@
@FUNC src/world/trafficsystem.cpp ^static __forceinline int MaxForced@
@FUNC src/world/trafficsystem.cpp ^static __forceinline CVec4 LerpVecAsm@
}
K(k_MinForced) { PI_(out, tm1::MinForced(I(in), I(in + 1))); }
K(k_MaxForced) { PI_(out, tm1::MaxForced(I(in), I(in + 1))); }
K(k_LerpVecAsm) { CVec4 a = V(in), b = V(in + 4); PV(out, tm1::LerpVecAsm(&a, &b, in[8])); }
namespace cor {
@FUNC src/fx/effectsmanager.cpp ^static __forceinline CVec4 FxTransformPointExpand@
@FUNC src/fx/effectsmanager.cpp ^static __forceinline CVec4 FxTransformDirectionExpand@
@FUNC src/fx/effectsmanager.cpp ^static __forceinline float FxMaxF3@
}
K(k_FxTransformPointExpand) { PV(out, cor::FxTransformPointExpand(M(in), V(in + 16))); }
K(k_FxTransformDirectionExpand) { PV(out, cor::FxTransformDirectionExpand(M(in), V(in + 16))); }
K(k_FxMaxF3) { out[0] = cor::FxMaxF3(in[0], in[1], in[2]); }
namespace v4 {
using r8::TransformPointsSSE;
@GUARDUP src/vehicle/hullcollision.cpp ^// HAND-ASM: Criterion's SSE point transform@
@FUNC src/vehicle/hullcollision.cpp ^inline void TransformDirectionsInline@
@FUNC src/vehicle/hullcollision.cpp ^static __forceinline CVec4 AbsOfV@
}
K(k_TRANSFORM_POINTS_ASM)
{
    CMatrix m = M(in);
    CVec4 src[3], dst[3];
    for (int i = 0; i < 3; i++) src[i] = V(in + 16 + 4 * i);
    const CMatrix *pm = &m;
    CVec4 *pd = dst;
    const CVec4 *ps = src;
    int n = 3;
    using namespace v4;
    TRANSFORM_POINTS_ASM(pm, pd, ps, n, kTpLoop);
    for (int i = 0; i < 3; i++) PV(out + 4 * i, dst[i]);
}
K(k_TransformDirectionsInline)
{
    CMatrix m = M(in);
    CVec4 src[3], dst[3];
    for (int i = 0; i < 3; i++) src[i] = V(in + 16 + 4 * i);
    v4::TransformDirectionsInline(&m, dst, src, 3);
    for (int i = 0; i < 3; i++) PV(out + 4 * i, dst[i]);
}
K(k_AbsOfV) { PV(out, v4::AbsOfV(V(in))); }
namespace race1 {
@GUARD src/race/crashcamera.cpp ^// ClampF writing its result straight@
}
K(k_ClampInto) { float r; float hi = in[2]; ClampInto(r, in[0], in[1], hi); out[0] = r; }
#undef ClampInto

// ---- partdamage.cpp: asm statements inside long functions (the region pasted into a kernel with its locals) ----
namespace p2 {
struct CDebugBox { CVec4 min; CVec4 max; };
@FUNC src/physics/partdamage.cpp ^CVec4 ClampToBounds@
}
K(k_ClampToBounds) { CVec4 v = V(in); CVec4 b[2] = { V(in + 4), V(in + 8) }; PV(out, p2::ClampToBounds(&v, b)); }
K(k_BoxMinMax)
{
    p2::CDebugBox box;
    box.min = V(in);
    box.max = V(in + 4);
    p2::CDebugBox *out_ = &box;
    using p2::CDebugBox;
    bool Split = in[8] > 0.0f;
#define out out_
@GUARD src/physics/partdamage.cpp ^    // spilled &max and the out parameter in its stack home@
#undef out
    PV(out, box.min);
    PV(out + 4, box.max);
}
K(k_ClampT2)
{
    float t = in[0];
    float c, c2;
@GUARD src/physics/partdamage.cpp ^void CPartFx::Func_1298B0@
    out[0] = c;
    out[1] = c2;
}
K(k_ExtMinMax)
{
    CVec4 pos = V(in), ext = V(in + 4);
    CVec4 lo4, hi4;
@GUARD src/physics/partdamage.cpp ^    CVec4 lo4, hi4;@
    PV(out, lo4);
    PV(out + 4, hi4);
}
K(k_PoseMax)
{
    __declspec(align(16)) char pose[0x900];
    memcpy(pose + 0x8F4, in, 4);
    char *m_pose = pose;
    float c2 = in[1];
    CVec4 ext = V(in + 2);
    float m;
@GUARD src/physics/partdamage.cpp ^    float \*pf = \(float \*\)\(\(char \*\)m_pose \+ 0x1010\);@
    out[0] = m;
}
K(k_ClampLoHi)
{
    float hi = in[2];
    float lo = in[1];
    float t = in[0];
    {
        float x = t;
@GUARD src/physics/partdamage.cpp ^    float t = d.Length\(\) / span.Length\(\);@
    }
    out[0] = t;
}
K(k_ClampLim)
{
    float v = in[0];
    float lim;
    {
        float x = v, hi = in[1], lo = -20.0f;
@GUARD src/physics/partdamage.cpp ^            float x = v, hi = g_k3A7950, lo = -20.0f;@
    }
    out[0] = lim;
}
K(k_ClampM17c)
{
    struct { float m_17c; } fx_, *fx = &fx_;
    fx_.m_17c = in[0];
    float clamped;
@GUARD src/physics/partdamage.cpp ^    float clamped;@
    out[0] = clamped;
}
// trafficwreck.cpp: the unguarded fld / fabs / fstp on a local (SUBST in config B)
K(k_TrafficAbs)
{
    float ad = in[0];
@BLOCK src/traffic/trafficwreck.cpp ^            float ad = d;@
    out[0] = ad;
}

// ---- RenderWare: the matrix product and the point by a matrix ----
namespace rw1 {
typedef float RwReal;
struct RwV3d { float x, y, z; };
struct __declspec(align(16)) RwMatrix { float e[16]; };
@FUNC src/renderware/src/plcore/bamatrix.c ^RwMatrix \*_rwMatrixMultiply@
@FUNC src/renderware/src/plcore/bavector.c ^RwV3d \*RwV3dTransformPoint@
}
K(k_RwMatrixMultiply)
{
    rw1::RwMatrix a, b, d;
    memcpy(&a, in, 64);
    memcpy(&b, in + 16, 64);
    rw1::_rwMatrixMultiply(&d, &a, &b);
    memcpy(out, &d, 64);
}
K(k_RwTransformPoint)
{
    rw1::RwMatrix m;
    memcpy(&m, in, 64);
    rw1::RwV3dTransformPoint((rw1::RwV3d *)out, (const rw1::RwV3d *)(in + 16), &m);
}

enum { D_ANGLE, D_ANY, D_INT, D_VEC, D_SMALLINT, D_FRUSTUM };
struct KernelRow { const char *name; void (*fn)(const float *, float *); int nin, nout, domain, intout; };
#define R(n, nin, nout, dom, io) { #n, k_##n, nin, nout, dom, io }
extern "C" const KernelRow KERNELS[] = {
    R(Min, 2, 1, D_INT, 1), R(Max, 2, 1, D_INT, 1), R(Clamp, 3, 1, D_INT, 1), R(AbsInt, 1, 1, D_INT, 1),
    R(Abs, 1, 1, D_ANY, 0), R(Sin, 1, 1, D_ANGLE, 0), R(Cos, 1, 1, D_ANGLE, 0), R(Tan, 1, 1, D_ANGLE, 0),
    R(ATan2, 2, 1, D_ANY, 0), R(AtanDeg, 1, 1, D_ANY, 0), R(MinF, 2, 1, D_ANY, 0), R(MaxF, 2, 1, D_ANY, 0),
    R(ClampF, 3, 1, D_ANY, 0), R(Floor, 1, 1, D_ANY, 0), R(Sqrt, 1, 1, D_ANY, 0), R(IsNearZero, 1, 1, D_ANY, 1),
    R(FloatToInt, 1, 1, D_ANY, 1), R(MinSS, 2, 1, D_ANY, 0), R(TruncSS, 1, 1, D_ANY, 1), R(CosF, 1, 1, D_ANGLE, 0),
    R(Vec4Min, 8, 4, D_VEC, 0), R(Vec4Max, 8, 4, D_VEC, 0), R(Vec4Neg, 4, 4, D_VEC, 0), R(Lerp, 9, 4, D_VEC, 0),
    R(LerpCall, 9, 4, D_VEC, 0), R(MatMul, 32, 16, D_VEC, 0), R(MatMulEq, 32, 32, D_VEC, 0),
    R(TransformPoint, 20, 4, D_VEC, 0), R(TransformDirection, 20, 4, D_VEC, 0),
    R(TransformPointsInline, 28, 12, D_VEC, 0), R(AbsVec, 4, 4, D_VEC, 0), R(ClampVec, 12, 4, D_VEC, 0),
    R(AbsVec4, 4, 4, D_VEC, 0), R(MaxZeroVec4, 4, 4, D_VEC, 0), R(MaxF3, 3, 1, D_ANY, 0),
    R(BoxCornersBuild, 16, 32, D_VEC, 0), R(LerpDirect, 9, 4, D_VEC, 0), R(FrustumTest, 56, 1, D_FRUSTUM, 1),
    R(LerpSpillA, 9, 4, D_VEC, 0), R(LerpAB, 9, 4, D_VEC, 0), R(Dot4, 8, 1, D_VEC, 0), R(MinU, 2, 1, D_INT, 1),
    R(FeVec4Min, 8, 4, D_VEC, 0), R(FeVec4Equal, 8, 1, D_SMALLINT, 1), R(StreakMin3, 3, 1, D_ANY, 0),
    R(TransformVec3Array, 24, 12, D_VEC, 0), R(TransformPointsSSE, 28, 12, D_VEC, 0),
    R(InvertRigid, 16, 16, D_VEC, 0), R(AbsOf, 4, 4, D_VEC, 0), R(AbsOfQ, 4, 4, D_VEC, 0),
    R(TagTransformPoint, 19, 4, D_VEC, 0), R(AbsIntCopy, 1, 1, D_INT, 1), R(MinForced, 2, 1, D_INT, 1),
    R(MaxForced, 2, 1, D_INT, 1), R(LerpVecAsm, 9, 4, D_VEC, 0), R(FxTransformPointExpand, 20, 4, D_VEC, 0),
    R(FxTransformDirectionExpand, 20, 4, D_VEC, 0), R(FxMaxF3, 3, 1, D_ANY, 0),
    R(TRANSFORM_POINTS_ASM, 28, 12, D_VEC, 0), R(TransformDirectionsInline, 28, 12, D_VEC, 0),
    R(AbsOfV, 4, 4, D_VEC, 0), R(ClampInto, 3, 1, D_ANY, 0), R(ClampToBounds, 12, 4, D_VEC, 0),
    R(BoxMinMax, 9, 8, D_VEC, 0), R(ClampT2, 1, 2, D_ANY, 0), R(ExtMinMax, 8, 8, D_VEC, 0),
    R(PoseMax, 6, 1, D_ANY, 0), R(ClampLoHi, 3, 1, D_ANY, 0), R(ClampLim, 2, 1, D_ANY, 0),
    R(ClampM17c, 1, 1, D_ANY, 0), R(TrafficAbs, 1, 1, D_ANY, 0),
    R(RwMatrixMultiply, 32, 16, D_VEC, 0), R(RwTransformPoint, 19, 3, D_VEC, 0),
    { 0, 0, 0, 0, 0, 0 }
};
