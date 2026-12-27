// The impulse between two bodies at a contact (0x10F8D0).
// Part of surfaces.cpp until q22x (row 370 of config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/constvector.h"
#define kYAxis kUpAxis                                                  // a name of its own: app_r006.cpp's kYAxis is a public name too
extern const CConstVector kYAxis;                                       // 0x0040A8C0 g_vecUp: see the end of the file
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"

// The file's own constant (row 370 of config/xcu/header_profiles.csv); the rows 365, 366, 375 and 378 have it too.
const float krBodyGravity = -20.0f;                                     // no reader found
inline float UnplacedConstants370(float r) { return r * krBodyGravity; }
#include <math.h>
#include "core/conv.h"
#include "core/vec4.h"
#include <string.h>
#include "core/defs.h"
#include "core/vec2.h"
#include "traffic/carview.h"
#include "game/raceobj.h"               // not used here: without it (or gamemodes/modec.h) two equal blocks of surfaces.cpp's 0x112E70 change places
#include "physics/impactbody.h"

// I^-1 (r x n) for one body.
static __forceinline CVec4 ImpactSpin(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 rxn = Vec4Cross(r, n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(b->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(b->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(b->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    return w;
}

// (I^-1 (r x n)) x r for one body.
static __forceinline CVec4 ImpactAngular(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 w = ImpactSpin(b, r, n);
    return Vec4Cross(w, r);
}

// f38o, Func_10F8D0 (22 holds, 10 variants): `sum.v = _mm_add_ps(ca.v, cb.v)`, ca accumulated in place, `sum = ca`
// then the add, cb as an __m128 added second: 23 each; cb copied through a second named local 22; cb assigned after
// its declaration or as an __m128 added first 41; cb before the wa1 / ra1 shuffles 79, before ImpactSpin 124; the
// mass order a-then-b 22 (register rows only).
// h5v (22 holds; a climb over the statement orders and 14 forms): the two crosses and the sum through reference-returning
// assignment helpers 22-41. 0x10A490 ends in the same instructions and misses the same two movaps copies.
// h8v (22 -> MATCH): `CVec4 ca, cb;` declared together, cb assigned from ImpactAngular, ca computed after it, the sum from
// Vec4Add(ca, cb) (the game's two movaps copies, 2); the denominator built by three statements, b's 1 / mass first (0).
// The notes above and below are the history before that.
// FUNCTION: 0x0010f8d0 Func_10F8D0 (h8v MATCH; w21a: the twins 0x1220F0/0x106720 are the one-body form of ImpactSpin/ImpactAngular already used here and say nothing about the ca/cb sum; re-measured: ImpactSpin x2 + Vec4Cross(wb, rb) + Vec4Cross(wa, ra) + Vec4Add(ca, cb) 86 (ra1 shuffle late), explicit wa1/ra1 + Vec4Add(ca, cb) 57, `CVec4 sum = ImpactAngular(..); sum = Vec4Add(sum, ca)` 41, current form 22; also the mass divides: game divides a (ECX) first, ours b first (register rows only); esc585: still 22, the only rows are the two crosses' schedule
// (the game finishes cb's subps and copies it to XMM3 before ca's products; ours interleaves them); the natural
// forms are far worse: two ImpactAngular calls + Vec4Add(ca, cb) 111, Vec4Add of the two calls 126, ImpactSpin +
// cb + Vec4Cross(wa, ra) 86; ca's subps folded into the add with cb (`_mm_add_ps(ca, cb.v)`, also as a named
// __m128) 23; convention (ECX/EAX + 6 stack, ret 0x18) and the two-body formula match 0x106720's shape; the schedule differs: the game keeps n in xmm1 throughout, loads every pointer through EDX (ours uses ESI, frame 0x2c vs 0x20) and shares one shuffled-n between both cross products; tried: n copy local, both crosses first, helper args inline; esc304 (score 22): the game finishes cb's subps before ca's muls and adds `ca + cb` (movaps xmm0,ca; addps xmm0,cb), but Vec4Add(ca, cb) scores 57; cb after wa2, cb first (45 lines), p1 product local, ra2 before wa2, 1/a + 1/b mass order: all the same 16 lines)
// Two-body version of 0x106720: the impulse along n between bodies a (ECX) and b (EAX) at the contact
// points pa/pb for the closing velocity vel. Writes n * -|j| to out and returns j.
float __stdcall Func_10F8D0(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out)
{
    CONV_STACK(n);
    float vn = n->Dot(*vel);
    CVec4 ra = Vec4Sub(*pa, a->m_matrix->row[3]);
    CVec4 rb = Vec4Sub(*pb, b->m_matrix->row[3]);
    CVec4 ca, cb;
    CVec4 wa = ImpactSpin(a, ra, *n);
    __m128 wa1 = _mm_shuffle_ps(wa.v, wa.v, 0xC9);
    __m128 wa2 = _mm_shuffle_ps(wa1, wa1, 0xC9);
    __m128 ra1 = _mm_shuffle_ps(ra.v, ra.v, 0xD2);
    __m128 ra2 = _mm_shuffle_ps(ra1, ra1, 0xD2);
    cb = ImpactAngular(b, rb, *n);
    ca.v = _mm_sub_ps(_mm_mul_ps(wa1, ra1), _mm_mul_ps(wa2, ra2));
    CVec4 sum = Vec4Add(ca, cb);
    float num = (e + 1.0f) * vn;
    float denom = 1.0f / b->m_mass;
    denom += 1.0f / a->m_mass;
    denom += sum.Dot(*n);
    float j = (0.0f - num) / denom;
    float mag = 0.0f - fabsf(j);
    out->v = _mm_mul_ps(n->v, _mm_load1_ps(&mag));
    return j;
}

// (dp1) g_vecUp is kYAxis of worldaxes.h in this file: the row has the header's three vectors (0x40A8B0-0x40A8DF) and nothing behind them. The ai files, the
// effects and the traffic, all of them later in the link order, read this copy; an inline function of a header would do that (see app/app_r006.cpp).
#pragma comment(linker, "/alternatename:?g_vecUp@@3UCVec4F@@A=?kUpAxis@@3UCConstVector@@B")
