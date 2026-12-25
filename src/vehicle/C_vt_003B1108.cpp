// Vehicle object C_vt_003B1108 (config/tu_split.csv tu 371, 0x106630-0x10A9D0).
#include <string.h>
#include <stddef.h>
#include "core/defs.h"
#include "vehicle/vtcar.h"
#include "core/rdataconst.h"            // g_k3A69C4
#include "vehicle/playercar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "render/water.h"
#include "core/maths.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "assets/hull.h"
#include "core/random.h"
#include "gamemodes/modes007.h"
#include "cg1/math_001.h"
#include "vehicle/carentity.h"
#include "game/raceobj.h"               // g_race.crashSetup2P

extern char g_contactLock;              // 0x00478A30

extern CVec4 g_vecZero4A3830;           // 0x004A3830 (zero vector)

#include "core/rdataconst.h"            // g_k3B168C[] (0x003B168C, 1.0f, pool)

// 0x0040A8A0: the .data gravity vector (0, -20, 0, 0), read by 0x109560, 0x109EA0 (playercarrumble.cpp) and
// 0x126520 (traffic, which names the same address kPartGravity). Owned here: 0x109560/0x109EA0 lie in this TU's
// range (tu_split.csv row 371). Initialised from a static __m128 so it stays static .data (the original has no
// .CRT$XCU entry for it; `= _mm_setr_ps(..)` would make a dynamic initialiser, esc487).
static const __m128 kGravity4Init = { 0.0f, -20.0f, 0.0f, 0.0f };
CVec4 g_gravity4 = kGravity4Init;       // 0x0040A8A0

// FUNCTION: 0x00106d00 ?Func_106D00@CVtCar@@
// Per-frame physics step for a car: applies quadratic drag to the force accumulator, damps or
// zeroes the velocity when slow/sliding, applies the vehicle update, and when m_2BA == 1 shifts the
// matrix translation by the transformed offset.
void CVtCar::Func_106D00(float dt)
{
    if (Flag4D0()) {
        Flag4D0() = false;
        return;
    }
    if (m_section == -1)
        return;
    float speed = m_BC;
    float drag = speed * speed * -1.0f;
    m_F0 += m_C0 * drag;
    if (m_2BA != 0) {
        m_E0 *= 0.98f;
    } else if (m_212) {
        float sideSpeed = Abs(m_matrix->row[0].Dot(m_170));
        if (speed < g_k3A69C4 && sideSpeed < g_k3A69C4)
            m_E0 = g_vecZero4A3830;
        if (m_212 && sideSpeed < g_k3A69C4) {
            Func_106630((CPlayerCar *)this);
            CVec4 upComponent;
            upComponent = m_matrix->row[1] * m_matrix->row[1].Dot(m_E0);
            m_E0 -= upComponent;
        }
    }
    ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109560(dt);   // the base's slot 0 (esc681)
    if (m_2BA == 1) {
        CVec4 offset;
        offset = TransformDirection(*m_matrix, m_260);
        m_matrix->row[3] -= offset;
        m_70 = *m_matrix;
        NormaliseLook(&m_70);
    }
    m_2B4 += dt;
}

// FUNCTION: 0x00106ef0
void CVtCar::ResetTarget()
{
    m_2B0 = 0;
    m_2BA = 3;
    m_2B4 = 0.0f;
    m_2BB = 0;
}

// FUNCTION: 0x00109ce0
bool CollectSurfaceCallback(CMeshItem *item, CVtCar *car)
{
    // The game's `movzx eax,[..+4]; and eax,0xff; cmp eax,K` (M38): a volatile byte read masked as an int.
    unsigned int t = *(MATCH_VOLATILE unsigned char *)&item->surface->type;
    t &= 0xFF;
    if (t == 0x22 || t == 0x23 || t == 0x24 || t == 0x20)
        return true;
    return AddContactTri(item, car);
}

// Builds the probe point (matrix position, w = radius) and opens the contact lock. esc83: the matrix
// arrives as an argument (`mov eax,[edi+0x204]` early, then `lea esi,[eax+0x30]`); written inline in the
// caller the load is folded into `mov esi,[..]; add esi,0x30` next to its first use.
static __forceinline void BeginSurfaceProbe(CVec4 *p, const CMatrix *mat, float w)
{
    const CVec4 *pos = &mat->row[3];
    p->w = w;
    p->x = pos->x;
    p->y = pos->y;
    float z = pos->z;
    g_contactLock = 0;
    p->z = z;
}

// FUNCTION: 0x00109d20 ?CollectSurfaces@CVtCar@@
void CVtCar::CollectSurfaces()
{
    m_contacts->count = 0;
    CMatrix *mat = m_matrix;
    char stream = m_stream;
    CVec4 p;
    BeginSurfaceProbe(&p, mat, m_1CC);
    const CVec4 *pos = &mat->row[3];
    m_section = WorldSectionAt(&g_worldStreams[stream], pos);
    if (m_section == -1 && m_control != 1 && (void *)g_session == (void *)&g_game.crashSetup2P) {
        stream = 1 - stream;
        m_stream = stream;
        m_section = WorldSectionAt(&g_worldStreams[stream], pos);
    }
    // WalkB's 2nd and 3rd parameters are (position, callback) in the game (named fn, a in worldstream.h).
    if (m_section >= 0)
        g_worldStreams[m_stream].WalkB(m_section, &p, (void *)CollectSurfaceCallback, this);
}

// FUNCTION: 0x00107940
void CVtCar::SetFlagAndReset()
{
    Flag4D0() = true;
    Reset();
}

// FUNCTION: 0x00109e10
void CVtCar::Arm(char value, int)
{
    if (!m_armed) {
        m_armValue = value;
        m_armed = true;
        m_20E = false;
    }
}

// FUNCTION: 0x00109e40
// (ddc: matches in this harness. History, best score 28: game puts mov edi,esi right after lea and the 0xff store between the rep-stos setup and rep stos; tried: ~20 orders of the byte stores/memset/vector stores, pointer local, sub-struct inline Reset, zero loop, zero local, memset helper; suspect: scheduler/LTCG context, not source order; best score 28)
void CVtCar::Reset()
{
    m_armed = false;
    m_20E = false;
    m_armValue = -1;
    memset(&m_160, 0, 0x60);
    m_160.v = _mm_setzero_ps();
    m_170.v = _mm_setzero_ps();
    m_190 = 0;
    m_194 = 0.0f;
    m_198 = 0;
    m_150.v = _mm_setzero_ps();
}

// FUNCTION: 0x0010a440
void SetCarMatrix(CVtCar *car, const CMatrix *m)
{
    *car->m_matrix = *m;
    car->m_70 = *m;
    NormaliseLook(&car->m_70);
}

// FUNCTION: 0x00106630
// car=EAX. match_m25: a `const CVec4 &n = car->m_matrix->row[2]` local was materialised as a pointer that
// took EAX and pushed the car parameter to ECX; with the row written out twice the car stays in EAX.
// The late reload of m_E0 before the subps is the inlined member operator-=.
void Func_106630(CPlayerCar *car)
{
    float d = car->m_matrix->row[2].Dot(car->m_E0);
    car->m_E0 -= car->m_matrix->row[2] * d;
}

// FUNCTION: 0x001066a0
// esc516: `extern inline` (esc514's COMDAT form): callers spill XMM values across it (0x1125A3 / 0x1125B0; 6 of 28
// sites spill). Harness stand-ins are `extern inline __declspec(noinline)` to match.
extern inline CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CVec4 pos = 3 [m_matrix->row];
    CVec4 out;
    CVec4 tmp0;
    tmp0 = Vec4Cross(m_D0, Vec4Sub(*p, pos));
    out.v = _mm_add_ps(tmp0.v, *(const __m128 *)& m_B0);
    return out;
}

// What 0x106720 touches of the body: the world-space inverse inertia rows at +0x40, the mass at
// +0x1F0 and the body matrix pointer at +0x204.
struct CImpulseBody
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1F0 - 0x70];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};

