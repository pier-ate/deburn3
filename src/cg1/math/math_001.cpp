// Math library 2 (SSE geometry), config/tu_split.csv tu 521 (0x1AF980-0x1B2B90). Only the small
// functions are decompiled so far.
#include "cg1/math_001.h"
#include "cg1/spheretree.h"
#include "vehicle/collisionhull.h"
#include "core/conv.h"
#include "score/scoregate.h"          // CMoveSegment, SegmentHitsSphere

// FUNCTION: 0x001b02b0
// Turns the header's stored offsets into pointers.
void CFixupHeader::Fixup()
{
    if (m_20)
        m_20 += (int)this;
    if (m_24)
        m_24 = (CFixupRecord *)((int)m_24 + (int)this);
    unsigned short i = 0;
    if (m_2C != 0) {
        if (i < m_count) {
            do {
                CFixupRecord *r = &m_24[i];
                r->a += (int)r;
                i++;
                r->b += (int)r;
            } while (i < m_count);
        }
        return;
    }
    if (m_count > 0) {
        do {
            CFixupRecord *r = &m_24[i];
            r->a += (int)r;
            i++;
            r->b += (int)r;
        } while (i < m_count);
    }
}

// Componentwise |a| in inline asm (the same helper as AbsVec 0xFF090, expanded here).
// HAND-ASM: the AbsVec helper (net/C_vt_003AC6E8.cpp 0xFF090) expanded; see AbsVec for the evidence.
inline CVec4 AbsVec4(const CVec4 &a)
{
#if defined(_M_IX86)
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_andnot_ps(_mm_set1_ps(-0.0f), a.v);
    return r;
#endif
}

// Componentwise max(a, 0) against the zero vector in .data, in inline asm.
// HAND-ASM: `mov edi, offset g_zeroVec4; maxps xmm0,[edi]` (0x1B0420); the compiler would use the
// global as a direct memory operand.
inline CVec4 MaxZeroVec4(const CVec4 &a)
{
#if defined(_M_IX86)
    const CVec4 *pa = &a;
    CVec4 r;
    __asm {
        mov     esi, pa
        mov     edi, offset g_zeroVec4
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_max_ps(a.v, g_zeroVec4.v);
    return r;
#endif
}

// FUNCTION: 0x001b0330 ?SlabClip@@YG_NPAM0MMMM@Z (NONMATCHING body matches except: tMin arrives in EAX (original EDX; tMax=ECX matches), `mov al,1` is not hoisted above the final stores, and the parallel case ends with an inline `xor al,al` where the original jumps to one shared fail block; tried: __fastcall decl, swapped (tMin,tMax) decl, !(x >= y) NaN forms, bool local returned, one combined `||` condition)
bool __stdcall SlabClip(float *tMax, float *tMin, float p1, float p0, float lo, float hi)
{
    float d = p1 - p0;
    if (IsNearZero(d)) {
        // parallel to the slab: inside or out for the whole segment
        if (!(p0 >= lo) || !(hi >= p0))
            return false;
        return true;
    }
    float inv = 1.0f / d;
    float a, b;
    if (inv > 0.0f) {
        a = lo;
        b = hi;
    } else {
        a = hi;
        b = lo;
    }
    float t1 = (b - p0) * inv;
    float t0 = (a - p0) * inv;
    if (!(t1 >= *tMin))
        return false;
    if (!(*tMax >= t0))
        return false;
    *tMin = MaxF(*tMin, t0);
    *tMax = MinF(*tMax, t1);
    return true;
}

// FUNCTION: 0x001b0420
bool SphereTouchesBox(const CAabb *box, const CVec4 *sphere)
{
    CVec4 half = Vec4Sub(box->a, box->b) * 0.5f;
    CVec4 centre = Vec4Add(box->b, half);
    CVec4 d = Vec4Sub(*sphere, centre);
    d = AbsVec4(d);
    d = Vec4Sub(d, half);
    d = MaxZeroVec4(d);
    float distSq = LengthSq(d);
    if (sphere->w * sphere->w > distSq)
        return true;
    return false;
}

// FUNCTION: 0x001b06e0
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    CVec4 c;
    c = *sphere;
    float r = sphere->w;
    float negR = 0.0f - r;
    int result = 2;
    int i = 0;
    const SPlane *plane = &frustum->m_far;
    for (; i < 2; i++, plane++) {
        float dist = c.Dot(*(const CVec4 *)plane) - plane->d;
        if (dist > r)
            return 0;
        if (dist > negR)
            result = 1;
    }
    CVec4 d = Vec4Sub(Vec4Add(Vec4Add(*(const CVec4 *)frustum->m_nx * c.x, *(const CVec4 *)frustum->m_ny * c.y),
                              *(const CVec4 *)frustum->m_nz * c.z),
                      *(const CVec4 *)frustum->m_d);
    if (d.x > r || d.y > r || d.z > r || d.w > r)
        return 0;
    if (d.x > negR || d.y > negR || d.z > negR || d.w > negR)
        return 1;
    return result;
}

