// The planes of a camera's view frustum in the order the culling tests want them (not movie code).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "cg1/viewfrustum.h"
#include "core/conv.h"

static inline float Lane(__m128 v, int i)
{
    return v.m128_f32[i];
}

// The normal of a plane.
struct SPlaneNormal
{
    float x, y, z;
};

// The three components go through a struct of their own: the game loads all three before the first store.
static __forceinline void LoadPlane(CVec4 &out, const SCameraPlane &p)
{
    SPlaneNormal n;
    n.x = p.x;
    n.y = p.y;
    n.z = p.z;
    out.x = n.x;
    out.y = n.y;
    out.z = n.z;
    out.w = p.d;
}

// One side plane transposed into lane i of the four registers. The game unrolls the
// four sides and reuses the far/near temporary for each (one slot, the lane copy in a second).
static __forceinline void StoreSidePlane(CFrustumPlanes *out, CVec4 &l, const SCameraPlane &p, int i)
{
    LoadPlane(l, p);
    out->m_nx[i] = Lane(l.v, 0);
    out->m_ny[i] = Lane(l.v, 1);
    out->m_nz[i] = Lane(l.v, 2);
    float &dist = out->m_d[i];
    dist = l.w;
}

// FUNCTION: 0x001c8f70
void CCameraPlanes::GetFrustumPlanes(CFrustumPlanes *out) const
{
    CVec4 c;
    LoadPlane(c, m_far);
    out->m_far = *(const SPlane *)&c;

    LoadPlane(c, m_near);
    out->m_near = *(const SPlane *)&c;

    StoreSidePlane(out, c, m_sides[0], 0);
    StoreSidePlane(out, c, m_sides[1], 1);
    // ONLY-MATCHING: StoreSidePlane(out, c, m_sides[2], 2) written out, with two block borders that keep its stores in order
    LoadPlane(c, m_sides[2]);
    out->m_nx[2] = Lane(c.v, 0);
    BLOCK_BORDER(green)
    out->m_ny[2] = Lane(c.v, 1);
    out->m_nz[2] = Lane(c.v, 2);
    {
        float &dist = out->m_d[2];
        dist = c.w;
    }
    BLOCK_BORDER(light3)
    StoreSidePlane(out, c, m_sides[3], 3);
}
