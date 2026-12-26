// View-frustum plane builder, config/tu_split.csv tu 520.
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
    __m128 inv = _mm_div_ss(NormaliseOne(), t.v);       // q27x
    n.v = _mm_mul_ps(n.v, _mm_shuffle_ps(inv, inv, 0));
    return n;
}

// w59b: the game re-spills the plane through CVec4's __m128 constructor before each of the x/y/z lane reads
// (`movaps [esp+0x10],xmm0; movss xmm3,[esp+0x10]` three times) and stores w straight from the dot register.
// m34x: the side is a compile-time index. With `int i` as a parameter VC takes two stores of different member arrays for possible
// aliases, which gives side 2's distance three successors too many in the scheduler (it then goes before the x lane's spill).
template <int I> static __forceinline void StoreSide(CFrustumPlanes *out, const CVec4 &pl)
{
    out->m_nx[I] = CVec4(pl.v).x;
    out->m_ny[I] = CVec4(pl.v).y;
    out->m_nz[I] = CVec4(pl.v).z;
    out->m_d[I] = pl.w;
}

// FUNCTION: 0x001af280  (MATCH m34x 6 -> 0, plain C++: constant side indices in StoreSide. Older notes: m16v unchanged, 19 forms: side 2 through another column base per side, or in another order: 6-23. m9v unchanged, 8 forms: side 2's distance stored between the x load and its store, through a local, a column or equal arms: 11-235. m6v unchanged, 12 forms: a block border, volatile stores and equal arms in side 2: 6-32. m5v 8 -> 6: side 2 through StoreSideColumn; its +0x58 store now sits next to the
// +0x28 store, one row off (54 builds: the four stores in other orders, through a named column / a second `out`, lane locals
// 6-251). h9a 225 -> 8: the camera point (shift + row 3) written inside the corner loop, where the compiler hoists it itself (60 -> 8), one function-scope `n` for the near plane's normal and the four side normals (76 -> 60), p filled in this function and the edges in named locals (225 -> 76); left: one store, side 2's distance +0x58, one place later in the game; w59b 396 -> 225 (428 insns game, ours 435): (1) `corners[0].Dot(-cam.row[2])` negates cam.row[2] at the dot too (the game's operator- asm runs twice, the second spill sits at [esp+0x10] right before the corners[0] dot; a shared `back` for both was 396 -> 310); (2) `const CVec4 &at = cam.row[2]` read for p.x/p.y/p.z only (the game reads the row through one EDX pointer for all three lanes, and ours then needs no EDI: 310 -> 225; `at` for the dots or the -at negation or the corners[0] add: 249-323, worse); (3) the side planes go through StoreSide: x/y/z through `CVec4(pl.v).x` (the game re-spills the plane through the __m128 constructor before each lane read), w from pl.w; all four planes 226 / 435 insns, only the first plane 225 / 426; left: ours builds the plane in SidePlane's p at [esp+0x10] and shares the slot with the constructor temp (self-copy `movaps [esp+0x10],xmm0` + a w reload from [esp+0x1c]), the game keeps p at [esp+0x20], forwards w from the dot register (`movss [eax+0x54],xmm1`); the game copies dx into XMM2 after its product where ours does not (dx/dy forms, `dx = dx * 2.0f`: identical); the shift add `addps xmm4,xmm3` sits before the window.y splat in the game (moving the statement between dx and dy: 296); sub esp 0xCC vs 0xC8 and the window pointer push order; w49k 411 -> 396: the shift is built as two named products (`CVec4 sx = cam.row[0] * -offset.x; CVec4 sy = cam.row[1] * offset.y;` then the add: the game negates offset.x before loading offset.y; a one-expression add with the operands in either order, or float locals nx/oy, scored 411/402/411); w19b 550 -> 411:SidePlane returned `p` through the CVec4 copy (four integer moves + movss lane reads); the game builds p by lanes and copies it with one movaps (`return CVec4(p.v)`), which also moved all four side-plane blocks into line (-139); left: the game re-spills the returned plane before each of the x/y/z lane stores (`movaps [esp+0x10],xmm0; movss xmm3,[esp+0x10]` three times, w stored straight from the dot register; ours keeps one copy and reloads the lanes), the game negates offset.x before loading offset.y (xorps/subss first, frame 0xCC vs 0xC8), push esi/edi placement; tried: `p.v = SidePlane(..).v` at the call sites (same code); esc677 554 -> 550: the ROLES below are fixed (the body used the 3rd param for the shift and the 4th for the corners; the other way round the EDX vector is the shift as in the game, and caller 0x166DA0 MATCHes); left: frame 0xCC vs 0xC8, the game negates offset.x before loading offset.y and loads the stack vector's pointer (ESI) after the first two multiplies; tried: `0.0f - offset.x`, nx/wy float locals (550 each). History: esc460 584 -> 554: the at-row reference local dropped (cam.row[2] read directly). Left: the register-set convention agrees but the ROLES differ: ours puts `skew` (4th) in EDX and `window` on the stack, the game window=EDX / skew=[ebp+0xc] (callers 0x3FC28/0x400CC/0x166311 agree with the game, so the declaration order is right); every block is shifted by that. The old CONV_STACK(offset) pinned nothing: on a reference param `&x` is the referent's address; CONV_STACK_ASM(skew) (asm name: `offset` is an asm keyword) sends BOTH vectors to the stack (592); tried: -window.x / window.y scalar locals (584), eye computed before the corners (577), 0.0f - x local (554). Suspect R3c (tied params: the last-declared gets the register); the game's window must outweigh skew by a use we do not have)
// The eight frustum corners are the view window's corners pushed out to the near and far
// distances along the camera's at axis; the side planes go through a near and a far corner.
// esc677: `window` (the half extents of the view window at unit distance: tan(fov/2) and that over the aspect
// ratio) is the stack vector and `offset` (the window's shift off the view axis, zero at every call site) the
// EDX one: of the two tied reference params the last-declared gets the register (R3c). The body had the two
// roles the other way round, which put the 4th param in EDX but with the 3rd param's job.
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