// FUNCTION: 0x001b0c00
int ClipTriangleToBox(const CVec4 *tri, CVec4 *out, const CAabb *box)
{
    CVec4 tmp[15];
    int n = ClipPolyAxis(out, tri, 3, 0, box->b.x, box->a.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->b.z, box->a.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->b.y, box->a.y);
    if (n < 3)
        return 0;
    return n;
}

// FUNCTION: 0x001b0ea0 (NONMATCHING the original keeps this=ECX with box on the stack but spills this to a slot and homes this/box in EDI/ESI (push ecx/esi/edi, no frame); ours gets an EBP frame with `and esp,-16` and the corners in other xmm registers; tried: plain expressions, locals then stores, return-by-value, constructor (custom convention), forceinline helper, Vec4Add helper, volatile out pointer, CONV_STACK(box), PIN_METHOD)
void CBoxCorners::Build(const CBoxBasis *box)
{
    __m128 c0 = box->origin.v;
    __m128 c1 = _mm_add_ps(box->edge[2].v, c0);
    __m128 c2 = _mm_add_ps(box->edge[0].v, c1);
    __m128 c3 = _mm_add_ps(box->edge[0].v, c0);
    corner[0].v = c0;
    corner[1].v = c1;
    corner[2].v = c2;
    corner[3].v = c3;
    __m128 e1 = box->edge[1].v;
    corner[4].v = _mm_add_ps(c0, e1);
    corner[5].v = _mm_add_ps(c1, e1);
    corner[6].v = _mm_add_ps(c2, e1);
    corner[7].v = _mm_add_ps(c3, e1);
}

// FUNCTION: 0x001b0f00
CVec4 __stdcall DequantVertex(int index, const SQuantMesh *mesh)
{
    CONV_STACK(mesh);
    CVec4 origin;
    origin.x = (float)mesh->m_origin[0];
    origin.y = (float)mesh->m_origin[1];
    origin.z = (float)mesh->m_origin[2];
    CVec4 shift = origin * 500.0f;
    const unsigned short *p = mesh->m_verts + index * 3;
    CVec4 v;
    v.x = (float)p[0];
    v.y = (float)p[1];
    v.z = (float)p[2];
    float range = 65536.0f;
    v.v = _mm_div_ps(v.v, _mm_load1_ps(&range));
    v = v * 1000.0f;
    CVec4 r;
    r.v = _mm_add_ps(v.v, shift.v);
    return r;
}

// The game calls the out-of-line Normalise (0x11640).
#pragma inline_depth(0)
// FUNCTION: 0x001b0fe0
CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
    // inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining: written out here
    __m128 u = _mm_sub_ps(b->v, a->v);
    __m128 w = _mm_sub_ps(c->v, a->v);
    __m128 u1 = _mm_shuffle_ps(u, u, 0xC9);
    __m128 w1 = _mm_shuffle_ps(w, w, 0xD2);
    __m128 u2 = _mm_shuffle_ps(u1, u1, 0xC9);
    __m128 w2 = _mm_shuffle_ps(w1, w1, 0xD2);
    CVec4 n;
    n.v = _mm_sub_ps(_mm_mul_ps(u1, w1), _mm_mul_ps(u2, w2));
    n.Normalise();
    return n;
}
#pragma inline_depth()

