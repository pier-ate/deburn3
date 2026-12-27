// Builds the planes of a camera's view frustum.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "cg1/frustum.h"
#include "core/conv.h"
#include "core/normaliseone.h"

// Unit normal of the plane spanned by two edges.
static __forceinline CVec4 SideNormal(const CVec4 &a, const CVec4 &b)
{
    CVec4 n = Vec4Cross(a, b);
    __m128 sq = _mm_mul_ps(n.v, n.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    CVec4 t;
    t.v = _mm_add_ss(len, zwxy);
    t.v = _mm_sqrt_ss(t.v);
    __m128 inv = _mm_div_ss(NormaliseOne(), t.v);
    n.v = _mm_mul_ps(n.v, _mm_shuffle_ps(inv, inv, 0));
    return n;
}

// Stores one side plane. x, y and z must each be read through a new CVec4, w directly, and the side must be a template
// parameter.
template <int I> static __forceinline void StoreSide(CFrustumPlanes *out, const CVec4 &pl)
{
    out->m_nx[I] = CVec4(pl.v).x;
    out->m_ny[I] = CVec4(pl.v).y;
    out->m_nz[I] = CVec4(pl.v).z;
    out->m_d[I] = pl.w;
}

// FUNCTION: 0x001af280
// The eight frustum corners are the view window's corners pushed out to the near and far
// distances along the camera's at axis; the side planes go through a near and a far corner.
// `window` holds the half extents of the view window at unit distance (tan(fov/2), and that over the aspect ratio),
// `offset` the window's shift off the view axis (zero at every call).
void BuildFrustumPlanes(CFrustumPlanes *out, const CMatrix &cam, const CVec2 &window,
                        const CVec2 &offset, float nearDist, float farDist)
{
    CVec4 corners[8];
    CVec4 sx = cam.row[0] * -offset.x;
    CVec4 sy = cam.row[1] * offset.y;
    CVec4 shift;
    shift.v = _mm_add_ps(sx.v, sy.v);
    CVec4 dx = cam.row[0] * window.x;
    CVec4 dy = cam.row[1] * window.y;
    corners[0].v = _mm_add_ps(_mm_add_ps(cam.row[2].v, dx.v), dy.v);
    dx *= 2.0f;
    corners[1].v = _mm_sub_ps(corners[0].v, dx.v);
    dy *= 2.0f;
    corners[2].v = _mm_sub_ps(corners[1].v, dy.v);
    corners[3].v = _mm_add_ps(corners[2].v, dx.v);

    for (int i = 0; i < 4; i++) {
        CVec4 dir;
        dir.v = _mm_sub_ps(corners[i].v, shift.v);
        corners[i] = Vec4Add(Vec4Add(shift, cam.row[3]), dir * nearDist);
        corners[i + 4] = Vec4Add(Vec4Add(shift, cam.row[3]), dir * farDist);
    }

    CVec4 p;
    const CVec4 &at = cam.row[2];
    p.x = at.x;
    p.y = at.y;
    p.z = at.z;
    p.w = corners[4].Dot(cam.row[2]);
    out->m_far = *(const SPlane *)&p;

    CVec4 n = -cam.row[2];
    p.x = n.x;
    p.y = n.y;
    p.z = n.z;
    p.w = corners[0].Dot(-cam.row[2]);
    out->m_near = *(const SPlane *)&p;

    // each side: the two edges at a far corner, their unit normal, and the distance of the near corner
    {
        CVec4 a = Vec4Sub(corners[1], corners[5]);
        CVec4 b = Vec4Sub(corners[6], corners[5]);
        n = SideNormal(a, b);
        p.x = n.x;
        p.y = n.y;
        p.z = n.z;
        p.w = corners[1].Dot(n);
        StoreSide<0>(out, p);
    }
    {
        CVec4 a = Vec4Sub(corners[4], corners[5]);
        CVec4 b = Vec4Sub(corners[1], corners[5]);
        n = SideNormal(a, b);
        p.x = n.x;
        p.y = n.y;
        p.z = n.z;
        p.w = corners[1].Dot(n);
        StoreSide<1>(out, p);
    }
    {
        CVec4 a = Vec4Sub(corners[3], corners[7]);
        CVec4 b = Vec4Sub(corners[4], corners[7]);
        n = SideNormal(a, b);
        p.x = n.x;
        p.y = n.y;
        p.z = n.z;
        p.w = corners[3].Dot(n);
        StoreSide<2>(out, p);
    }
    {
        CVec4 a = Vec4Sub(corners[6], corners[7]);
        CVec4 b = Vec4Sub(corners[3], corners[7]);
        n = SideNormal(a, b);
        p.x = n.x;
        p.y = n.y;
        p.z = n.z;
        p.w = corners[3].Dot(n);
        StoreSide<3>(out, p);
    }
}
