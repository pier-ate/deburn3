// esc541 (esc510 recipe): the real TriangleSphereTest 0x1B1050 and TriangleNormal 0x1B0FE0 bodies, copied verbatim
// from src/cg1/math/intersection.cpp (both MATCH there), replacing the register-shaped stand-in in
// rigidbody.standins.cpp: the callers' set-up (b=ECX, a=EDX, sphere=EDI) comes from the real body.
#include "core/conv.h"
#include "core/vec4.h"
#include "cg1/intersection.h"

// The game calls the out-of-line Normalise (0x11640).
#pragma inline_depth(0)
// 0x1B0FE0
extern inline __declspec(noinline) CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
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

// 0x1B1050
bool TriangleSphereTest(const CVec4 *sphere, const CVec4 *c, const CVec4 *b, const CVec4 *a, CVec4 *out)
{
    CONV_STACK(c);
    // h4e: no pin on `out` (it made 0x1073E0's `n` escape; out stays on the stack without it)
    CVec4 p, q, r;
    p.v = _mm_sub_ps(c->v, sphere->v);
    q.v = _mm_sub_ps(b->v, sphere->v);
    r.v = _mm_sub_ps(a->v, sphere->v);
    CVec4 n;
    n = TriangleNormal(c, b, a);
    float rr = sphere->w * sphere->w;
    out->v = n.v;
    float d = p.Dot(n);
    if (d * d > rr)
        return false;
    float aa = LengthSq(p);
    if (aa <= rr)
        return true;
    float bb = LengthSq(q);
    if (bb <= rr)
        return true;
    float cc = LengthSq(r);
    if (cc <= rr)
        return true;
    float ab = p.Dot(q);
    float bc = q.Dot(r);
    float ac = r.Dot(p);
    if (aa <= bb) {
        if (cc <= aa) {
            if (ac > cc && bc > cc)
                return false;
        } else {
            if (ab > aa && ac > aa)
                return false;
        }
    } else {
        if (bb <= cc) {
            if (ab > bb && bc > bb)
                return false;
        } else {
            if (ac > cc && bc > cc)
                return false;
        }
    }
    CVec4 x, y, z, z2, z3;
    x.x = aa; x.y = bb; x.z = cc;
    y.x = bb; y.y = cc; y.z = aa;
    z.x = ab; z.y = bc; z.z = ac;
    z2.x = bc; z2.y = ac; z2.z = ab;
    z3.x = ac; z3.y = ab; z3.z = bc;
    CVec4 dd = Vec4Sub(x, z);
    CVec4 ee = Vec4Sub(y, z);
    CVec4 qq = Vec4Sub(x * y, z * z);
    CVec4 tt = Vec4Add(z3 * ee, z2 * dd);
    CVec4 lim = Vec4Add(dd * rr, ee * rr);
    if (qq.x > lim.x && tt.x >= qq.x)
        return false;
    if (qq.y > lim.y && tt.y >= qq.y)
        return false;
    if (qq.z > lim.z && tt.z >= qq.z)
        return false;
    return true;
}