#if defined(_M_IX86)
// FUNCTION: 0x001b23f0
// Frustum (four plane rows at +0x20..+0x50, and a 4x4 at +0x00 used to re-derive the planes for a
// second pass) against eight corners. Hand-written SSE assembly in the original (not LTCG).
// Returns 0 when fully outside, 1 when partly inside, 2 when fully inside.
// HAND-ASM: `mov ebx,0` / `mov edx,0` / `mov eax,0` (the compiler emits xor), an EBP frame with no
// locals, CH/CL byte loop counters, `cmp eax,0xf; cmovne ebx,ecx` (VC 7.1 never emits cmov) and
// `cmp bl,0; cmovne` at 0x1B23F0. Kept as naked asm on x86.
__declspec(naked) int FrustumTest(void *frustum, const void *corners)
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov ebx, 0
        mov ch, 2
        mov esi, [ebp+8]
        movaps xmm4, [esi+0x20]
        movaps xmm5, [esi+0x30]
        movaps xmm6, [esi+0x40]
        movaps xmm7, [esi+0x50]
    pass:
        mov edx, 0
        mov edi, [ebp+0xc]
        mov cl, 8
    corner:
        movaps xmm0, [edi]
        movaps xmm1, xmm0
        shufps xmm1, xmm1, 0
        mulps xmm1, xmm4
        movaps xmm2, xmm0
        shufps xmm2, xmm2, 0x55
        mulps xmm2, xmm5
        movaps xmm3, xmm0
        shufps xmm3, xmm3, 0xaa
        mulps xmm3, xmm6
        addps xmm1, xmm2
        addps xmm1, xmm3
        subps xmm1, xmm7
        movmskps eax, xmm1
        cmp eax, 0xf
        cmovne ebx, ecx
        or edx, eax
        add edi, 0x10
        dec cl
        jne corner
        mov eax, 0
        cmp edx, 0xf
        jne done
        dec ch
        je inside
        movaps xmm0, [esi]
        movaps xmm1, [esi+0x10]
        movaps xmm4, xmm0
        shufps xmm4, xmm1, 0
        movaps xmm5, xmm0
        shufps xmm5, xmm1, 0x55
        movaps xmm6, xmm0
        shufps xmm6, xmm1, 0xaa
        movaps xmm7, xmm0
        shufps xmm7, xmm1, 0xff
        jmp pass
    inside:
        mov eax, 2
        mov ecx, 1
        cmp bl, 0
        cmovne eax, ecx
    done:
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
#else
// Portable version for non-x86 builds (not matched): same tests in scalar C. A movmskps sign bit
// is taken as `< 0.0f` (the asm also counts -0.0 and negative NaNs).
int FrustumTest(void *frustum, const void *corners)
{
    const float *f = (const float *)frustum;
    const float (*c)[4] = (const float (*)[4])corners;
    float px[4], py[4], pz[4], pw[4];
    for (int k = 0; k < 4; k++) {
        px[k] = f[8 + k];
        py[k] = f[12 + k];
        pz[k] = f[16 + k];
        pw[k] = f[20 + k];
    }
    int partial = 0;
    for (int pass = 0; pass < 2; pass++) {
        int any = 0;
        for (int i = 0; i < 8; i++) {
            int mask = 0;
            for (int k = 0; k < 4; k++)
                if (c[i][0] * px[k] + c[i][1] * py[k] + c[i][2] * pz[k] - pw[k] < 0.0f)
                    mask |= 1 << k;
            if (mask != 0xF)
                partial = 1;
            any |= mask;
        }
        if (any != 0xF)
            return 0;
        // second pass: lanes 0-1 from row 0 of the 4x4, lanes 2-3 from row 1 (shufps xmm0,xmm1,..)
        for (int k = 0; k < 4; k++) {
            const float *r = f + (k < 2 ? 0 : 4);
            px[k] = r[0];
            py[k] = r[1];
            pz[k] = r[2];
            pw[k] = r[3];
        }
    }
    return partial ? 1 : 2;
}
#endif