// FUNCTION: 0x00106720
// w14d: `extern inline` (esc514's COMDAT form): the game's caller 0x1073E0 keeps nothing in XMM across the call (it reloads
// `v` from its slot) while with a plain body ours held v in XMM6 across Func_106720 / ApplyForce: 0x1073E0 124 -> 74, 0x109EA0 146 -> 139.
// Collision impulse along normal at `point` for a closing velocity `vel`: out = normal * |-(e + 1) (n.vel) /
// (1/m + n.((I^-1 (r x n)) x r))|, r = point - position (car=EAX, normal=ECX, the rest on the stack, ret 0x10).
extern inline float __stdcall Func_106720(CImpulseBody *car, const CVec4 *normal, const CVec4 *point, const CVec4 *vel, float restitution, CVec4 *out)
{
    __m128 normalV = normal->v;         // normal stays in XMM1 for the final scale
    float closingSpeed = normal->Dot(*vel);
    CVec4 arm = Vec4Sub(*point, car->m_matrix->row[3]);
    CVec4 armCrossN = Vec4Cross(arm, *normal);
    float x = armCrossN.x, y = armCrossN.y, z = armCrossN.z;
    __m128 pz = _mm_mul_ps(car->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(car->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(car->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 angularResponse;
    angularResponse.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    float denom = 1.0f / car->m_mass + Vec4Cross(angularResponse, arm).Dot(*normal);
    float num = (restitution + 1.0f) * closingSpeed;
    float impulse = (0.0f - num) / denom;
    float magnitude = fabsf(impulse);   // the x87 intrinsic (scheduled into), not the asm Abs
    out->v = _mm_mul_ps(normalV, _mm_load1_ps(&magnitude));
    return impulse;
}

// FUNCTION: 0x0010a8e0
bool AddContactTri(CMeshItem *item, CVtCar *car)
{
    if (!g_contactLock) {
        if (car->m_contacts->count < 0x60) {
            CMatrix *t;
            CVtCar *tmp1 = car;
            int n = tmp1->m_contacts->count;
            const CVec4 *src = (const CVec4 *)item;
            t = &(*tmp1->m_contacts).tris[n];
            CVec4 *c0 = t->row;
            t->row[0] = src[2];
            t->row[1] = src[3];
            t->row[2] = src[4];
            t->row[3] = src[1];
            car->m_contacts->ids[n] = *(short *)((char *)item->surface + 4);
            car->m_contacts->count = n + 1;
            return true;
        }
    }
    g_contactLock = 1;
    return false;
}

// FUNCTION: 0x0010a960
void Func_10A960(CPlayerCar *car)
{
    car->m_D0 = CVec4(_mm_setzero_ps());
    car->m_E0 = CVec4(_mm_setzero_ps());
    car->m_B4 = car->m_B0 = 0.0f;
    CPlayerCar *tmp0 = car;
    car->m_B8 = 0.0f;
    CPlayerCar *tmp1 = tmp0;
    tmp1->m_BC = 0.0f;
    car->m_C0 = car->m_matrix->row[2];
    car->ZeroForces();
}

// FUNCTION: 0x00107fd0
bool Func_107FD0(const CVec4 *axis, const CMatrix *a, const CMatrix *b, float *overlap)
{
    float a0, b1, b0, a1;
    Func_107E90(a, axis, &a0, &a1);
    Func_107E90(b, axis, &b0, &b1);
    if (a0 > b1 || b0 > a1)
        return true;
    *overlap = MinF(a1, b1) - MaxF(a0, b0);
    return false;
}

// FUNCTION: 0x00108f90 Mat3Transpose
// esc280: an out-of-line copy of an inline helper (COMDAT) like Mat3Mul: the game's callers re-lea the
// argument after the call (0x109210) although the body keeps EAX; as a plain function LTCG reused EAX.
inline __declspec(noinline)
void Mat3Transpose(CMat3 *m)
{
    CVec4 r0 = m->row[0];
    CVec4 r1 = m->row[1];
    CVec4 r2 = m->row[2];
    m->row[0].y = r1.x;
    m->row[0].z = r2.x;
    m->row[1].x = r0.y;
    m->row[1].z = r2.y;
    m->row[2].x = r0.z;
    m->row[2].y = r1.z;
}

// An oriented box as 0x108080 reads it: the three local axes at +0x20, the centre at +0x50 and
// the half extents at +0x60.
struct COrientedBox
{
    char  pad00[0x20];
    CVec4 m_axis[3];                    // +0x20
    CVec4 m_centre;                     // +0x50
    float m_extent[3];                  // +0x60
};

// FUNCTION: 0x00108080
// Returns the box corner on the far side of point_dir: the centre moved by each half extent against the
// sign of point_dir's component along that axis (box=ECX, return slot=EAX, point_dir on the stack).
CVec4 Func_108080(const COrientedBox *box, const CVec4 *point_dir)
{
    CVec4 axis0, axis1, axis2, corner;
    axis0.v = box->m_axis[0].v;
    axis1.v = box->m_axis[1].v;
    axis2.v = box->m_axis[2].v;
    corner.v = box->m_centre.v;
    float proj0 = point_dir->Dot(axis0);
    float proj1 = point_dir->Dot(axis1);
    float proj2 = point_dir->Dot(axis2);
    if (proj0 < -0.001f)
        corner.v = _mm_add_ps(corner.v, (axis0 * box->m_extent[0]).v);
    else if (proj0 > 0.001f)
        corner.v = _mm_sub_ps(corner.v, (axis0 * box->m_extent[0]).v);
    if (proj1 < -0.001f)
        corner.v = _mm_add_ps(corner.v, (axis1 * box->m_extent[1]).v);
    else if (proj1 > 0.001f)
        corner.v = _mm_sub_ps(corner.v, (axis1 * box->m_extent[1]).v);
    if (proj2 < -0.001f)
        corner.v = _mm_add_ps(corner.v, (axis2 * box->m_extent[2]).v);
    else if (proj2 > 0.001f)
        corner.v = _mm_sub_ps(corner.v, (axis2 * box->m_extent[2]).v);
    return corner;
}

// (p568: harness-visible, was B3_MVP.) An oriented box as 0x1084E0 builds it on its stack: the two corner vectors it came from, then the
// COrientedBox / CBoxLimits view (axes +0x20, centre +0x50, half extents +0x60).
struct CSatBox
{
    CVec4 corner[2];                    // +0x00 (max, min)
    CVec4 axis[3];                      // +0x20
    CVec4 centre;                       // +0x50
    CVec4 extent;                       // +0x60
};
static const signed char s_satAxisOrder[3] = { 0, 2, 1 };  // 0x0039A99C (.rdata)
// 0x0040A5B0 .data: the unit axes (1,0,0,0), (0,1,0,0), (0,0,1,0) box C takes (read with movaps at 0x1085F8..).
extern "C" CVec4 g_satUnitAxes[3];

// m12v (56 unchanged, 8 builds): the centre difference through Vec4Sub, a copy or a named operand 56; the box axes from r0 / r2 76;
// the three rows read before the middle of B 82-103. m16v (56 unchanged, 8 builds): that form with equal arms on row 2's stores 82-103, the rows
// multiplied by value 257.
// m49x (56 unchanged, 53 builds). Cause of the row registers (tools/regorder.py --cls xmm): row 0 has four references in the first block (key
// 200), rows 2 / 1 three (152 / 151), so row 0 gets XMM6 and row 2 is spilled; the game keeps row 2. One reference less for row 0 (the first
// axis read from boxB.axis[0], 121) keeps row 2 as in the game, but row 0 is then loaded again from the matrix, not from a home. The box
// fields set in plain order (centre, axes, corners, extent, box C) 57: the interleaved order below is not needed. Set-up as one inline helper
// per box 311-410, rows as CVec4 objects 175-561.
// FUNCTION: 0x001084e0 ?Func_1084E0@@ (NONMATCHING 56; m6v unchanged, 57 builds: the rows read as __m128 values in the order 2, 1, 0 in front of p
// and multiplied through a by-value helper with its own float give the game's loads of the first block, but row 0 then takes the best XMM
// register where the game spills it: 76-103. h15v 236 -> 56: one variable `p` for the middle of B and every arm's contact point, `res` in a block (it is a temporary's slot), the face axes as __m128 values for the first four tests, best read once per arm: frame and every later slot are the game's. Left: the game keeps row 2 in a register and spills rows 0 / 1, ours spills 2 / 1 and copies row 0 (load place and order, r* used in the centre sum, box members in the tests: 56-103); the centre difference is not folded (`subps xmm0,[B.centre]`, 0x108B88). Older: h12v 252 -> 236: the box fields set in one regular order; h10v 314 -> 252: `n` holds the middle of box B first, `m` the face arm's corner, `p` is one variable at function scope; rows as __m128 / CVec4 values, inline box setters: 330-549; older: h7v 480 -> 314: the edge index is `k - k / 3 * 3`, not `k % 3` (a named or repeated quotient: 459 -> 347), the edge parameter goes through ClampF (maxss / minss, -29), p declared per arm, axes / overlap before mid. Left: the two spill slots of rows 0 / 1 described below (every later local is 0x20 off) and boxB's axis stores last; also tried: rows as values 362-371, a CMatrix copy 575 (loses 0x108EF0). Older: 480, w60d no change (483 with the rows as three __m128 locals loaded first AND the boxB.axis copies after the boxC axis copies; ours then still reloads rows 0 / 1 from [eax] for the axis stores and keeps row 2 in its register; reading of the game's listing: `a` (EAX) is dead after the centre sum, since the game reuses EAX for `lea eax,[esp+0x18]` right after, so the rows can only come from the spilled registers, whereas ours keeps `a` live and rematerialises the loads; a form that ends the life of `a` before the axis stores (all of a's reads in the first statements, the axis values taken from register temporaries VC cannot turn back into loads) is the open lead); w52h no change (tried: a->row[k] copied into three CVec4 locals `.v =` before the centre (505), into three __m128 locals used through CVec4(r) * mid.x and `.v =` axis stores (505): VC re-reads the rows from [eax] after the centre store instead of spilling them, the game spills them, so the game's rows were values VC could not re-read (a store it cannot prove disjoint from *a in between, or a computed value, not a plain load)); w49g no change; the cause of the 146 slot rows: the game's frame has two more 16-byte slots at [esp+0x20] / [esp+0x30] that hold a->row[1] / a->row[0] spilled right before the in-place splat multiplies (`movaps [esp+0x20],xmm5; mulps xmm5,xmm1`), and reloads them for the boxB.axis stores (row 2 is copied, `movaps xmm4,xmm6; mulps xmm4,xmm1`, so it stays in xmm6): every later local sits 0x20 higher than ours (mid [esp+0x40] vs 0x20, boxB.centre 0x160 vs 0x140, ...). Ours re-reads the rows from [eax] instead (a rematerialised load, not a CSE'd value), so no spill slot; w49g tried: rows as CVec4 locals (CVec4's copy is dword-wise: +20 mov pairs, 553), as __m128 locals (520), the axis copies last (483); w14d 557 -> 480: boxB.axis[] copied from a->row[] before the corner / extent stores (the later axis stores are then fed from the rows' spill copies; still not: the game spills row 0 / row 1 to [esp+0x20/0x30] before the in-place splat multiplies, ours re-reads [eax]); no effect: row locals as CVec4 (558) or __m128 (492), axes first (508) / last (483), `extern inline` on Func_107FD0 / Func_108080 (557); MVP draft from the disassembly (mvploop66); first compare p568; esc486 1746 -> 557: the 15 axis tests written out (the game has 15 call sites), head in CVec4 operator form (the `lea; movss; shufps` splats), CVec4 operator= / *= / unary - / Dot called from the 6th axis on (the inline budget runs out there, ours too), per-arm result stores and returns, box C axes copied from .data 0x40A5B0; tried: inline_depth(0) over the body (CSatBox ctor calls, 1572); left: frame 0x2c4 vs ours, slot layout, regalloc)
// Separating-axis test of box B (corners b, placed by matrix a) against box C (corners c, identity axes): the
// three face axes of each (in the order 0, 2, 1) and the nine edge cross products (0x107FD0 per axis, any gap
// returns false). With pt given, the axis of least overlap (per unit length) is the contact normal, pointing
// from C to B; the contact point is C's deepest corner (a B face), B's deepest corner (a C face) or the closest
// point of the two edges, and *depth gets the overlap.
bool Func_1084E0(const void *b, int c, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir)
{
    CVec4 p;                            // the middle of box B, then the contact point (one slot in the game)
    CVec4 n;                            // the contact normal
    CVec4 m;                            // the edge plane's normal in the edge arm
    CSatBox boxC, boxB;
    CVec4 axes[15];
    float overlap[15];
    const CVec4 *bb = (const CVec4 *)b;
    const CVec4 *cc = (const CVec4 *)c;
    p = Vec4Add(bb[1], bb[0]) * 0.5f;
    // The face axes stay in registers over the first four tests, so they are values here, not box members.
    __m128 r2 = a->row[2].v;
    __m128 r0 = a->row[0].v;
    __m128 r1 = a->row[1].v;
    boxB.centre = Vec4Add(Vec4Add(Vec4Add(a->row[3], a->row[0] * p.x), a->row[1] * p.y), a->row[2] * p.z);
    boxB.corner[0] = bb[0];
    boxB.corner[1] = bb[1];
    boxB.extent = Vec4Sub(bb[0], bb[1]) * 0.5f;
    boxB.axis[0].v = a->row[0].v;
    boxC.corner[0] = cc[0];
    boxB.axis[2] = a->row[2];
    boxC.corner[1] = cc[1];
    boxC.centre = Vec4Add(cc[1], cc[0]) * 0.5f;
    __m128 u0 = g_satUnitAxes[0].v;
    boxC.axis[0].v = u0;
    boxC.axis[1] = g_satUnitAxes[1];
    boxB.axis[1].v = r1;
    boxC.axis[2] = g_satUnitAxes[2];
    boxC.extent = Vec4Sub(cc[0], cc[1]) * 0.5f;
#define SAT_TEST(k) \
    if (Func_107FD0(&axes[k], (const CMatrix *)&boxB, (const CMatrix *)&boxC, &overlap[k])) return false
#define SAT_CROSS(k, i, j) axes[k] = Vec4Cross(boxB.axis[i], boxC.axis[j]); SAT_TEST(k)
    axes[0].v = r0; SAT_TEST(0);
    axes[1].v = r2; SAT_TEST(1);
    axes[2].v = r1; SAT_TEST(2);
    axes[3].v = u0; SAT_TEST(3);
    axes[4] = boxC.axis[2]; SAT_TEST(4);
    axes[5] = boxC.axis[1]; SAT_TEST(5);
    SAT_CROSS(6, 0, 0); SAT_CROSS(7, 0, 2); SAT_CROSS(8, 0, 1);
    SAT_CROSS(9, 2, 0); SAT_CROSS(10, 2, 2); SAT_CROSS(11, 2, 1);
    SAT_CROSS(12, 1, 0); SAT_CROSS(13, 1, 2); SAT_CROSS(14, 1, 1);
#undef SAT_CROSS
#undef SAT_TEST
    if (!pt)
        return true;
    float best = 3.4028235e+38f;
    int bi = -1;
    for (int i = 0; i < 15; i++) {
        if (IsNearZero(axes[i]))
            continue;
        float len = axes[i].NormaliseLength();
        overlap[i] /= len;
        if (best > overlap[i]) {
            best = overlap[i];
            bi = i;
        }
    }
    if (bi == -1)
        return false;
    CVec4 d;
    d.v = _mm_sub_ps(boxC.centre.v, boxB.centre.v);
    // esc486: past this point the game calls CVec4::operator= 0x116A0 (and *=, unary -, Dot) out of line:
    // the compiler's inline budget for this body is used up (ours runs out at the same place). Each arm
    // has its own result stores and return (0x108C69, 0x108CFF, 0x108EEF).
    n = axes[bi];
    if (d.Dot(n) > 0.0f)
        n *= -1.0f;
    if (bi < 3) {
        p = Func_108080((const COrientedBox *)&boxC, &(const CVec4 &)-n);
        {
            float deep = best;          // read once for the push and the result (0x108C13)
            p.v = _mm_sub_ps(p.v, _mm_mul_ps(n.v, _mm_load1_ps(&deep)));
            *(float *)s1 = deep;
        }
        *pt = p;
        *dir = n;
        return true;
    }
    if (bi < 6) {
        p = Func_108080((const COrientedBox *)&boxB, &n);
        {
            float deep = best;
            p.v = _mm_add_ps(p.v, _mm_mul_ps(n.v, _mm_load1_ps(&deep)));
            *(float *)s1 = deep;
        }
        *pt = p;
        *dir = n;
        return true;
    }
    int k = bi - 6;
    int i = s_satAxisOrder[k / 3];
    k -= k / 3 * 3;             // not `%`: the game multiplies back (0x108D19), VC's % is an idiv
    int j = s_satAxisOrder[k];
    float lim[6];
    {
        CVec4 res;                      // a temporary's slot (0x108D2A), shared with the results below
        p = *Func_108240((const CBoxLimits *)&boxB, lim, &res, &n);
    }
    CVec4 q;
    q = Func_108080((const COrientedBox *)&boxC, &(const CVec4 &)-n);
    m = Vec4Cross(n, boxC.axis[j]);
    float dd = boxB.axis[i].Dot(m);
    if (Abs(dd) < 9.9999997e-05f)
        return false;
    float t = (m.Dot(q) - p.Dot(m)) / dd;
    t = ClampF(t, lim[2 * i], lim[2 * i + 1]);
    p += boxB.axis[i] * t;
    {
        float deep = best;
        p.v = _mm_add_ps(p.v, _mm_mul_ps(n.v, _mm_load1_ps(&deep)));
        *(float *)s1 = deep;
    }
    *pt = p;
    *dir = n;
    return true;
}

// esc225: the box test is called through a forceinline wrapper with no aligned object (esc44): called
// straight from this aligned body (the prod copy) it got two register params (R11), the game has three.
// The wrapper needs depth 1 to inline; the transforms and the matrix product stay out of line at depth 1.
static __forceinline bool SatTest(const CMatrix *a, const void *b, int c, const void *s1, CVec4 *pt, CVec4 *dir)
{
    return Func_1084E0(b, c, a, s1, pt, dir);
}
#pragma inline_depth(1)
// The returned temporary is read through the address the callee returns in EAX.
#define AddrOf(e) (&(const CVec4 &)(e))
// FUNCTION: 0x00108ef0
// esc225: MATCH once 0x1084E0 got its three register params (SatTest wrapper above) and its declaration
// order (a, b, c) (game sets up ECX=c, EDX=b, EAX=a: R9).
bool Func_108EF0(const void *b, const CMatrix *m, int c, const CMatrix *p4, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir)
{
    // CVec4/CMatrix assignment would be out of line under inline_depth(0): copy the rows as __m128.
    const CMatrix &t = *m * *a;
    CMatrix prod;
    ((__m128 *)&prod)[0] = ((const __m128 *)&t)[0];
    ((__m128 *)&prod)[1] = ((const __m128 *)&t)[1];
    ((__m128 *)&prod)[2] = ((const __m128 *)&t)[2];
    ((__m128 *)&prod)[3] = ((const __m128 *)&t)[3];
    bool hit = SatTest(&prod, b, c, s1, pt, dir);
    if (pt) {
        *(__m128 *)pt = *(const __m128 *)AddrOf(TransformPoint(*p4, *pt));
    }
    if (dir) {
        *(__m128 *)dir = *(const __m128 *)AddrOf(TransformDirection(*p4, *dir));
    }
    return hit;
}
#pragma inline_depth()

// FUNCTION: 0x00109040 Mat3Mul
// b stays on the stack in the game (result slot EAX, a EDX): CONV_STACK_ASM(b) pins it.
// esc225: an out-of-line copy of an inline helper (COMDAT): the game's callers keep no XMM value across
// the call (0x109270 reloads its 0.0f/1.0f after it) although the body leaves XMM7 free; as a plain
// function LTCG let the callers keep XMM7 live (0x109270 73 -> 19, 0x10A490 365 -> 339; R8/esc174).
inline __declspec(noinline)
// Multiplies two 3x3 matrices (rows stored as SSE vectors): each result row is the sum of lhs rows
// scaled by the components of the matching rhs row.
CMat3 *__stdcall Mat3Mul(CMat3 *out, const CMat3 &rhs, const CMat3 &lhs)
{
    CONV_STACK_ASM(rhs);
    CMat3 result;
    {
        CVec4 scaledZ = lhs.row[2] * rhs.row[0].z;
        CVec4 scaledY = lhs.row[1] * rhs.row[0].y;
        CVec4 scaledX = lhs.row[0] * rhs.row[0].x;
        result.row[0].v = _mm_add_ps(_mm_add_ps(scaledX.v, scaledY.v), scaledZ.v);
    }
    {
        CVec4 scaledZ = lhs.row[2] * rhs.row[1].z;
        CVec4 scaledY = lhs.row[1] * rhs.row[1].y;
        CVec4 scaledX = lhs.row[0] * rhs.row[1].x;
        result.row[1].v = _mm_add_ps(_mm_add_ps(scaledX.v, scaledY.v), scaledZ.v);
    }
    {
        CVec4 scaledZ = lhs.row[2] * rhs.row[2].z;
        CVec4 scaledY = lhs.row[1] * rhs.row[2].y;
        CVec4 scaledX = lhs.row[0] * rhs.row[2].x;
        result.row[2].v = _mm_add_ps(_mm_add_ps(scaledX.v, scaledY.v), scaledZ.v);
    }
    memcpy(out, &result, sizeof(CMat3));    // esc368: out-pointer form; the game copies the local out with rep movsd
    return out;
}

// What 0x109190 touches of the vehicle: the diagonal tensor at +0x10, the world-space product at +0x40
// and the body matrix pointer at +0x204 (same shape as CInertiaView in traffic/C_vt_003B1188.cpp).
struct CVehicleTensor
{
    char   pad00[0x10];
    CMat3  m_local;                     // +0x10
    CMat3  m_world;                     // +0x40
    char   pad70[0x204 - 0x70];
    CMat3 *m_basis;                     // +0x204
};

// One row of a 3x3 matrix from its components (f2c: the diagonal set-up of 0x109190 is three of these; the
// stores through the row reference keep the m_basis load below them and the plain `this`-relative operands).
static __forceinline void SetRow3(CVec4 &row, float x, float y, float z)
{
    row.x = x;
    row.y = y;
    row.z = z;
}

// What 0x10A490 reads of the first car (ESI): the half-extent pairs at +0x1D0/+0x1E0 (the inertia box), the world-space
// inverse inertia rows at +0x40, the mass at +0x1F0 and the body matrix at +0x204; of the second (EDI) a point and the mass.
struct CHitBoxCar
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1D0 - 0x70];
    float    m_1d0, m_1d4, m_1d8;       // +0x1D0 positive half extents
    char     pad1DC[0x1E0 - 0x1DC];
    float    m_1e0, m_1e4, m_1e8;       // +0x1E0 negative half extents
    char     pad1EC[0x1F0 - 0x1EC];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};
struct CHitMassCar
{
    char     pad00[0xA0];
    CVec4    m_a0;                      // +0xA0
    char     padB0[0x168 - 0xB0];
    float    m_mass;                    // +0x168
};
struct CHitCar;

// v * m (v's w ignored).
static __forceinline CVec4 HitRotate(const CMat3 &m, const CVec4 &v)
{
    float x = v.x, y = v.y, z = v.z;
    __m128 pz = _mm_mul_ps(m.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(m.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(m.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    return w;
}

// FUNCTION: 0x0010a490
// i8p 6 -> MATCH: one block from the box tensor to the two cross products, one `d` for both spaces, `tmp` declared in that block.
// Older notes: (6; h8v 25 -> 6: ca / cb declared together outside w's block, the sum initialised from
// Vec4Add(ca, cb) after it (the game's two movaps copies), force written with the intrinsic. Left: only r and tmp hold each
// other's slots; 65 forms tried (declaration orders, names, chained copies, inline helpers, second temps). h4e 133 -> 25: d and w each in their own block (disjoint lifetimes: they share the
// game's slot 0x30, a function-scope matrix never does) and one `rxn` for both arms (99), then the order of the two
// crosses and of the j sum by a hill climb over the statement orders (25). Left: r and tmp hold each other's slots (game
// r 0x90, tmp 0xC0; declaration order, `rt = r = ..`, `res` for the second product too: no change) and two movaps copies
// at the final ca + cb (as Vec4Add or with a second copy of ca: 98-115). Earlier, 133: h2e no gain worth keeping, 45 forms: one CMat3 w for d / t / w with a single result temp, the rotation in an inline RotateInertia(CMat3 *w, m), gives the game's frame, r and tmp slots (190) but w at 0x20 under rxn (game rxn 0x20, w 0x30); computing both M (r x n) products before the two crosses with r, the game's order, on top 175; a block for d / r / rt / t 132; box tensor + rotation as one inline (253), returned by value (306), row * float operators (265-287). Next: what puts rxn below w. w14d no change (133): game slots d/t/w 0x30 (one object), rxn 0x20 (gap filler below it), rt 0x60, r 0x90, tmp 0xC0; ours with d reused (196) puts d at 0x20, rxn 0x50, tmp 0x90, r 0xC0; separate tmp1/tmp2 (191), reuse into a `t` while d stays (151), a `CMat3 &w = d` alias (196) and stmtsweep over the d zero stores (no gain), permuter 130 (not applicable); esc398: the game's d, t and w share one slot (esp+0x30; rt 0x60, r 0x90, the Mat3Mul result tmp 0xC0): reusing d for both products (`d = *Mat3Mul(&tmp, rt, d); d = *Mat3Mul(&tmp, d, r);`) gives the game's 0xEC frame but scores 196 (r/tmp slots swapped, d at 0x20, the MaxF x/y/z slots shifted; declaration order of tmp/r/rt/d and `CMat3 &t = d` references change nothing); a d-only block (142) or everything in a block (135) did not share; next: why r and tmp swap with the reused d. esc368: 135 -> 133 with the out-pointer Mat3Mul and one shared tmp result (t = *Mat3Mul(&tmp, ..)); writing straight into t/w was 199; esc225: Mat3Mul 0x109040 MATCHes with the game's convention now and is a COMDAT (365 -> 339); body is the 0x10F8D0 formula plus the inline R*D*R^T and its structure/ops match the game; differs: the game keeps the zero constant in XMM1 (ours XMM7) with the MaxF temporaries in other slots (x/y/z at esp+0xc/0x18/0x14) and frame 0xEC vs 0xFC; tried: x2/y2/z2 locals vs inline squares; permuter candidate)
// The two-body impulse of 0x10F8D0 with the second body's inverse inertia built here from its box extents
// (R * diag * R^T, mass of the first car) instead of read: returns j and writes n * -|j| to force. The game passes the
// restitution in the `stamp` slot (a float's bits).
float __stdcall Func_10A490(CHitCar *carB, CHitCar *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force)
{
    CHitBoxCar *a = (CHitBoxCar *)carA;
    CHitMassCar *b = (CHitMassCar *)carB;
    float x = MaxF(a->m_1d0, 0.0f - a->m_1e0);
    float y = MaxF(a->m_1d4, 0.0f - a->m_1e4);
    float z = MaxF(a->m_1d8, 0.0f - a->m_1e8);
    CMatrix *m = a->m_matrix;
    CMat3 r, rt;
    float vn;
    CVec4 ca, cb;                       // each body's angular part of the denominator
    {
        CMat3 d;                        // the inverse inertia in box space, then in the world
        CMat3 tmp;                      // in this block: at function scope it changes places with r
        SetRow3(d.row[0], 1.0f / ((y * y + z * z) * b->m_mass * 0.5f), 0.0f, 0.0f);
        SetRow3(d.row[1], 0.0f, 1.0f / ((x * x + z * z) * b->m_mass * 0.5f), 0.0f);
        SetRow3(d.row[2], 0.0f, 0.0f, 1.0f / ((x * x + y * y) * b->m_mass * 0.5f));
        r = *(CMat3 *)m;
        rt = r;
        Mat3Transpose(&rt);
        d = *Mat3Mul(&tmp, rt, d);
        d = *Mat3Mul(&tmp, d, r);
        vn = normal->Dot(*vel);
        CVec4 ra = Vec4Sub(*point, m->row[3]);
        CVec4 rb = Vec4Sub(*point, b->m_a0);
        CVec4 rxn;
        rxn = Vec4Cross(ra, *normal);
        CVec4 wa = HitRotate(a->m_invInertia, rxn);
        // ca = wa x ra, interleaved with the other body's terms as in the game
        __m128 wa1 = _mm_shuffle_ps(wa.v, wa.v, 0xC9);
        __m128 wa2 = _mm_shuffle_ps(wa1, wa1, 0xC9);
        __m128 ra1 = _mm_shuffle_ps(ra.v, ra.v, 0xD2);
        __m128 ra2 = _mm_shuffle_ps(ra1, ra1, 0xD2);
        rxn = Vec4Cross(rb, *normal);
        CVec4 wb = HitRotate(d, rxn);
        cb = Vec4Cross(wb, rb);
        ca.v = _mm_sub_ps(_mm_mul_ps(wa1, ra1), _mm_mul_ps(wa2, ra2));
    }
    CVec4 sum = Vec4Add(ca, cb);
    float j = (0.0f - (1.0f + *(float *)&stamp) * vn) / (sum.Dot(*normal) + (1.0f / b->m_mass + 1.0f / a->m_mass));
    float mag = -(float)fabs(j);
    force->v = _mm_mul_ps(normal->v, _mm_load1_ps(&mag));
    return j;
}

// FUNCTION: 0x00109190 (f2c 2 -> MATCH: the diagonal rows written by three SetRow3(CVec4 &, x, y, z) calls
// instead of nine member stores / the permuter's pointer copies; history of the earlier forms: w20a: already in the shape of its twin 0x121EB0 (lookalike 0.973); the one real difference is that the twin's m_local sits at +0 so it has no `lea edi,[esi+0x10]`: here the CSE'd edi base takes the row[2].x/.y zeros ([edi+0x20/0x24], game [esi+0x30/0x34]); nothing new tried in w20a beyond esc566's list; esc566 6 -> 2 (permuter): row[1].y = b written after the row[1].z zero hoists
// `lea edi,[esi+0x10]` above the b store as in the game; left: the row[2].x/.y zeros use [edi+0x20/0x24] (game
// [esi+0x30/0x34]); esc566 tried: those stores through v-> / a CMat3 &L / a CMat3 *L used only for Mat3Mul / one
// through c0 (lea no longer hoisted: 15-24), an always-true `c0 && v` guard (25), an int index local (2), a
// CVehicleTensor::SetTensor member with 0x121EB0's body (29); 2 more permuter runs (600 s each) stay at 2;
// older: esc368 10 -> 6: Mat3Mul is an out-pointer API, one named t for both products read back through the returned pointer = the game's shared result slot and frame; left: `lea edi,[esi+0x10]` (Mat3Mul's a) scheduled before the b store (+0x24) in the game, after it here; esc368 tried: 0x121EB0's matching c0/c1/row2 copies over the CVehicleTensor pointer (8), over m_local.row (37: everything through edi), b via a CVec4* row pointer (4 but the following stores use edi), b through tmp8 (9), a CMat3 *loc for b and the Mat3Mul argument (6/8); esc280: 14 -> 10 by making Mat3Transpose a COMDAT (inline noinline: the re-lea after it now matches); left: the game shares one hidden result slot (esp+0x70) for both Mat3Mul calls (ours: a second 0x30 slot, frame 0xc8 vs 0x98) and stores b (+0x24) after `lea edi`; named t/t2 locals share the slot but are read from the stack, not [eax] (39); one reused t (33); nested call (10); static inline Mat3MulTo helper (18); plain/ref store forms (28-41); esc179:not a RandPointInRange site (the blockscan cluster is a shape match; this block is the Mat3Mul call after Mat3Transpose); tried Mat3Transpose returning CMat3* (the game's callee never touches EAX, yet both callers re-lea: no change, 31), named result temp t (54), CMat3 *w = &m_world (39), CMat3 *prt (31); the b store (+0x24) is scheduled after the c store instead of before the +0x30/+0x34 zeros, the original re-leas the rt address after the Mat3Transpose call (real callee keeps EAX) and shares one Mat3Mul result slot (0x74) for both products; same sibling as 0x121EB0; the m_basis load is hoisted above the diagonal stores (game: after); the Mat3Mul call set-up differs because our 0x109040 takes b=ECX/slot pushed where the game has slot=EAX, a=EDX, b pushed; tried: memory-order stores, zeros-first, b-first, construct order, row reference, forceinline SetDiag(CMat3&), CMat3* / float* store pointer, copy-construct r/rt, per-row basis copy; hk5_02 also tried: rt = *basis directly (55-86), Mat3Mul result temp t (49), rt/r declared rt-first (31), CMat3 *pt = &rt (31), CMat3 *pw = &m_world (39); the audit's return-slot read (game re-leas rt after Mat3Transpose) did not reproduce; suspect: Mat3Mul's declaration (maybe a CMat3 member taking b) or Mat3Transpose's clobber model fixes the call set-up; best score 31)
void CVehicle::Func_109190(float a, float b, float c)
{
    CVehicleTensor *v = (CVehicleTensor *) this;
    SetRow3(v->m_local.row[0], a, 0.0f, 0.0f);
    SetRow3(v->m_local.row[1], 0.0f, b, 0.0f);
    SetRow3(v->m_local.row[2], 0.0f, 0.0f, c);
    CMat3 r;
    CMat3 rt;
    rt = r = *v->m_basis;
    Mat3Transpose(&rt);
    CMat3 t;
    v->m_world = *Mat3Mul(&t, rt, v->m_local);
    v->m_world = *Mat3Mul(&t, v->m_world, r);
}

// ---- 0x1068A0: resets one 0x4E0-byte slot record (the 0x40-entry array walked by 0x110280) ----
// Sibling of ResetRumbleSlot (0x119F40, playercarrumble.cpp) with the +0x220 block set to the unit axes.
struct CRumbleSlot;
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270
struct CRumbleHead { int m_0; char *m_4; char *m_8; };
extern CRumbleHead g_rumbleHead;        // 0x005A3AA0
extern char g_rumblePoolA[];            // 0x005A3AB0
extern char g_rumblePoolB[];            // 0x005A52B0
struct CZero8 { int v[8]; void Clear() { v[0] = 0; v[1] = 0; v[2] = 0; v[3] = 0; v[4] = 0; v[5] = 0; v[6] = 0; v[7] = 0; } };
struct CRumbleTable
{
    char *m_0;                          // +0x00 (+0x1C)
    char *m_4;                          // +0x04 (+0x40)
    char *m_8;                          // +0x08 (+0x100)
    char *m_c;                          // +0x0C (+0x180)
    char *m_10;                         // +0x10 (+0x1A4)
    char  m_data[0x210 - 20];
};
struct CRumbleSlotB
{
    char         pad000[0x200];
    void        *m_200;                 // +0x200
    void        *m_204;                 // +0x204
    char         pad208[0x215 - 0x208];
    char         m_215;                 // +0x215
    char         pad216[0x220 - 0x216];
    CVec4        m_220;                 // +0x220
    CVec4        m_230;                 // +0x230
    CVec4        m_240;                 // +0x240
    CVec4        m_250;                 // +0x250
    CVec4        m_260;                 // +0x260
    CZero8       m_270;                 // +0x270
    CZero8       m_290;                 // +0x290
    int          m_2b0;                 // +0x2B0
    float        m_2b4;                 // +0x2B4
    unsigned short m_2b8;               // +0x2B8
    char         m_2ba;                 // +0x2BA
    char         m_2bb;                 // +0x2BB
    char         pad2bc[4];
    CRumbleTable m_2c0;                 // +0x2C0
};
typedef char CheckSize_RumbleSlotB[sizeof(CRumbleSlotB) == 0x4D0 ? 1 : -1];


// FUNCTION: 0x001068a0 (memset of the two 0x20-byte zero blocks at +0x270/+0x290 gives the game's per-block fresh zero; Clear() members and loops did not. tried: Clear() member, forceinline helpers, pointer locals, for loops, constructor assignment)
// Initialises a rumble slot: links it to the global rumble head, resets its transform to identity,
// zeroes its state and rebuilds the sub-table pointers inside its embedded table.
void Func_1068A0(CRumbleSlotB *slot)
{
    slot->m_215 = 0;
    slot->m_204 = 0;
    slot->m_200 = &g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    Func_109270((CRumbleSlot *)slot);
    slot->m_215 = 7;
    slot->m_220 = g_vecX;
    slot->m_230 = g_vecY;
    slot->m_240 = g_vecZ;
    slot->m_250 = g_vecOrigin;
    slot->m_2b0 = 0;
    slot->m_2b8 = 0;
    slot->m_2bb = 0;
    slot->m_2ba = 3;
    slot->m_260 = CVec4(_mm_setzero_ps());
    slot->m_2b4 = 0.0f;
    memset((char *)slot + 0x270, 0, 0x20);
    memset((char *)slot + 0x290, 0, 0x20);
    CRumbleTable *table = &slot->m_2c0;
    memset(table, 0, sizeof(CRumbleTable));
    table->m_4 = (char *)table + 0x40;
    table->m_0 = (char *)table + 0x1C;
    table->m_8 = (char *)table + 0x100;
    table->m_c = (char *)table + 0x180;
    table->m_10 = (char *)table + 0x1A4;
}

// ---- p265_vehi: 0x1069C0 binds a manager object (the 0x4E0-byte records of the entity table) to a car part ----
struct CBindWheel { float m_00; char pad04[0xC0 - 4]; };            // 0xC0 per wheel at car+0x870
struct CBindPartRec { char pad00[0x0C]; signed char m_0c; char pad0d[3]; CMatrix m_10; };   // 0x50 bytes
struct CBindRecTable { char pad00[8]; CBindPartRec *m_8; };
struct CBindDamage { char pad000[0x180]; CMatrix m_180[16]; char pad580[0x1024 - 0x580]; CBindRecTable *m_1024; };
struct CBindDef { char pad00[0x40]; unsigned char *m_40; };         // box/extent tables: CVec4 pairs from +0xEA0, flag bytes from +0xADC
struct CBindCar
{
    char          pad000[0x870];
    CBindWheel    m_870[4];
    char          padB70[0xCC0 - 0xB70];
    CBindDef     *m_def;                // +0xCC0
    CBindDamage  *m_damage;             // +0xCC4
    CMatrix      *m_cc8[4];             // +0xCC8
};
struct CBindObj
{
    char          pad000[0x1CC];
    float         m_1cc;                // +0x1CC extent length
    CVec4         m_1d0;                // +0x1D0 upper extents
    CVec4         m_1e0;                // +0x1E0 lower extents
    float         m_1f0;                // +0x1F0 mass
    float         pad1f4;
    float         m_1f8;                // +0x1F8
    char          pad1fc[8];
    CMatrix      *m_204;                // +0x204 the matrix the object follows
    CHull        *m_208;                // +0x208 its hull (the table at +0x2C0)
    char          m_20c;                // +0x20C
    char          pad20d[0x220 - 0x20D];
    CMatrix       m_220;                // +0x220
    CVec4         m_260;                // +0x260 offset of the centre
    char          pad270[0x2B0 - 0x270];
    CBindCar     *m_2b0;                // +0x2B0
    float         m_2b4;                // +0x2B4
    short         m_2b8;                // +0x2B8 part
    char          m_2ba;                // +0x2BA kind
    unsigned char m_2bb;                // +0x2BB
    char          pad2bc[4];
    CRumbleTable  m_2c0;                // +0x2C0
    char          m_4d0;                // +0x4D0
    char          pad4d1[0x4E0 - 0x4D1];
};
typedef char CheckSize_BindObj[sizeof(CBindObj) == 0x4E0 ? 1 : -1];

static __forceinline CVec4 BoxSum(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

template <class T> static __forceinline void InitBoxHull(T *o)
{
    CRumbleTable *b = &o->m_2c0;
    b->m_4 = (char *)b + 0x40;
    b->m_0 = (char *)b + 0x1C;
    b->m_8 = (char *)b + 0x100;
    b->m_c = (char *)b + 0x180;
    b->m_10 = (char *)b + 0x1A4;
    ((CHull *)b)->MakeBox(*(const CHullVec *)&o->m_1e0, *(const CHullVec *)&o->m_1d0);
}

// FUNCTION: 0x001069c0
// Binds a manager object to a car part (kind 0: wheel sphere, 1: damage-part box, 2: detached-part box):
// sets up its owner, collision shape and extents, then finishes with Func_109BB0.
// part=EAX, car=ECX, obj=ESI (the stack argument of 0x109270 too), kind on the stack, ret 4.
bool __stdcall BindMgrObj(struct CCarObject *car, int part, char kind, struct CMgrObj *obj)
{
    CBindObj *bound = (CBindObj *)obj;
    CBindCar *owner = (CBindCar *)car;
    Func_109270((CRumbleSlot *)bound);
    bound->m_2b0 = owner;
    bound->m_2b8 = (short)part;
    bound->m_2ba = kind;
    bound->m_2b4 = 0.0f;
    bound->m_2bb = 0xFF;
    bound->m_4d0 = 0;
    if (kind == 0) {
        bound->m_204 = owner->m_cc8[part];
        float radius = owner->m_870[part].m_00;
        bound->m_20c = 1;
        bound->m_208 = (CHull *)&bound->m_2c0;
        bound->m_1cc = radius;
        ((CHullVec *)&bound->m_1e0)->Set(-0.1f, 0.0f - radius, 0.0f - radius);
        ((CHullVec *)&bound->m_1d0)->Set(g_k3A69C4, radius, radius);
        InitBoxHull(bound);
        bound->m_260 = CVec4(_mm_setzero_ps());
        bound->m_1f8 = 0.7f;
    } else if (kind == 1) {
        bound->m_204 = &owner->m_damage->m_180[part];
        bound->m_20c = 1;
        bound->m_208 = (CHull *)&bound->m_2c0;
        const CVec4 *srcBox = (const CVec4 *)(owner->m_def->m_40 + (part + 0x75) * 32);
        CVec4 *ext = &bound->m_1d0;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_1cc = bound->m_1d0.Length();
        bound->m_260 = BoxSum(bound->m_1e0, bound->m_1d0) * 0.5f;
        int axisFlag = owner->m_def->m_40[bound->m_2b8 + 0xADC];
        if (axisFlag == 0) {
            bound->m_260.y = 0.0f;
        } else if (axisFlag == 1) {
            bound->m_260.x = 0.0f;
        } else if (axisFlag == 2) {
            bound->m_260.z = 0.0f;
            bound->m_260.y = 0.0f;
        }
    } else if (kind == 2) {
        CBindPartRec *rec = &owner->m_damage->m_1024->m_8[part];
        bound->m_220 = rec->m_10;
        bound->m_204 = &bound->m_220;
        bound->m_20c = 1;
        bound->m_208 = (CHull *)&bound->m_2c0;
        const CVec4 *srcBox = (const CVec4 *)(owner->m_def->m_40 + (rec->m_0c + 0x7B) * 32);
        CVec4 *ext = &bound->m_1d0;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_1cc = bound->m_1d0.Length();
    }
    bound->m_1f0 = 260.0f;
    ((CVehicle *)bound)->Func_109BB0();
    return true;
}

// ---- p265_vehi: 0x106F20 drives a bound object's box from the car it follows ----
struct CBoxCarVtbl                      // the virtual slots of the object (a polymorphic class cannot hold the aligned fields)
{
    virtual void v0();
    virtual void v1();
    virtual void Release(int racerIndex, int zero);     // slot 2 (+8)
};
struct CBoxCar
{
    char          pad00[0x10];
    float         m_10;                 // +0x10 mass
    char          pad14[0x70 - 0x14];
    CMatrix       m_70;                 // +0x70 copy of the matrix
    char          padB0[0xBC - 0xB0];
    float         m_BC;                 // +0xBC
    char          padC0[0xE0 - 0xC0];
    CVec4         m_E0;                 // +0xE0 velocity of the box
    char          padF0[0x100 - 0xF0];
    CVec4         m_100;                // +0x100
    char          pad110[0x1D0 - 0x110];
    CVec4         m_1d0;                // +0x1D0
    CVec4         m_1e0;                // +0x1E0
    float         m_1f0;                // +0x1F0
    char          pad1f4[0x204 - 0x1F4];
    CMatrix      *m_204;                // +0x204
    CHull        *m_208;                // +0x208
    char          m_20c;                // +0x20C
    char          pad20d[0x218 - 0x20D];
    signed char   m_218;                // +0x218
    char          pad219[0x260 - 0x219];
    CVec4         m_260;                // +0x260
    char          pad270[0x2B0 - 0x270];
    CBoxCar      *m_2b0;                // +0x2B0 the car it follows
    float         pad2b4;
    short         m_2b8;                // +0x2B8 part
    char          m_2ba;                // +0x2BA kind
    char          pad2bb[5];
    CRumbleTable  m_2c0;                // +0x2C0
};
typedef char CheckOff_BoxCar[offsetof(CBoxCar, m_2c0) == 0x2C0 && offsetof(CBoxCar, m_70) == 0x70 && offsetof(CBoxCar, m_204) == 0x204 && offsetof(CBoxCar, m_2ba) == 0x2BA ? 1 : -1];
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// FUNCTION: 0x00106f20
// Initialises a detached car part (this=EAX): places it using the owner car's transform, gives it a
// velocity inherited from the owner (plus a random kick for kind 2), and sets up its box hull.
void CCarView::Func_106F20()
{
    CBoxCar *part = (CBoxCar *) this;
    if (part->m_2b0->m_218 >= 0) {
        ((CBoxCarVtbl *) part)->Release(part->m_2b0->m_218, 0);
    }
    const CMatrix worldMat = *part->m_204 * *part->m_2b0->m_204;
    *part->m_204 = worldMat;
    CMatrix *look = &part->m_70;
    look->row[0] = worldMat.row[0];
    look->row[1] = worldMat.row[1];
    look->row[2] = worldMat.row[2];
    look->row[3] = worldMat.row[3];
    NormaliseLook(look);
    CVec4 vel = ((CPlayerCar *) part->m_2b0)->VelocityAt(&part->m_204->row[3]) * 1.0f;
    if (2 == part->m_2ba) {
        CRandom &rng = *(CRandom *) g_64ACE8;
        {
            CVec4 randomDir;
            randomDir.x = g_breakerRandScale * (float)(unsigned) rng.Int();
            randomDir.x -= 0.5f;
            randomDir.y = ((float)(unsigned) rng.Int() * g_breakerRandScale);
            randomDir.y *= 0.5f;
            randomDir.z = (float)(unsigned) rng.Int() * g_breakerRandScale;
            randomDir.z -= 0.5f;
            float speed = (rng.Int() * g_breakerRandScale + 1.0f) * 15.0f;
            vel += randomDir * speed;
        }
    }
    ((CVehicle *) part)->SetVelocity(vel);
    if (part->m_2ba == 0) {
        part->m_100 = part->m_204->row[0] * (part->m_BC / part->m_10);
    } else {
        part->m_E0 = part->m_2b0->m_E0;
        float massRatio = part->m_1f0 / part->m_2b0->m_1f0;
        part->m_E0 *= massRatio;
        const CVec4 &wheelVel = *(const CVec4 *)((char *) part->m_2b0 + 0xD70 + part->m_2b8 * 0xC0);
        part->m_E0 += TransformDirection(*part->m_2b0->m_204, wheelVel);
        part->m_E0 *= 2.5f;
    }
    if (part->m_2ba == 1) {
        part->m_1e0 -= part->m_260;
        part->m_1d0 -= part->m_260;
    }
    part->m_20c = 1;
    part->m_208 = (CHull *) & part->m_2c0;
    InitBoxHull(part);
}

// ---- 0x109BB0: the box inertia: half-sizes from the +0x1D0 / -(+0x1E0) extents, mass +0x1F0 ----
struct CVehicleBox
{
    char  pad000[0x1D0];
    float m_1d0, m_1d4, m_1d8;          // +0x1D0 upper extents
    char  pad1dc[4];
    float m_1e0, m_1e4, m_1e8;          // +0x1E0 lower extents (negated)
    char  pad1ec[4];
    float m_1f0;                        // +0x1F0 mass
};

// ---- p168_veh: 0x1072A0 (virtual slot 4: per-frame update) and 0x107E90 (box projection) ----
// The offset at +0x260 turned by the car's matrix is added to its position; the copy at +0x70 follows.
static __forceinline void MoveByOffset(CVtCar *car)
{
    car->m_matrix->row[3] += TransformDirection(*car->m_matrix, *(const CVec4 *)((char *)car + 0x260));
    car->m_70 = *car->m_matrix;
    NormaliseLook(&car->m_70);
}

// FUNCTION: 0x001072a0
// Per-frame car update: when not disabled, resets the contact list to the rumble pool, then
// collects surfaces and runs the mode-dependent movement step (m_2BA selects the mode).
void CVtCar::Func_1072A0()
{
    if (m_20E) {
        if (m_2BA == 1)
            MoveByOffset(this);
        return;
    }
    m_contacts = (CContactList *)&g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    if (m_2BA == 0) {
        CollectSurfaces();
        Func_1073E0(this);
        return;
    }
    if (m_2BA == 1)
        MoveByOffset(this);
    CollectSurfaces();
    ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109EA0();     // the base's slot 4 (esc681)
}

// Componentwise |a| (the AbsVec helper of 0xFF090, expanded here).
// HAND-ASM: Criterion's inline asm; see AbsVec in net/C_vt_003AC6E8.cpp for the evidence.
static __forceinline CVec4 AbsOf(const CVec4 &a)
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

// A box as 0x107E90 reads it: three axes, the centre and the half extents.
struct CBoxView
{
    char  pad00[0x20];
    CVec4 m_axis[3];                    // +0x20
    CVec4 m_centre;                     // +0x50
    CVec4 m_half;                       // +0x60
};

// What 0x1073E0 touches of the car: the velocity and spin, the force/torque accumulators, the contact
// result (+0x160 point, +0x170 normal), the contact list and the tuning floats.
struct CVtCarBody
{
    char           pad00[0xB0];
    CVec4          m_vel;               // +0xB0 (w = speed at +0xBC)
    CVec4          m_up;                // +0xC0
    CVec4          m_spin;              // +0xD0
    CVec4          m_E0;                // +0xE0
    CVec4          m_force;             // +0xF0
    CVec4          m_torque;            // +0x100
    char           pad110[0x130 - 0x110];
    CVec4          m_push;              // +0x130
    char           pad140[0x160 - 0x140];
    CVec4          m_point;             // +0x160
    CVec4          m_normal;            // +0x170
    char           pad180[0x190 - 0x180];
    short          m_surface;           // +0x190
    char           pad192[2];
    float          m_194;               // +0x194
    int            m_198;               // +0x198
    char           pad19C[0x1CC - 0x19C];
    float          m_radius;            // +0x1CC
    char           pad1D0[0x1F0 - 0x1D0];
    float          m_mass;              // +0x1F0
    char           pad1F4[4];
    float          m_restitution;       // +0x1F8
    char           pad1FC[4];
    CContactList  *m_contacts;          // +0x200
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0x20E - 0x208];
    bool           m_20E;               // +0x20E
    char           pad20F[0x212 - 0x20F];
    bool           m_hit;               // +0x212
    bool           m_213;               // +0x213
};

// FUNCTION: 0x001073e0
// h4e: 72 -> MATCH. What did it: TriangleBoxTest 0x1B1050 declared (box, c, b, a, out) (7 -> 0), no CONV_STACK(out) in the harness copy of TriangleBoxTest (the pin made n escape: 43), touch as its own vector (9), the
// two sums and hits cleared before the car's fields (the game's `xor edx,edx` before the byte store).
// Superseded notes: h3e, 16 more forms: imp declared next to v, a depth / off / base local, n through a
// pointer, touch and depth as inline helpers 72, both h1e swaps together 77, no list local 163; h1e, 21 forms, no real move: `n.Dot(Vec4Sub(..))` operand swap 70, `touch = n * k;
// touch += pos; sumP += touch` 69 (both only shift the same rows); scope / order of imp and v, addend order (84), v by
// constructor (113), n at function top (99), `off` before (112). Left: n in XMM1 and the imp / v slots 0x70 / 0x60. w14d 124 -> 72: Func_106720 as a COMDAT (`extern inline`, ours kept v in XMM6 across it; 74) and `m_198 = 0` before `m_hit = false` (the byte store takes dl; 72); left: the game keeps the hit-arm normal in XMM1 (ours XMM2, then reloads it after the dot product's shuffle temporaries), TriangleBoxTest's `push eax` after the register leas, frame slots (game: v = sumP/-up slot 0x60, imp = n slot 0x70; ours imp 0x60, v and the VelocityAt return temp 0x70); tried: off/depth locals (72), sumP before sumN (101); esc225: the TriangleBoxTest stand-in now has the game's b=ECX/a=EDX/box=EDI convention (was EAX/EDX/ESI) and the car is in EBX, list in ESI like the game (287 -> 235); a row-3 reference for the position copy (`add eax,0x30`) 229; left: the game keeps list->count in ECX for both the early return and the loop guard (ours re-reads it) with the entry zero in EDX for the byte stores, the triangle walk by a byte offset at [esp+0x1C] and XMM numbering in the hit arm; tried before: separate zero stores, list reload placement, loop condition through car->m_contacts, per-use list->tris[i] expressions vs a triangle pointer, CONV_STACK; esc225: do-while under a count guard (333); best score 229)
// Sphere-vs-contact-triangle response: accumulates the touching triangles, then pushes the car out
// and applies the impulse along the averaged normal.
void __stdcall Func_1073E0(CVtCar *carIn)
{
    CONV_STACK(carIn);
    CVtCarBody *car = (CVtCarBody *) carIn;
    CVec4 tq;
    CVec4 imp;
    CContactList *list = car->m_contacts;
    CVec4 sumN;
    sumN.x = 0.0f;
    sumN.y = 0.0f;
    sumN.z = 0.0f;
    CVec4 sumP;
    sumP.x = 0.0f;
    sumP.y = 0.0f;
    sumP.z = 0.0f;
    int hits = 0;
    car->m_hit = false;
    car->m_198 = 0;
    car->m_194 = 0.0f;
    car->m_213 = false;
    int count = list->count;
    if (count == 0) {
        return;
    }
    CVec4 pos;
    const CVec4 *row3 = &car->m_matrix->row[3];
    pos.x = row3->x;
    pos.y = row3->y;
    pos.z = row3->z;
    pos.w = car->m_radius;
    for (int i = 0; i < count; i++) {
        if (0.1f > car->m_up.Dot(list->tris[i].row[3])) {
            CVec4 n;
            if (TriangleBoxTest((const CAabb *)&pos, &list->tris[i].row[0], &list->tris[i].row[1], &list->tris[i].row[2], &n)) {
                sumN += n;
                CVec4 touch = n * (0.0f - pos.w);
                touch += pos;
                sumP += touch;
                car->m_hit = true;
                car->m_push += n * MaxF(0.0f, pos.w - Vec4Sub(pos, list->tris[i].row[0]).Dot(n));
                list = car->m_contacts;
                car->m_surface = list->ids[i];
                hits++;
            }
        }
        count = car->m_contacts->count;
    }
    if (car->m_hit) {
        float inv = 1.0f / (float) hits;
        car->m_198 = 1;
        car->m_point = sumP * inv;
        if (sumN.Dot(sumN) < 2.3283064e-10f) {
            sumN = -car->m_up;
        } else {
            sumN.Normalise();
        }
        car->m_normal = sumN;
        CVec4 v;
        v = ((CPlayerCar *) car)->VelocityAt(&car->m_point);
        float j = Func_106720((CImpulseBody *) car, &car->m_normal, &car->m_point, &v, car->m_restitution, &imp);
        if (j > 0.0f) {
            ((CCarEntity *) car)->ApplyForce(imp, car->m_point);
            car->m_194 = j;
            car->m_213 = true;
        } else {
            car->m_194 = 0.0f;
        }
        CVec4 slide = Vec4Sub(v, car->m_normal * v.Dot(car->m_normal)) * car->m_mass * -0.5f;
        if (slide.Dot(slide) > 1.0f) {
            car->m_force += slide;
            ((CCarEntity *) car)->TorqueAt(tq, car->m_point, slide);
            car->m_torque += tq;
        } else {
            CVec4 d = car->m_vel * 0.95f;
            car->m_vel.x = d.x;
            car->m_vel.y = d.y;
            car->m_vel.z = d.z;
            car->m_vel.w *= 0.95f;
        }
        car->m_E0 *= 0.99f;
        if (car->m_spin.Dot(car->m_spin) < 1.0f) {
            if (car->m_vel.w < 1.0f) {
                car->m_20E = true;
            }
        }
    }
}

// FUNCTION: 0x00107e90
// Projects an oriented box onto `axis` and returns the covered interval [*outMin, *outMax].
void Func_107E90(const CMatrix *box, const CVec4 *axis, float *outMin, float *outMax)
{
    const CBoxView *view = (const CBoxView *)box;
    CVec4 proj;
    proj.x = axis->Dot(view->m_axis[0]);
    proj.y = axis->Dot(view->m_axis[1]);
    proj.z = axis->Dot(view->m_axis[2]);
    proj = AbsOf(proj) * view->m_half;
    float radius = proj.z + proj.y + proj.x;
    float centre = view->m_centre.Dot(*axis);
    *outMin = centre - radius;
    *outMax = centre + radius;
}

// R^T of a rotation's 3x3 part, built lane by lane (0x109560 inlines it and copies the result out).
static __forceinline CMat3 Mat3Transposed(const CMat3 &r)
{
    CMat3 rt;
    rt.row[0].x = r.row[0].x; rt.row[0].y = r.row[1].x; rt.row[0].z = r.row[2].x;
    rt.row[1].x = r.row[0].y; rt.row[1].y = r.row[1].y; rt.row[1].z = r.row[2].y;
    rt.row[2].x = r.row[0].z; rt.row[2].y = r.row[1].z; rt.row[2].z = r.row[2].z;
    return rt;
}

// What 0x109560 reads and writes of the vehicle's rigid body (the CVtCar/CCarEntity layout, one struct).
struct CRigidBody
{
    char     pad00[0x10];
    CMat3    m_local;           // +0x10 body-space inverse inertia
    CMat3    m_invInertia;      // +0x40 world-space inverse inertia (R * local * R^T)
    CMatrix  m_70;              // +0x70 copy of the world matrix
    CVec4    m_vel;             // +0xB0 (w lane = speed)
    CVec4    m_up;              // +0xC0
    CVec4    m_w;               // +0xD0 angular velocity
    CVec4    m_L;               // +0xE0 angular momentum
    CVec4    m_impulse;         // +0xF0
    CVec4    m_angImpulse;      // +0x100
    CVec4    m_force;           // +0x110
    CVec4    m_torque;          // +0x120
    CVec4    m_shift;           // +0x130
    char     pad140[0x194 - 0x140];
    float    m_194;             // +0x194
    int      m_198;             // +0x198
    char     pad19C[0x1F0 - 0x19C];
    float    m_mass;            // +0x1F0
    float    m_arm;             // +0x1F4 offset of the force point along the up row
    char     pad1F8[0x204 - 0x1F8];
    CMatrix *m_matrix;          // +0x204
    char     pad208[0x20E - 0x208];
    char     m_20E;             // +0x20E
    char     pad20F;
    char     m_210;             // +0x210
    char     m_211;             // +0x211
    char     m_212;             // +0x212
    char     m_213;             // +0x213
    char     pad214;
    char     m_215;             // +0x215
};
extern CVec4 g_gravity4;                // 0x0040A8A0 (0, -20, 0, 0) in .data
// 0x000FF270 CMatrix::Orthonormalise (core/matrix.h; this=ESI; src/net/C_vt_003AC6E8.cpp)

// FUNCTION: 0x00109560 ?Func_109560@CVehicleBaseView@@UAEXM@Z
// i4v 6 -> MATCH: Mat3Mul's parameter order is (out, rhs, lhs): with the right-hand matrix before the left one the
// copy's address is taken first and pushed after the lhs address (`lea ecx; lea edx; push ecx`).
// (older notes, superseded: esc579 SKIP CLASS (scheduler latency fill, RULES.md esc579): forceinline wrappers with (out,rhs,lhs)/(lhs,out,rhs)/(rhs,lhs,out) params, comma lhs, this-based lhs, const CMat3 * lhs, rt written in place from `CMat3 c(rt)`, `true && this`, by-value result read: all 6 (71 for the read); permuter 525 variants 6; body shape and call set-up agree through the whole step but the allocation differs: the game keeps this in EBX (ours EDI), stores the dt splat to [esp+0x80..] and pushes &force before building the force point, frame 0xE4 vs 0xD8 (the game keeps the g copy at [esp+0x30], s at [esp+0x20], the torque out at [esp+0x70], and the rotation temporaries at different slots); tried: CONV_STACK(dt), dt/s/g locals order; esc275: now score 8, only the first Mat3Mul's `push ecx` (game after `lea edx,[ebx+0x10]`, ours before); tried: named rt copy (8), lhs reference (8), result assigned straight into m_invInertia (71), copy-assign (172), a local Transposed() helper returning CMat3 (131-275); esc284: `const CMat3 &rc = CMat3(rt)` (8); the game's 13 other Mat3Mul sites all push first, only this one (copy-temp rhs) fills; esc325: the forceinline Mat3Transposed(r) return copy as the argument (8, same push), `rt = Mat3Mul(m_local, rt)` (235), a by-value CMat3 helper parameter is illegal (C2719 align 16); the game's copy source [esp+0x40] is also the result slot, so rt and t share one slot; esc335: the game reads 1.0 from 0x3B168C in all three places, so the `1.0f / Sqrt` is g_k3B168C[0] too (8 -> 6, foldaudit SPLIT row gone; only the push ecx left); f2c: the transpose is now the Mat3Transposed(r) helper's by-value result (same 6, no hand-built rt + CMat3(rt) copy); an out-pointer helper `*Mat3TransposeTo(&rt, r)` as the argument changes the whole allocation (170: this in EDI, a zero register in EBX); the game's order is `lea ecx,[tmp]; lea edx,[ebx+0x10]; push ecx`, so its lhs address is computed between taking the copy's address and pushing it)
// One integration step of the rigid body: gravity and the accumulated impulses become force and torque,
// the velocity (clamped to 120 m/s) and the angular velocity move the position and rotate the matrix rows,
// the world inverse inertia R*I*R^T is rebuilt, and the matrix copy and the velocity are re-published.
// esc681: the function is the rigid-body base's own virtual slot 0 (vehiclesim.h CVehicleBaseView); this is its
// body, a forceinline member of the struct that has the fields.
void CVehicleBaseView::Func_109560(float dt)
{
    CONV_STACK(dt);
    ((CVehicle *)this)->IntegrateStep(dt);
}
__forceinline void CVehicle::IntegrateStep(float dt)
{
    CRigidBody *b = (CRigidBody *)this;
    CVec4 g = g_gravity4;
    CVec4 dtv;
    dtv.x = dt;
    dtv.y = dt;
    dtv.z = dt;
    if (b->m_211)
        b->m_20E = 0;
    CVec4 s;
    s.x = g_k3B168C[0];
    s.y = b->m_mass;
    s.z = g_k3B168C[0];
    g *= s;
    if (!b->m_210 && b->m_215 != 6) {
        b->m_impulse.v = _mm_add_ps(b->m_impulse.v, g.v);
    } else {
        CMatrix *mat = b->m_matrix;
        __m128 pos = mat->row[3].v;
        __m128 up = mat->row[1].v;
        float arm = b->m_arm;
        CVec4 point;
        point.v = _mm_add_ps(_mm_mul_ps(up, _mm_load1_ps(&arm)), pos);
        ((CCarEntity *)b)->ApplyImpulse(g, point);
    }
    if (b->m_20E) {
        b->m_w.v = _mm_setzero_ps();
        b->m_L.v = _mm_setzero_ps();
        float *vel0 = &b->m_vel.x;
        vel0[0] = 0.0f;
        vel0[1] = 0.0f;
        vel0[2] = 0.0f;
        vel0[3] = 0.0f;
        b->m_up = b->m_matrix->row[2];
        b->m_impulse.v = _mm_setzero_ps();
        b->m_angImpulse.v = _mm_setzero_ps();
        b->m_force.v = _mm_setzero_ps();
        b->m_torque.v = _mm_setzero_ps();
        b->m_shift.v = _mm_setzero_ps();
        b->m_194 = 0.0f;
        b->m_198 = 0;
        b->m_212 = 0;
        b->m_213 = 0;
    }
    b->m_force += CVec4(_mm_mul_ps(b->m_impulse.v, dtv.v));
    CVec4 da;
    da.v = _mm_mul_ps(b->m_angImpulse.v, dtv.v);
    CVec4 zero(_mm_setzero_ps());
    b->m_impulse = zero;
    b->m_torque += da;
    float mass = b->m_mass;
    CVec4 sum;
    sum.v = _mm_add_ps(b->m_vel.v, _mm_div_ps(b->m_force.v, _mm_load1_ps(&mass)));
    b->m_angImpulse = zero;
    b->m_vel.x = sum.x;
    b->m_vel.y = sum.y;
    b->m_vel.z = sum.z;
    CVec4 v;
    v.v = b->m_vel.v;
    b->m_force = zero;
    if (v.y > 120.0f) {
        b->m_vel.x = v.x;
        b->m_vel.y = 120.0f;
        b->m_vel.z = v.z;
    }
    b->m_L += b->m_torque;
    b->m_torque = zero;
    float x = b->m_L.x, y = b->m_L.y, z = b->m_L.z;
    __m128 pz = _mm_mul_ps(b->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(b->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(b->m_invInertia.row[0].v, _mm_load1_ps(&x));
    b->m_w = Vec4Add(CVec4(_mm_add_ps(px, py)), CVec4(pz));
    float len2 = b->m_w.Dot(b->m_w);
    if (len2 > 10000.0f) {
        b->m_w.Normalise();
        float k = (g_k3B168C[0] / Sqrt(len2)) * 100.0f;
        b->m_w *= k;
        b->m_L *= 0.95f;
    }
    b->m_matrix->row[3] += CVec4(_mm_mul_ps(b->m_vel.v, dtv.v));
    CMatrix *m = b->m_matrix;
    CVec4 w;
    w.v = _mm_mul_ps(b->m_w.v, dtv.v);
    m->row[2].v = _mm_sub_ps(m->row[2].v, Vec4Cross(m->row[2], w).v);
    m->row[1].v = _mm_sub_ps(m->row[1].v, Vec4Cross(m->row[1], w).v);
    m->row[0].v = _mm_sub_ps(m->row[0].v, Vec4Cross(m->row[0], w).v);
    m->Orthonormalise();
    m->row[3].v = _mm_add_ps(m->row[3].v, b->m_shift.v);
    b->m_shift = zero;
    CMat3 r;
    r = *(const CMat3 *)m;
    CMat3 t;
    // f2c tried Mat3Transposed(r) here (same score 6), but in ltcgfull it cost the MATCH of Mat3Transpose
    // 0x108F90 (one more call site of the out-of-line helper): keep the transpose written out.
    CMat3 rt;
    rt.row[0].x = r.row[0].x; rt.row[0].y = r.row[1].x; rt.row[0].z = r.row[2].x;
    rt.row[1].x = r.row[0].y; rt.row[1].y = r.row[1].y; rt.row[1].z = r.row[2].y;
    rt.row[2].x = r.row[0].z; rt.row[2].y = r.row[1].z; rt.row[2].z = r.row[2].z;
    Mat3Mul(&t, CMat3(rt), b->m_local);
    b->m_invInertia = t;
    CMat3 t2;
    Mat3Mul(&t2, b->m_invInertia, r);
    b->m_invInertia = t2;
    b->m_70 = *b->m_matrix;
    NormaliseLook(&b->m_70);
    CVec4 vel;
    vel.v = b->m_vel.v;
    SetVelocity(vel);
}

// FUNCTION: 0x00109bb0
// esc390 (42 -> MATCH, the SetPartInertia 0x121F80 form): inv.x/inv.y in a CVec4 local, iz a float, squares
// zz, yy, then xx after inv.x. The CVec4 member stores pin the a-first evaluation order that plain float
// locals lose (esc332: those statements are canonicalised and LTCG computes the stack argument first).
void CVehicle::Func_109BB0()
{
    CVehicleBox *v = (CVehicleBox *) this;
    float hx = MaxF(v->m_1d0, 0.0f - v->m_1e0);
    float hy = MaxF(v->m_1d4, 0.0f - v->m_1e4);
    float hz = MaxF(v->m_1d8, 0.0f - v->m_1e8);
    float zz = hz * hz, yy = hy * hy;
    CVec4 inv;                          // esc390: as SetPartInertia 0x121F80
    inv.x = 1.0f / ((yy + zz) * v->m_1f0 * 0.5f);
    float xx = hx * hx;
    inv.y = 1.0f / ((xx + zz) * v->m_1f0 * 0.5f);
    float iz = 1.0f / ((xx + yy) * v->m_1f0 * 0.5f);
    Func_109190(inv.x, inv.y, iz);
}

// The pool's -0.001f, read through an incomplete array (esc240; esc245): as a literal LTCG hoists -2 and
// 2.0 and reloads -0.001 per axis (score 69); 2.0f and 0.001f through arrays too are worse (88).
extern const float g_k3B1A54[];         // 0x003B1A54  -0.001f

// FUNCTION: 0x00108240
// Moves the box centre to the face/edge side of the box that point `in` lies on, per axis
// (written to `res`), and fills `out6` with the (min, max) offsets of each axis' limit.
CVec4 *Func_108240(const CBoxLimits *box, float *out6, CVec4 *res, const CVec4 *in)
{
    CONV_STACK(res);
    const __m128 axisX = box->m_frame.row[0].v;
    const __m128 axisY = box->m_frame.row[1].v;
    const __m128 axisZ = box->m_frame.row[2].v;
    CVec4 pos;
    pos = box->m_frame.row[3];
    float dotX = in->Dot(box->m_frame.row[0]);
    float dotY = in->Dot(box->m_frame.row[1]);
    const float minusTwo = -2.0f;
    float dotZ = in->Dot(box->m_frame.row[2]);
    const float lowEdge = g_k3B1A54[0];
    if (dotX < lowEdge) {
        pos += CVec4(axisX) * box->m_limit[0];
        out6[0] = box->m_limit[0] * minusTwo;
        out6[1] = 0.0f;
    } else {
        if (dotX > 0.001f) {
            pos -= CVec4(axisX) * box->m_limit[0];
            out6[0] = 0.0f;
            out6[1] = box->m_limit[0] * 2.0f;
        } else {
            out6[0] = 0.0f - box->m_limit[0];
            out6[1] = box->m_limit[0];
        }
    }
    if (dotY < lowEdge) {
        pos += CVec4(axisY) * box->m_limit[1];
        out6[2] = box->m_limit[1] * minusTwo;
        out6[3] = 0.0f;
    } else {
        if (dotY > 0.001f) {
            pos -= CVec4(axisY) * box->m_limit[1];
            out6[2] = 0.0f;
            out6[3] = box->m_limit[1] * 2.0f;
        } else {
            out6[2] = 0.0f - box->m_limit[1];
            out6[3] = box->m_limit[1];
        }
    }
    if (dotZ < lowEdge) {
        pos += CVec4(axisZ) * box->m_limit[2];
        out6[4] = box->m_limit[2] * minusTwo;
        out6[5] = 0.0f;
    } else {
        if (dotZ > 0.001f) {
            pos -= CVec4(axisZ) * box->m_limit[2];
            out6[4] = 0.0f;
            out6[5] = box->m_limit[2] * 2.0f;
        } else {
            out6[4] = 0.0f - box->m_limit[2];
            out6[5] = box->m_limit[2];
        }
    }
    memcpy(res, &pos, sizeof(CVec4));
    return res;
}

// ---- 0x109270: resets the physical body part of a rumble slot / crash object (this on the stack, ret 4) ----
// The layout is the first 0x219 bytes shared by CRumbleSlot (playercarrumble.cpp), CRumbleSlotB and CCrashObj.
struct CBodyReset
{
    char          pad00[0x10];
    CMat3         m_local;              // +0x10 inertia tensor
    CMat3         m_world;              // +0x40 world-space tensor
    CVec4         m_70, m_80, m_90, m_a0;   // +0x70 unit axes X, Y, Z and the origin
    float         m_b0, m_b4, m_b8, m_bc, m_c0, m_c4, m_c8;     // +0xB0
    CVec4         m_d0[7];              // +0xD0
    float         m_140, m_144, m_148;  // +0x140
    CVec4         m_150;                // +0x150
    CVec4         m_160;                // +0x160 (the 0x60 bytes +0x160..+0x1BF are cleared)
    CVec4         m_170;                // +0x170
    char          pad180[0x190 - 0x180];
    unsigned short m_190;               // +0x190
    char          pad192[2];
    float         m_194;                // +0x194
    int           m_198;                // +0x198
    char          pad19c[0x1c0 - 0x19c];
    float         m_1c0, m_1c4, m_1c8, m_1cc;   // +0x1C0
    CVec4         m_1d0, m_1e0;         // +0x1D0
    float         m_1f0, m_1f4, m_1f8, m_1fc;   // +0x1F0
    CRumbleHead  *m_200;                // +0x200
    int           m_204, m_208;         // +0x204
    char          m_20c, m_20d, m_20e, m_20f, m_210, m_211, m_212, m_213, m_214;
    char          pad215;
    char          m_216, m_217, m_218;  // +0x216
};
typedef char CheckOff_BodyReset[offsetof(CBodyReset, m_218) == 0x218 ? 1 : -1];
typedef char CheckOff_BodyReset2[offsetof(CBodyReset, m_1f0) == 0x1f0 && offsetof(CBodyReset, m_160) == 0x160 ? 1 : -1];

// FUNCTION: 0x00109270
// esc631 7 -> MATCH: m_1e0/m_1d0 written as `.v = zero4.v` (a CVec4::operator= store pins the epilogue pops below it).
// History: esc626 14 -> 7: m_150 back in source order and m_20c/m_208 through `char *` / `int *` slots after it (esc622's int-slot rule; storescan --mode intfloat); left: `pop edi` after the m_1e0/m_1d0 stores (game before); esc225: 73 -> 14 by making Mat3Mul a COMDAT (`inline __declspec(noinline)`, the callers reload 0.0/1.0 after it like the game) and writing m_20c/m_208 before m_150; left: 4 moved rows, the m_150 movaps after the two integer stores and `pop edi` after the m_1e0/m_1d0 stores (game: source order, pop first); tried before: for-loop vs unrolled zero stores (loop became an int copy loop), local zero4 vector; esc225: m_208 before m_20c (19); best score 14
bool __stdcall Func_109270(CRumbleSlot *slot)
{
    CBodyReset *s = (CBodyReset *)slot;
    CMat3 r;
    memset(&r, 0, sizeof(CMat3));
    memset(&s->m_local, 0, sizeof(CMat3));
    memset(&s->m_world, 0, sizeof(CMat3));
    CMat3 id;
    id.row[0].x = 1.0f; id.row[0].y = 0.0f; id.row[0].z = 0.0f;
    id.row[1].x = 0.0f; id.row[1].y = 1.0f; id.row[1].z = 0.0f;
    id.row[2].x = 0.0f; id.row[2].y = 0.0f; id.row[2].z = 1.0f;
    r.row[0].x = 1.0f; r.row[0].y = 0.0f; r.row[0].z = 0.0f;
    r.row[1].x = 0.0f; r.row[1].y = 1.0f; r.row[1].z = 0.0f;
    r.row[2].x = 0.0f; r.row[2].y = 0.0f; r.row[2].z = 1.0f;
    CMat3 rt(id);
    CMat3 t;
    Mat3Mul(&t, rt, s->m_local);
    s->m_world = t;
    CMat3 t2;
    Mat3Mul(&t2, s->m_world, r);
    s->m_world = t2;
    s->m_200->m_0 = 0;
    s->m_70 = g_vecX;
    s->m_80 = g_vecY;
    s->m_90 = g_vecZ;
    s->m_a0 = g_vecOrigin;
    s->m_b0 = 0.0f;
    s->m_b4 = 0.0f;
    s->m_b8 = 0.0f;
    s->m_bc = 0.0f;
    s->m_c0 = 0.0f;
    s->m_c4 = 0.0f;
    s->m_c8 = 1.0f;
    CVec4 zero4(_mm_setzero_ps());
    s->m_d0[0] = zero4;
    s->m_d0[1] = zero4;
    s->m_d0[2] = zero4;
    s->m_d0[3] = zero4;
    s->m_d0[4] = zero4;
    s->m_d0[5] = zero4;
    s->m_d0[6] = zero4;
    s->m_144 = 0.0f;
    s->m_148 = 0.0f;
    s->m_140 = 1.0f;
    s->m_204 = 0;
    memset(&s->m_160, 0, 0x60);
    s->m_194 = 0.0f;
    s->m_160 = zero4;
    s->m_170 = zero4;
    s->m_190 = 0;
    s->m_198 = 0;
    s->m_150 = zero4;
    char *b20c = &s->m_20c;
    *b20c = 0;
    int *p208 = &s->m_208;
    *p208 = 0;
    s->m_1c0 = 0.0f;
    s->m_1c4 = 0.0f;
    s->m_1c8 = 0.0f;
    s->m_1cc = 0.0f;
    s->m_1f4 = 0.0f;
    s->m_1f8 = 0.1f;
    s->m_1e0.v = zero4.v;               // esc631: a plain __m128 store; CVec4::operator= keeps `pop edi` below it
    s->m_1d0.v = zero4.v;
    s->m_20d = 0;
    s->m_20e = 0;
    s->m_20f = 0;
    s->m_210 = 0;
    s->m_211 = 0;
    s->m_212 = 0;
    s->m_213 = 0;
    s->m_214 = 0;
    s->m_1f0 = 1.0f;
    s->m_1fc = -0.75f;
    s->m_216 = 0;
    s->m_217 = 0;
    s->m_218 = -1;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
char g_contactLock;                                      // 0x00478A30
CRumbleHead g_rumbleHead;                                // 0x005A3AA0
char g_rumblePoolA[6144];                                // 0x005A3AB0
// ==== end of data ====