// FUNCTION: 0x001b0650 (NONMATCHING with the declared (outer, inner) order LTCG puts outer in ECX and inner in EAX (the original: outer=EAX); declaring (inner, outer) fixes the registers and leaves only the sum's operand order (original loads [ecx+0xc] then adds [eax+0xc]); tried: first-use outerW local, swapped decl, sum operand orders, !(d>x) compare forms, subtract-in-block)
int SphereClassify(const CVec4 &outer, const CVec4 &inner)
{
    CVec4 d = Vec4Sub(inner, outer);
    float distSq = LengthSq(d);
    float sum = inner.w + outer.w;
    if (distSq > sum * sum)
        return 0;
    float diff = outer.w - inner.w;
    if (diff < 0.0f || !(diff * diff > distSq))
        return 1;
    return 2;
}

#pragma inline_depth(0)                 // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001b2a90
int ClipPolyToPlanes(CVec4 *dst, const CVec4 *src, int n, const CPlaneList *list, CVec4 *outSum)
{
    __declspec(align(16)) char localStorage[32 * sizeof(CVec4)];   // no constructors run
    CVec4 *local = (CVec4 *)localStorage;
    CVec4 *buf[2];
    if (list->count & 1) {
        buf[0] = local;
        buf[1] = dst;
    } else {
        buf[0] = dst;
        buf[1] = local;
    }
    int cnt = ClipPolyPlane(list->planes, n, src, buf[1]);
    if (cnt < 3)
        return 0;
    CVec4 acc;
    acc.v = list->planes[0].v;
    int cur = 1;
    for (int i = 1; i < list->count; i++) {
        cnt = ClipPolyPlane(&list->planes[i], cnt, buf[cur], buf[1 - cur]);
        if (cnt < 3)
            return 0;
        acc.v = _mm_add_ps(acc.v, list->planes[i].v);
        cur = 1 - cur;
    }
    if (outSum) {
        acc.Normalise();
        outSum->v = acc.v;
    }
    return cnt;
}
#pragma inline_depth()

// FUNCTION: 0x001b0500 (NONMATCHING only the xmm numbering: the original holds seg->to in XMM3 and seg->from in XMM4, mine the reverse; all compare/branch forms match; tried: !(t>=0)/!(t<=1) forms, if-blocks vs ternary, copy-construct locals (worse), local decl order, to/from load order)
// Segment against sphere (xyz = centre, w = radius): 0 = misses, 1 = crosses, 2 = both ends inside.
// sphere=EAX, segment=ECX (declared segment first).
int SegmentHitsSphere(const CMoveSegment *seg, const CVec4 *sphere)
{
    CVec4 c, from, to;
    c.v = sphere->v;
    float r2 = sphere->w;
    to.v = seg->to.v;
    from.v = seg->from.v;
    float dTo = LengthSq(Vec4Sub(c, to));
    CVec4 cf = Vec4Sub(c, from);
    r2 *= r2;
    float dFrom = LengthSq(cf);
    if (dTo <= r2) {
        if (dFrom <= r2)
            return 2;
        return 1;
    }
    if (dFrom <= r2)
        return 1;
    CVec4 dir = Vec4Sub(to, from);
    float t = cf.Dot(dir) / LengthSq(dir);
    if (!(t >= 0.0f) || !(t <= 1.0f))
        return 0;
    CVec4 p = Vec4Sub(Vec4Add(from, dir * t), c);
    if (p.Dot(p) <= r2)
        return 1;
    return 0;
}
