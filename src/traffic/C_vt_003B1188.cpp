// Traffic-TU car helpers (config/tu_split.csv tu 382, 0x121BC0-0x127080): matrix and torque
// helpers, part detachment. Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fadelevel.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/c_vt_003b1188.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "core/matrix.h"                    // TransformPointsInline: the game inlines the SSE asm transform
#include "core/basis.h"                     // LookBasisCall / MakeBasisCall

// The file's own constants, in the game's order (row 377 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTrailerMaxAngle  = 15.0f;
const float krTrailerAngleStep = 8.0f;
const float krTrailerUp        = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants377(float r) { return r * krTrailerMaxAngle + r * krTrailerAngleStep; }

// FUNCTION: 0x00121bc0
CMatrix MakeMatrix(const CVec4 &fwd, const CVec4 &pos, const CVec4 &up)
{
    CONV_STACK_ASM(fwd);
    CMatrix m = LookAt(fwd, up);
    m.row[3] = pos;
    return m;
}

// The cross products are open-coded: inline_depth(0) keeps the out-of-line CVec4::Normalise (0x11640)
// call but would also stop the header inlines.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

#pragma inline_depth(0)
// The hidden return slot arrives in EBX only because every caller reaches it through the forwarding
// MakeBasisCall wrapper (core/basis.h, esc44/esc232); a direct call from a caller holding the CMatrix result
// temporary pushes it.
// FUNCTION: 0x00121c00
CMatrix MakeBasis(const CVec4 &a, const CVec4 &b)
{
    CMatrix m;
    m.row[0].v = a.v;
    m.row[1].v = b.v;
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    m.row[2].Normalise();
    CROSS(m.row[1].v, m.row[2].v, m.row[0].v);
    return m;
}
#pragma inline_depth()

// FUNCTION: 0x00122090
void CBodyView::AddTorqueAt(const CVec4 &point, const CVec4 &force)
{
    CVec4 r = Vec4Sub(point, m_matrix->row[3]);
    CVec4 t = Vec4Cross(r, force);
    m_torque = Vec4Add(m_torque, t);
}

// FUNCTION: 0x00121eb0
// esc368: Mat3Mul is an out-pointer API: one named t for both products, read back through the returned
// pointer, gives the game's single result slot (frame 0x9c); the row[2].x zero through the second copy
// (row2) puts the b store before it.
void CInertiaView::Init(float a, float b, float c)
{
    // stores through row-pointer copies: the game loads m_basis only after the diagonal stores
    CVec4 *c1;
    CVec4 *c0;
    c0 = c1 = m_local.row;
    c0[0].x = a;
    c0[0].y = 0.0f;
    c0[0].z = 0.0f;
    c0[1].x = 0.0f;
    c0[1].z = 0.0f;
    c1[1].y = b;
    CVec4 *row = c1;
    CVec4 *row2 = row;
    row2[2].x = 0.0f;
    row2[2].y = 0.0f;
    CMat3 rt;
    c1[2].z = c;
    CMat3 r;
    rt = r = *m_basis;
    Mat3Transpose(&rt);
    CMat3 t;
    m_world = *Mat3Mul(&t, rt, m_local);
    m_world = *Mat3Mul(&t, m_world, r);
}

// FUNCTION: 0x00121c90
void CWheelRec::Reset()
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    memset(this, 0, sizeof(*this));
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    m_00 = zero;
    m_10 = zero;
    m_20 = up;
    m_30.v = _mm_setzero_ps();
    m_40.v = _mm_setzero_ps();
    m_54 = 0.0f;
    m_58 = 0.0f;
    m_5C = 0.0f;
    m_60 = 0.0f;
    m_64 = 0.0f;
    m_68 = 0.0f;
    m_78 = 0;
    m_A0 = 0;
    m_A1 = 0;
    m_A2 = 0;
    m_A4 = 0;
    m_A5 = 0;
    m_A6 = 0;
    m_A7 = 0;
    m_90 = 0;
    m_94 = -krTrailerUp;
    m_B0 = 0;
    m_B2 = 0;
    m_B3 = 0;
    m_B4 = 0;
    m_74 = 0.0f;
}

// FUNCTION: 0x00122c20
CTrailState *__stdcall CopyTrailState(CTrailState *dst, const CTrailState *src)
{
    dst->m_hdr = src->m_hdr;
    for (int i = 0; i < 40; i++)
        dst->m_a[i] = src->m_a[i];
    for (int i = 0; i < 40; i++)
        dst->m_b[i] = src->m_b[i];
    for (int i = 0; i < 22; i++)
        dst->m_c[i] = src->m_c[i];
    for (int i = 0; i < 60; i++)
        dst->m_d[i] = src->m_d[i];
    for (int i = 0; i < 22; i++)
        dst->m_e[i] = src->m_e[i];
    return dst;
}

// ---- The car physics set-up reached from ResetEntityTable / InitRacerSlot (MVP round 13 drafts, matched in
// round M8). Offsets are raw. ----
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
struct CRumbleSlot;
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270 (src/vehicle/C_vt_003B1108.cpp)
template <class T> static inline T &CarField(void *p, int off) { return *(T *)((char *)p + off); }
#include "vehicle/contactstore.h"       // g_rumbleHead 0x005A3AA0
#include "core/vec4init.h"
extern CVec4F g_vecZero4A3830;          // 0x004A3830 (zero vector)

static inline void Mat3SetIdentity(CMat3 &m)
{
    m.row[0].x = 1.0f; m.row[0].y = 0.0f; m.row[0].z = 0.0f;
    m.row[1].x = 0.0f; m.row[1].y = 1.0f; m.row[1].z = 0.0f;
    m.row[2].x = 0.0f; m.row[2].y = 0.0f; m.row[2].z = 1.0f;
}

// FUNCTION: 0x00121d70
// Resets one part record (0xC0 bytes at car+0xCE0): the world tensor from the identity, the mass 260.
int __stdcall ResetPartRecord(CInertiaView *rec)
{
    CONV_STACK(rec);
    CMat3 a;
    Mat3SetIdentity(a);
    CMat3 b;
    Mat3SetIdentity(b);
    CMat3 at = a;
    CMat3 t;
    Mat3Mul(&t, at, rec->m_local);
    rec->m_world = t;
    CMat3 t2;
    Mat3Mul(&t2, rec->m_world, b);
    rec->m_world = t2;
    char *r = (char *)rec;
    CVec4 *v = (CVec4 *)(r + 0x60);
    v[0].v = _mm_setzero_ps();
    v[1].v = _mm_setzero_ps();
    v[2].v = _mm_setzero_ps();
    v[3].v = _mm_setzero_ps();
    v[4].v = _mm_setzero_ps();
    CarField<float>(r, 0xB0) = 0.0f;
    CarField<float>(r, 0xB4) = 260.0f;
    CarField<int>(r, 0xB8) = 0;
    CarField<int>(r, 0xBC) = 0;
    return 0;
}

// FUNCTION: 0x00121f80
// esc390 (45 -> MATCH): the first two inverse inertias go into a CVec4 local (that is the `and esp,-16`, no
// dead CVec4), the third is a plain float, and the squares are z2, y2, then x2 after inv.x: the CVec4 member
// stores fix the a, b, c evaluation order (plain locals let LTCG compute the stack argument c first), and
// the square order sets the MaxF result slots (x/y/z at +0x1C/+0x18/+0x14). All-CVec4 inv.x/y/z: 40.
// The part's inverse inertia from its box (min at +0, max at +0x10) and mass (+0xB4).
void SetPartInertia(CInertiaView *rec, const float *box)
{
    float hx = MaxF(box[0], 0.0f - box[4]);
    float hy = MaxF(box[1], 0.0f - box[5]);
    float hz = MaxF(box[2], 0.0f - box[6]);
    float z2 = hz * hz, y2 = hy * hy;
    CVec4 inv;                          // esc390: the first two results in a CVec4 (its `and esp`)
    inv.x = 1.0f / ((y2 + z2) * CarField<float>(rec, 0xB4) * 0.5f);
    float x2 = hx * hx;
    inv.y = 1.0f / ((x2 + z2) * CarField<float>(rec, 0xB4) * 0.5f);
    float c = 1.0f / ((x2 + y2) * CarField<float>(rec, 0xB4) * 0.5f);
    rec->Init(inv.x, inv.y, c);
}

// FUNCTION: 0x001220f0
// The contact impulse of a part body (part=EAX, n=ECX, ret 0x10; j in XMM0): j = -(1 + e)(n.v) / (1/mass +
// n.((I^-1 (r x n)) x r)), r = point - the part position, I^-1 the world tensor rows +0x30, mass +0xB4;
// out = n * |j|. The part-body twin of Func_106720 (src/vehicle/C_vt_003B1108.cpp).
float __stdcall PartContactImpulse(CInertiaView *part, const CVec4 *n, const CVec4 *point, const CVec4 *v, float e,
                                   CVec4 *out)
{
    __m128 nv = n->v;                   // n stays in XMM1 for the final scale
    float vn = n->Dot(*v);
    CVec4 r = Vec4Sub(*point, ((const CMatrix *)part->m_basis)->row[3]);
    CVec4 rxn = Vec4Cross(r, *n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(part->m_world.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(part->m_world.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(part->m_world.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    float denom = 1.0f / CarField<float>(part, 0xB4) + Vec4Cross(w, r).Dot(*n);
    float num = (e + 1.0f) * vn;
    float j = (0.0f - num) / denom;
    float aj = fabsf(j);                // the x87 intrinsic (scheduled into), not the asm Abs
    out->v = _mm_mul_ps(nv, _mm_load1_ps(&aj));
    return j;
}

// m5s (7 forms, 11 holds): BLOCK_BORDER before the +0x1160 group, the record loop or the +0x1169 store, with the game's store order 36-44, with
// this one 30: the three constants are then loaded after the zero stores.
// FUNCTION: 0x00122500
// Matches since m8s: the stores in the game's order with three BLOCK_BORDERs, the three constants read volatile (each border and
// each volatile read is needed). The notes below are from before. (3 moved stores:`+0x1352 = 1` comes out first (game: just before +0x1160) and +0x1164 after the +0xCA0 records (game: before +0x1168); the +0xCA0 records as a 2-trip loop + the +0x1164 store after them keep the game's XMM numbers; writing +0x1352 first fixed the constant load order (15 -> 11); tried: +0x1352 at every tail position (before the loop 7, after it 18), +0x1164 at every position with +0x1352 first/after the call, zero in the record loop, float-array/struct views, flat stores; suspect: +0x1352/+0x1164 belong to a different store group (inline helper or other object view); esc156: a second driver site (the game's four all pass car = ESI, no constants): unchanged; esc278: +0x1352 just before +0x1160 (15) or before the record loop (13), plain source order with +0x1164 after +0xCB0 (34), chained `x1164 = xCB0 = xCA0 = 0.0f` (right-to-left gives the game's CA0, CB0, 1164 store order, but the zero's XMM0 is then reused for 0.2 and the three constants shift down: 34); the game keeps 0.2/60000/5000 in XMM1-3, loaded before the zero stores; best score 11)
// First-time set-up of a car's physics body (car=ESI; boot, from Func_110280 / ResetNetState): the shared
// rumble head at +0x200, the body reset, six default wheels and the inertia defaults.
// esc326 class: store scheduling (+0x1352 and +0x1164 placement vs the hoisted XMM constant loads); not retried.
// f38d (11, unchanged): +0x1352 just before +0x1160 with the rest as below 15 (the immediate store sinks behind
// the four BL stores and the three constant loads lose their hoist); the game's store order written out 34; the
// zero stores as a 2-trip loop before +0x1164 28; ONE record loop with the zero store inside (first, last, or
// ascending offsets), +0x1164 / +0x1168 after it 23-25 (19 with +0x1352 first): the unrolled stores keep their
// per-record order, so the game's CA0, CB0 pair is not one loop over whole records. The XMM numbers need the zero
// live at the 0.2 load (zero XMM0, 0.2 XMM1, 60000 XMM2, 5000 XMM3), which only a +0x1164 store after the record
// stores gives; the game then has that store ahead of them.
void Func_122500(CVehicle *car)
{
    char *c = (char *)car;
    CarField<char>(c, 0x215) = 0;
    CarField<int>(c, 0x204) = 0;
    CarField<CRumbleHead *>(c, 0x200) = &g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    Func_109270((CRumbleSlot *)car);
    // The six wheels at +0x820 (0xC0 each) and their damage slots at +0xCC8. m8s: the first and the last wheel are written
    // out, so the border (load of 29.0) and the constants of the +0xCA0 records can stand between their stores, as in the game.
    CarField<float>(c, 0x88C) = 1.0f;
    CarField<float>(c, 0x890) = 1.0f;
    BLOCK_BORDER(wheel0)
    CarField<float>(c, 0x870) = 29.0f;
    CarField<int>(c, 0xCC8) = 0;
    for (int i = 1; i < 5; i++) {
        char *w = c + 0x820 + i * 0xC0;
        CarField<float>(w, 0x6C) = 1.0f;
        CarField<float>(w, 0x70) = 1.0f;
        CarField<float>(w, 0x50) = 29.0f;
        CarField<int>(c, 0xCC8 + i * 4) = 0;
    }
    CarField<float>(c, 0xC4C) = 1.0f;
    CarField<float>(c, 0xC50) = 1.0f;
    __m128 zero = _mm_setzero_ps();
    BLOCK_BORDER(limits)
    // Volatile reads: the loads stay where they are written (XMM2, XMM3, XMM1); as literals or plain reads they sink (12-14).
    float limitB = *(const MATCH_VOLATILE float *)&g_k3B174C;       // 60000
    float limitC = *(const MATCH_VOLATILE float *)&g_k3A3408;       // 5000
    CarField<float>(c, 0xC30) = 29.0f;
    float limitA = *(const MATCH_VOLATILE float *)&g_k3A69B4;       // 0.2
    CarField<int>(c, 0xCDC) = 0;
    CarField<char>(c, 0x1169) = 0;
    CarField<char>(c, 0x116A) = 0;
    _mm_store_ss(&CarField<float>(c, 0xCA0), zero);
    _mm_store_ss(&CarField<float>(c, 0xCB0), zero);
    _mm_store_ss(&CarField<float>(c, 0x1164), zero);
    CarField<char>(c, 0x1168) = 0;
    CarField<float>(c, 0xCAC) = limitA;
    CarField<float>(c, 0xCA8) = limitB;
    CarField<float>(c, 0xCA4) = limitC;
    CarField<float>(c, 0xCBC) = limitA;
    CarField<float>(c, 0xCB8) = limitB;
    CarField<float>(c, 0xCB4) = limitC;
    CarField<char>(c, 0x1352) = 1;
    BLOCK_BORDER(state)
    CarField<char>(c, 0x1160) = 0;
    CarField<char>(c, 0x238) = 0;
    CarField<char>(c, 0x239) = 0;
    CarField<char>(c, 0x23A) = 0;
    CarField<char>(c, 0x20C) = 2;
    CarField<char *>(c, 0x208) = c + 0x220;
    CarField<CVec4>(c, 0x1E0) = g_vecZero4A3830;
    CarField<CVec4>(c, 0x1D0) = g_vecZero4A3830;
    CarField<float>(c, 0x1C0) = g_vecZero4A3830.x;
    CarField<float>(c, 0x1C4) = g_vecZero4A3830.y;
    CarField<float>(c, 0x1C8) = g_vecZero4A3830.z;
    CarField<float>(c, 0x1CC) = 2.0f;
}

// FUNCTION: 0x00122710
// Clears a car's physics state (car=ESI; wheels, parts, contacts) before its set-up. Returns Func_109270's
// result (the caller 0x110420 ignores it).
bool Func_122710(CVehicle *car)
{
    char *c = (char *)car;
    bool ok = Func_109270((CRumbleSlot *)car);
    if (ok) {
        memset(c + 0x220, 0, 0x180 * 4);
        memset(c + 0x820, 0, 0x120 * 4);
        memset(c + 0xCA0, 0, 0x20);
        CarField<int>(c, 0xCC0) = 0;
        CarField<int>(c, 0xCC4) = 0;
        memset(c + 0xCC8, 0, 0x18);
        memset(c + 0xCE0, 0, 0x120 * 4);
        CarField<float>(c, 0x1164) = 0.0f;
        CarField<short>(c, 0x1160) = 0;
        CarField<char>(c, 0x1168) = 0;
        CarField<char>(c, 0x1169) = 0;
        CarField<char>(c, 0x116A) = 0;
        CarField<char>(c, 0x116B) = 0;
        CarField<float>(c, 0x116C) = 9999.0f;
        memset(c + 0x1170, 0, 0x40);
        memset(c + 0x11B0, 0, 0x20);
        memset(c + 0x11D0, 0, 0x180);
        CarField<char *>(c, 0x208) = c + 0x220;
        CarField<char>(c, 0x1350) = 0;
        CarField<char>(c, 0x1351) = 0;
        CarField<char>(c, 0x20C) = 2;
        CarField<char>(c, 0x1353) = 0;
        CarField<char>(c, 0x1354) = 0;
    }
    return ok;
}

// ---- Round 13 draft, harness-visible since p561 (the driver links with /FORCE:UNRESOLVED). Offsets are raw. ----

// esc66 (esc44 wrapper): called straight from Func_122830's aligned body, SCarPartFx::Func_1318F0's callee
// PartProbeExtents 0x131780 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline void BindPartFx(char *dmg, const void *def)
{
    ((SCarPartFx *)(dmg + 0x300))->Func_1318F0((SCarDefinition *)def, (SCarDamage *)dmg);
}

// f5a: Func_122830 clears three floats from one zeroed XMM value (_mm_store_ss; was the helper ZeroVec3). As plain `= 0.0f`
// stores VC shares ONE zero register between these and the 0.0f stores at the end of Func_122830, a web that spans the part
// loop's calls and so is coloured after the short 9999.0f one (zero XMM1 / 9999 XMM0; the game XMM0 / XMM1, with the tail's
// xorps at its first use). The game's two zeros are separate values.
// h3d (18 holds, 15 more forms): other spellings of the record / slot / basis addresses and of the +0x1CC load: 18;
// the basis through the re-read +0xCC4 81, the wheel source pointer named after Reset 24, +0x20C after ZeroVec3 31.
// m5s: 6 reached (58 builds), not used because it is not 0: `__m128 zero = _mm_setzero_ps(); BLOCK_BORDER(still)` in front of the
// first +0x20C store, then the three _mm_store_ss written out, puts the `def` reload after the xorps as in the game. Left: in the wheel
// loop's pre-header the game has lea edi between the two spill stores. As written it comes after both; with an `int *wp` walker
// started at +0x890 inside `if (count > 0) { .. do {} while }` it comes before both (also 6).
// FUNCTION: 0x00122830 ?Func_122830@CVehicle@@
// Matches since m8s: m5s's zero in front of a BLOCK_BORDER (12 -> 6) + the wheel loop with walked health and wheel
// pointers in a guarded do-while (6 -> 0). The notes below are from before. (i4v 18 -> 12:the part record indexed at every use instead of a `rec` pointer; left: two loads / stores one step early (`[esp+0x18]` at +0x55, `[ebp+8]` at +0xFB). f5a 39 -> 18: ZeroVec3 for +0x1C0..+0x1C8 (above) fixes all 18
// register rows and the tail xorps position, and the +0x20C store no longer needs its slot; left, 6 moved rows:
// `mov ecx,[ebp+8]` (def, for the +0x1CC store) sits before the xorps in ours, after it in the game, and in both
// loop pre-headers the game's `lea edi,[..]` comes before the last spill store, ours after. Tried, all 18: the
// zero value declared before the +0x20C store, +0x20C through the slot again, ZeroVec3 by three references, the
// +0x1C0 pointer taken before BindPartFx; worse: stores first then +0x20C 31, `_mm_set_ss(0.0f)` 42, a CVec4 zero
// read as .x 38, the tail's thirteen zero stores through _mm_store_ss instead 28; no change at 39 before the
// split: pointer-returning Zero3/Set3/Set4 helpers for the +0x490/+0xFF0/+0x1000 groups, a reference-returning
// store of 9999, a 9999 local, a `still` local / `(float)0` / `0.0` for the three stores. Earlier, esc622 73 -> 45: the wheel pair through `int *wp =
// &w+0x70` (the game's w+0x70 loop base; alone 65, with the next one 55), `+0x20C = 2` and the +0x1164/+0x1160
// tail stores through named slots; left: zero in XMM1 / 9999 in XMM0 (game XMM0 / XMM1) everywhere, two spill
// stores order; no effect: a 0x1C0 float pointer, a 9999 local, +0x116A slot; v[3] = 9999 95. History: p561 promoted draft from the disassembly; this=ESI, def and damage on the stack, ret 8; esc426 228 -> 77: the damage pointer +0xCC4 re-read at every use (never cached), the 0x490/0xFF0/0x1000 float groups through one pointer each (the game keeps the dead `add eax,0x490`), BindPartFx's args read from the members, the 0xE80 box through a pointer, Func_1318F0 stand-in defined in the harness; left: the wheel loop's base register is w+0x70 in the game (ours w+0x6C), the `+0x20C = 2` store scheduled before the 0x1C0 floats, the game returns `mov al,1` (bool return: MERGE ITEM, vehiclesim.h + 2 stand-ins), XMM0/XMM1 swap of 0 and 9999)
// f38d (18, unchanged): all three differences are one independent instruction placed a slot earlier in the game:
// both loop pre-headers set the record pointer (`lea edi`) before the LAST spilled induction store (wheel loop: the
// +0xCC8 slot address; part loop: the dmg+0x180 basis pointer), and the xorps comes before the `def` reload. Tried:
// part loop with m_basis stored before +0xB0 (33) or +0xBC first (43), the basis pointer as a local at the top of
// the body, as `&((CMatrix *)(dmg + 0x180))[k]`, rec named after the ResetPartRecord call (all 18, same code); wheel
// loop with the +0xCC8 store after the wp stores (33), before Reset (54) or last (48).
// Binds the car to its definition (def: +0x40 the model data) and damage state: wheels, part records, the
// part effects, the inertia box and the trail state.
bool CVehicle::Func_122830(const void *defp, const void *damagep)
{
    char *c = (char *)this;
    char *def = (char *)defp;
    char *dmg = (char *)damagep;
    Func_109270((CRumbleSlot *)this);
    CarField<char *>(c, 0xCC4) = dmg;
    CarField<char *>(c, 0xCC0) = def;
    CarField<char *>(c, 0x204) = def;
    char *model = CarField<char *>(def, 0x40);
    CarField<char>(c, 0x1169) = model[0xD];
    int i = 0;
    // m8s: the health and wheel pointers are walked, the damage record and its slot indexed; a do-while behind the test,
    // so the two pointers are set up behind the branch and the slot's address after them (the game's order)
    if (i < CarField<char>(c, 0x1169)) {
        int *health = (int *)(dmg + 0x4D0);
        int *wp = (int *)(c + 0x890);           // the wheel record's +0x70
        do {
            char *src = dmg + i * 0x40;
            ((CWheelRec *)(wp - 28))->Reset();
            CarField<char *>(c, 0xCC8 + i * 4) = src;
            wp[0] = CarField<int>(src, 0);
            wp[-1] = CarField<int>(src, 0x14);  // +0x6C
            wp[-8] = *health;                   // +0x50
            i++;
            health++;
            wp += 48;                           // 0xC0
        } while (i < CarField<char>(c, 0x1169));
    }
    for (; i < 6; i++)
        CarField<float>(c, 0x894 + i * 0xC0) = 0.0f;
    BindPartFx(CarField<char *>(c, 0xCC4), CarField<char *>(c, 0xCC0));
    // the zero stands in front of the block border, so `def` is loaded after it (m5s: no C++ form found)
    __m128 zero = _mm_setzero_ps();
    BLOCK_BORDER(still)
    CarField<char>(c, 0x20C) = 2;
    _mm_store_ss(&CarField<float>(c, 0x1C0), zero);
    _mm_store_ss(&CarField<float>(c, 0x1C4), zero);
    _mm_store_ss(&CarField<float>(c, 0x1C8), zero);
    CarField<int>(c, 0x1CC) = CarField<int>(CarField<char *>(def, 0x40), 0x14);
    const CVec4 *box = (const CVec4 *)(CarField<char *>(def, 0x40) + 0xE80);
    CarField<CVec4>(c, 0x1D0) = box[0];
    CarField<CVec4>(c, 0x1E0) = box[1];
    char *trail = c + 0x220;
    CopyTrailState((CTrailState *)trail, (const CTrailState *)(CarField<char *>(def, 0x40) + 0x1060));
    CarField<char *>(trail, 4) = trail + 0xA0;
    CarField<char *>(trail, 0) = trail + 0x1C;
    CarField<char *>(trail, 8) = trail + 0x320;
    CarField<char *>(trail, 0xC) = trail + 0x480;
    CarField<char *>(trail, 0x10) = trail + 0x4F8;
    CarField<char *>(c, 0x208) = trail;
    CarField<char>(c, 0x20C) = 2;
    memset(c + 0xCE0, 0, 0x120 * 4);
    for (int k = 0; k < CarField<char>(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40), 0xC); k++) {
        struct SPartRec { char b[0xC0]; };      // the part records at +0xCE0, indexed at every use (i4v: 18 -> 12)
        ResetPartRecord((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k]);
        CarField<int>(&((SPartRec *)(c + 0xCE0))[k], 0xB0) = CarField<int>(CarField<char *>(def, 0x40), 0xAFC + k * 4);
        ((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k])->m_basis = (CMat3 *)(dmg + 0x180 + k * 0x40);
        CarField<int>(&((SPartRec *)(c + 0xCE0))[k], 0xBC) = 0;
        SetPartInertia((CInertiaView *)&((SPartRec *)(c + 0xCE0))[k], (const float *)(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40) + 0xEA0 + k * 0x20));
    }
    CarField<char>(c, 0x116A) = CarField<char>(c, 0x1169);
    CarField<char *>(c, 0xCC4)[0x1014] = 0;
    float *f1164 = &CarField<float>(c, 0x1164);    // esc622: both through slots stay before +0x1168 (55 -> 45)
    *f1164 = 0.0f;
    char *b1160 = &CarField<char>(c, 0x1160);
    *b1160 = 0;
    // esc426: the damage pointer (+0xCC4) is re-read after every store through it (the game never caches it);
    // the float groups are written through one pointer each.
    float *v = (float *)(CarField<char *>(c, 0xCC4) + 0x490);
    CarField<char>(c, 0x1168) = 0;
    CarField<float>(c, 0x1F8) = 0.0f;
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
    CarField<float>(CarField<char *>(c, 0xCC4), 0x49C) = 9999.0f;
    memset(c + 0x11D0, 0, 0x60 * 4);
    CarField<char>(c, 0x1350) = 0;
    CarField<char>(c, 0x1351) = 0;
    CarField<char *>(c, 0xCC4)[0x1016] = 0;
    CarField<int>(CarField<char *>(c, 0xCC4), 0x1024) = 0;
    CarField<char *>(c, 0xCC4)[0x1023] = 0;
    CarField<char *>(c, 0xCC4)[0x1015] = 0;
    CarField<char *>(c, 0xCC4)[0x1017] = 0;
    CarField<char *>(c, 0xCC4)[0x1019] = 0;
    CarField<char *>(c, 0xCC4)[0x1018] = 0;
    CarField<char *>(c, 0xCC4)[0x101A] = 0;
    float *z = (float *)(CarField<char *>(c, 0xCC4) + 0xFF0);
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = 0.0f;
    z[3] = 0.0f;
    z = (float *)(CarField<char *>(c, 0xCC4) + 0x1000);
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = 0.0f;
    z[3] = 0.0f;
    CarField<char>(c, 0x116B) = 0;
    memset(c + 0x11B0, 0, 0x20);
    CarField<char>(c, 0x1353) = 0;
    CarField<char>(c, 0x1354) = 0;
    return true;
}

// ---- Round 51: the crash kick (promoted m15). ----
#include "vehicle/carentity.h"

#include "core/maths.h"
#include "vehicle/playercar.h"
extern float g_crashWheelLever;                         // 0x003EBF84 (.data, 0.1)

// ---- Round 70: the broken-part contact (state-2 parts swing and are knocked off); BoxContactTriangles promoted p561. ----
#include "cg1/math_001.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/C_vt_003AC6E8.cpp)
#include <math.h>
#include "vehicle/collisionhull.h"     // Vec4Min / Vec4Max (minps/maxps asm)
extern CVec4F g_boxClipMin;           // 0x0040A5E0 .data (1000, 1000, 1000, 0)
extern CVec4F g_boxClipMax;           // 0x0040A5F0 .data (-1000, -1000, -1000, 0)
static inline void MvpSet4(CVec4 &v, const float *f) { v.x = f[0]; v.y = f[1]; v.z = f[2]; v.w = f[3]; }


// ClipTriangleAabb 0x1B0C00 (src/cg1/math/math_001.cpp), expanded in BoxContactTriangles: the game inlines it
// there (three ClipPolyAxis calls, x / z / y slabs; its tmp[15] is the lowest frame slot) and keeps the real
// function for its other callers. w52a: a TU-local __forceinline copy; the three calls written out in the loop
// gave 475 only (frame order clip < tmp), the helper's own tmp is what puts tmp lowest.
static __forceinline int ClipTriangleAabbInline(CVec4 *out, const CVec4 *tri, const CAabb *box)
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

// h1d (65 holds, 13 forms): `return ClipPolyAxis(..)` in the clip helper, `if (n >= 3) {..}`, `i` declared outside: 65;
// hit / count declared after the vectors 72 / 73 (both 92), swapped 67; unsigned i 69; `count == 0` test 82; the axis 0
// through an exposed local 86. Left: the zero kept in EAX at the loop head.
// h3d (65 holds; about 800 toggle combinations): best 60, with `return false` (not 0) in the first two exits of the clip
// helper and `if (n == 0) continue;`; not used, the zero in EAX at the loop head stays.
// FUNCTION: 0x00107950 ?BoxContactTriangles@@
// (history: m10s 65 -> MATCH: a memset-made zero (`nil`) for `count`, the empty-list test and its return value, so that the constant 0
// is no longer kept in EAX over the loop (46); the empty list returns at once and the do-while stands behind `if (!hit)`, which VC folds
// but which keeps the later vector helpers out of line (without it 469); the no-hit exit shares the empty list's return through
// `ret` (without it 1, one jump target). w57c 202 -> 65, insns 369 vs 373: no `tri` local, `list->m_4 + i * 0x40` re-read at each of the three uses (the game reloads list->m_4 after every call; the offset i*0x40 is then a strength-reduced IV in the slot [ebp-0x24] ranked above the list-pointer temp, and its init `mov [ebp-0x24],eax` lands after the zero-trip jle as in the game: 202 -> 91; `return hit` where the game reads the byte [ebp-1] (91 -> 88); `CVec4 dir; dir = TransformDirection(..)` (declare, then assign: the game copies the result out of the return slot [ebp-0x100], 88 -> 77); the box-space point `lp` is a reference to the function-level centroid `c` (one slot [ebp-0x20] for both, the game's), assigned after the call: 77 -> 65, and a separately declared `CVec4 lp; lp = ..` costs the frame (124). Left: the loop head keeps a zero in EAX (`jmp +0x65; xor eax,eax` before the loop top, `push eax` for ClipPolyAxis's axis 0, the tri pointer temp in ECX) where the game has `push 0` and EAX free for the pointer temp, and the clip-loop alignment pad that follows (+4 insns); explicit zero-trip guards (`if (list->m_0 > 0)`, `> i`) load m_0 first (90), declared offsets `int off` + `i++, off += 0x40` give a separate frame slot and a store before the jle (91); older, w52a 557 -> 202: ClipTriangleAabb expanded through a TU-local __forceinline helper; CVec4 mn/mx/c assigned (operator= = movaps) not copy-constructed (union copy = four int moves); `*push = sumN * t`; the true path nested inside `if (!(kVec4ZeroLenSq > LengthSq(sumN)))` with one trailing `return false` (the game's `ja` to a shared xor al,al + epilogue; a separate early return cloned the epilogue); the compares written `ay * dx < dy * ax` (the game evaluates the left operand first: register order); the inverse matrix is read through `(const CMatrix *)invp` at every use, a named `inv` local/reference made VC hoist and spill [ebx+0x10]; `hit`/`count` declared first (zero register EAX). Left (202): zero register / pointer homes in the entry (EAX/ECX/EDX rotated), the offset slot [ebp-0x24] vs ours [ebp-0x80] (game ranks the running list offset high), dir/lp return-slot reads (game reads [eax] after TransformDirection into [ebp-0x100] then copies), the *point store position; older: esc461 863 -> 571: the game's vector forms (.data CVec4 clip bounds g_boxClipMin/Max, movaps zero stores, operator+= sums, collisionhull.h Vec4Min/Vec4Max asm, operator*(float) centroid, matrix.h asm TransformDirection (dead) + TransformPoint in the loop, LengthSq, no early `m_0 < 1` return); harness C_vt_003B1188.clip.cpp now links the real ClipPolyAxis/ClipTriangleAabb (were unresolved). Left: the game inlines ClipTriangleAabb (three ClipPolyAxis calls, XMM6/XMM7 bounds); ours calls it (conv verdict flags it); hand-expanding the three calls gave 862 -> 859 on the old body, -inlT80+ is worse TU-wide (tsweep); the bounds init is int-copied in ours (movaps in the game); p561 draft from the disassembly; ten stack arguments, caller-pop)
// Box against a gathered triangle list: each triangle is taken into the box's space (inv), clipped to the box
// (ClipTriangleToBox's x/z/y slabs); a kept polygon adds its triangle normal (+0x30) to the normal sum, its
// centroid (in world space through m) to the point sum, and its corners 1..n-1 to the min/max (a/b); surf is the
// last kept triangle's surface. Out: the mean point, the normalised normal sum and the push-out along it, scaled
// by the smallest face distance of the box along the local normal (at least 0.005). Returns the hit flag.
bool BoxContactTriangles(void *boxp, CMatrix *m, void *invp, void *listp, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push)
{
    // t4: no CONV_STACK pins on the ten pointer parameters (g17 rule 2: a pin escapes the pointee in the callers);
    // whole-program 571 -> 557 here and 0x126D40 455 -> 447
    const CAabb *box = (const CAabb *)boxp;
    const CRumbleHead *list = (const CRumbleHead *)listp;
    // esc461: the game's vector forms throughout: the clip bounds are .data CVec4s (movaps), the zero
    // stores are movaps, the sums use operator+=, the bounds the collisionhull.h minps/maxps asm, the
    // centroid operator*(float), and the triangle normal / centroid go through the matrix.h asm transforms.
    int nil;                                       // zero, made this way so that VC does not treat it as a constant
    memset(&nil, 0, sizeof(nil));
    bool hit = false;
    int count = nil;
    CVec4 mn, mx;
    mn = g_boxClipMin;
    mx = g_boxClipMax;
    push->v = _mm_setzero_ps();
    CVec4 sumP, sumN;
    sumP.v = _mm_setzero_ps();
    sumN.v = _mm_setzero_ps();
    CVec4 c;                                       // w57c: the centroid, and the box-space point after the loop (one slot)
    int i = 0;
    bool ret;
    if (list->m_0 <= nil) {
        ret = *(bool *)&nil;
    out:
        return ret;
    }
    if (!hit) do {                          // always true here
        // w57c: no `tri` local: list->m_4 + i * 0x40 is re-read at each use
        CVec4 poly[3];
        TransformPointsInline((const CMatrix *)invp, poly, (const CVec4 *)(list->m_4 + i * 0x40), 3);
        CVec4 clip[32];
        int n = ClipTriangleAabbInline(clip, poly, box);
        if (n < 3)
            continue;
        hit = true;
        sumN += ((const CVec4 *)(list->m_4 + i * 0x40))[3];
        c = clip[0];
        for (int k = 1; k < n; k++) {
            c += clip[k];
            mn = Vec4Min(mn, clip[k]);
            mx = Vec4Max(mx, clip[k]);
        }
        c = c * (1.0f / (float)n);
        CVec4 ln = TransformDirection(*(const CMatrix *)invp, ((const CVec4 *)(list->m_4 + i * 0x40))[3]);   // the game computes it and never reads it
        (void)ln;
        c = TransformPoint(*m, c);
        sumP += c;
        *(short *)surf = *(const short *)(list->m_8 + i * 2);
        count++;
    } while (++i < list->m_0);
    ret = hit;
    if (!ret)
        goto out;
    if (a)
        *a = mn;
    if (b)
        *b = mx;
    if (!(kVec4ZeroLenSq > LengthSq(sumN))) {
    sumN.Normalise();
    *normal = sumN;
    sumP = sumP * (1.0f / (float)count);
    *point = sumP;
    CVec4 dir;
    dir = TransformDirection(*(const CMatrix *)invp, sumN);
    CVec4 &lp = c;
    lp = TransformPoint(*(const CMatrix *)invp, sumP);
    float dx, ax, dy, ay, dz, az;
    if (dir.x >= 0.0f) { dx = lp.x - box->b.x; ax = dir.x; } else { dx = box->a.x - lp.x; ax = 0.0f - dir.x; }
    if (dir.y >= 0.0f) { dy = lp.y - box->b.y; ay = dir.y; } else { dy = box->a.y - lp.y; ay = 0.0f - dir.y; }
    if (dir.z >= 0.0f) { dz = lp.z - box->b.z; az = dir.z; } else { dz = box->a.z - lp.z; az = 0.0f - dir.z; }
    float t;
    if (ay * dx < dy * ax) {
        if (az * dx < dz * ax)
            t = dx / ax;
        else
            t = dz / az;
    } else {
        if (az * dy < dz * ay)
            t = dy / ay;
        else
            t = dz / az;
    }
    if (0.005f > t)
        t = 0.005f;
    *push = sumN * t;
    return hit;
    }
    return false;
}


#include "cg1/math_001.h"
#include "vehicle/crashprops.h"
#include "render/water.h"
#include "vehicle/playercar.h"
#include <math.h>
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/C_vt_003AC6E8.cpp)
// The crash-part tunables: a block of .data floats beside g_crashWheelLever (0x3EBF84), each read from memory
// by Func_126D40 / Func_126520 (f39d: they were `static const float` stand-ins that fold into pool literals).
extern float g_crashPartBounce;         // 0x003EBF6C (.data, 0.7)
extern float g_crashPartDrag;           // 0x003EBF70 (.data, 3.0)
extern float g_crashPartVelDamp;        // 0x003EBF74 (.data, 40.0)
extern float g_crashPartSpinKeep;       // 0x003EBF78 (.data, 0.98)
extern float g_crashPartSwing;          // 0x003EBF7C (.data, 0.05)
extern float g_crashPartKnockOff;       // 0x003EBF80 (.data, 300.0)

// FUNCTION: 0x00126d40 ?Func_126D40@CVehicle@@QAEXH@Z (f35a 2 -> MATCH: the impulse is transformed in place like point and
// pushv, and each kind arm writes axis.y itself (x, y, z per arm). VC merges the three identical y stores into the one store
// after the join, but the frame order counts them: axis gets two more IL references and its slot (shared with v) ranks
// before imp's four. With one `axis.y = 0.0f` after the arms the in-place form put imp before v/axis (16).
// f34a 52 -> 2 notes: the game has five
// CVec4 slots, pushv 0x10, point 0x20, v/axis 0x30, imp 0x40, normal/call temporaries/sum 0x50: the contact point and the push-out
// are transformed IN PLACE (`point = TransformPoint(carInv, point)`: separate lp/lpush locals shared the return temporaries' slots
// and cost a sixth slot, 52 -> 11), and v and imp are declared at function scope with the other out-vectors (block-scope imp in
// place = last slot, 11; function-scope imp in place = before v/axis, 16; function scope with a separate limp = the right order, 2).
// Tried for the last 2: imp in place with v reused as the axis (16), `sum = axis; sum += pushv` (16), in-place inline helpers (16),
// limp at function scope (2), sum at function scope (no change); dropping one imp reference (diagnostic) gives the game's order,
// so the game's imp has one IL reference fewer than our in-place form or v/axis one more.
// w48e 447 -> 52: the game's four hinge-angle |.| are the x87 core/maths.h Abs() (`movss [esp+8]; fld; fabs; fstp`), not
// fabsf (Abs alone 447 -> 479); the contact path is the fall-through (`if (hit) {..} else {hinge opening}`, the game's no-contact block
// sits last); the part model pointer is re-read at each use, no `model` local (the game reloads [esi+0xCC0] in both arms); `sum` is one
// addps; `kind` is an int widened from the byte (movzx eax / test eax); `axis` is left uninitialised (x/y/z written in the arms, the
// game copies nothing from v: 130 -> 69); `ang` through a reference (the game stores at the join: 69 -> 52);
// older: esc448 523 -> 455; draft from the disassembly;
// this=ESI, part on the stack, ret 4)
// esc448: Mw/Minv assigned from M with CMatrix::operator= (the game's 4 movaps loads, 8 stores): the copy-constructed
// form was a `rep movsd`, whose ESI/EDI pushed `this` to EBX (conv now SAME). Left: the frame is 0x40 bigger
// (0x158 vs 0x118: the game reuses a dead matrix's slots), so most rows are stack-slot/moved.
// A broken (state 2) part of a crashed car against the gathered triangles: its box (model +0xEA0 + part*0x20) in
// the part's world matrix (part matrix * car matrix). No contact: the hinge angle +0xB0 opens toward the part's
// limit (model +0xAFC) by 5% of it per step. Contact: the part's contact impulse (e = 0.1) at the car-local point
// adds torque to the part; the hinge angle closes by the angle the push-out turns the hinge axis (kind model
// +0xADC: 0 = z, 1 = -z, else x; the component along the axis's own hinge is dropped), not past zero; an impulse
// above 300 sets the part load (damage +0xF90) to 1000, so 0x123000 knocks the part off (DetachPart).
void CVehicle::Func_126D40(int part)
{
    static const float kBrokenPartKnockOffLoad = 1000.0f;   // 0x003B16CC, the pool's (q37x: a name of the function leaves no constant in the file)
    char *c = (char *)this;
    char *body = c + 0xCE0 + part * 0xC0;
    if (CarField<CRumbleHead *>(c, 0x200)->m_0 == 0)
        return;
    CMatrix M = (*CarField<CMatrix *>(body, 0xB8)) * (*CarField<CMatrix *>(c, 0x204));
    CMatrix Mw, Minv;               // esc448: assigned with CMatrix::operator= (4 movaps each); copy-constructed = rep movsd
    Mw = M;
    Minv = M;
    NormaliseLook(&Minv);
    CVec4 pushv, point, normal, v, imp;
    short surf;
    bool hit = BoxContactTriangles(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40) + (part + 0x75) * 0x20, &Mw, &Minv, CarField<void *>(c, 0x200), &point,
                                   &normal, &surf, 0, 0, &pushv);
    if (hit) {
    v = ((CPlayerCar *)c)->VelocityAt(&point);
    float j = PartContactImpulse((CInertiaView *)body, &normal, &point, &v, 0.1f, &imp);
    const CMatrix &carInv = CarField<CMatrix>(c, 0x70);
    // the contact point and the push-out go to car space in place (the game's slots)
    point = TransformPoint(carInv, point);
    pushv = TransformDirection(carInv, pushv);
    imp = TransformDirection(carInv, imp);
    if (j > 0.0f)
        ((CBodyView *)body)->AddTorqueAt(point, imp);
    CVec4 axis;                         // x, y, z are written below (w is never read as a value)

    // each arm writes the whole axis; VC merges the three y stores into one after the join (f35a)
    int kind = CarField<unsigned char *>(CarField<char *>(c, 0xCC0), 0x40)[0xADC + part];
    if (kind == 0) {
        axis.x = 0.0f; axis.y = 0.0f; axis.z = 1.0f; pushv.x = 0.0f;
    } else if (kind == 1) {
        axis.x = 0.0f; axis.y = 0.0f; axis.z = -1.0f; pushv.y = 0.0f;
    } else {
        axis.x = 1.0f; axis.y = 0.0f; axis.z = 0.0f; pushv.z = 0.0f;
    }
    CVec4 sum = Vec4Add(axis, pushv);
    float turn = AngleBetween(&axis, &sum);
    float &ang = CarField<float>(body, 0xB0);
    if (0.0f > ang) {
        ang += turn;
        if (ang > 0.0f)
            ang = 0.0f;
    } else {
        ang -= turn;
        if (0.0f > ang)
            ang = 0.0f;
    }
    if (j > g_crashPartKnockOff)
        CarField<float>(CarField<char *>(c, 0xCC4), 0xF90 + part * 4) = kBrokenPartKnockOffLoad;
    } else {
        float limit = CarField<float>(CarField<char *>(CarField<char *>(c, 0xCC0), 0x40), 0xAFC + part * 4);
        float &ang = CarField<float>(body, 0xB0);
        if (Abs(ang) < Abs(limit)) {
            ang = limit * g_crashPartSwing + ang;
            if (Abs(ang) > Abs(limit))
                ang = limit;
        }
    }
}
#include "core/vec4init.h"
extern const CVec4F kPartAxisZ;  // 0x0040AE00 (0,0,1,0)


// (PartIntegrate is harness-built, p535_sym)

// h1d 148 -> MATCH (w52a 574 -> 148: packed SSE throughout): the momentum factors go to float locals first, then
// _mm_mul_ps / _mm_load1_ps on them (three slots stored before the products: 148 -> 53); the matrix pointer is re-read
// after Orthonormalise (46); the fields are read through CarField each time, not through CVec4 & locals, so the game's
// reloads after the stores stay (29); x + y summed in a named vector before Vec4Add with z (4); one block-scoped result
// per Mat3Mul call (0).
// FUNCTION: 0x00122270 PartIntegrate
// Integrates a part body: angular momentum +0x90 += (+0x80 += torque +0x70 * dt); spin +0xA0 = world inverse
// inertia (+0x30 rows) * momentum; the basis rows of the part matrix turn by spin * dt, are orthonormalised, and
// the world inertia is rebuilt as R * (local * R^T); torque and impulse are cleared.
void __stdcall PartIntegrate(char *rec, float dt)
{
    CarField<CVec4>(rec, 0x80) += CarField<CVec4>(rec, 0x70) * dt;
    CarField<CVec4>(rec, 0x90) += CarField<CVec4>(rec, 0x80);
    const CVec4 *I = (const CVec4 *)(rec + 0x30);
    float lx = CarField<CVec4>(rec, 0x90).x;
    float ly = CarField<CVec4>(rec, 0x90).y;
    float lz = CarField<CVec4>(rec, 0x90).z;
    CVec4 xy, z;
    xy.v = _mm_add_ps(_mm_mul_ps(I[0].v, _mm_load1_ps(&lx)), _mm_mul_ps(I[1].v, _mm_load1_ps(&ly)));
    z.v = _mm_mul_ps(I[2].v, _mm_load1_ps(&lz));
    CarField<CVec4>(rec, 0xA0) = Vec4Add(xy, z);
    CVec4 s = CarField<CVec4>(rec, 0xA0) * dt;
    CInertiaView *bv = (CInertiaView *)rec;
    bv->m_basis->row[2] -= Vec4Cross(bv->m_basis->row[2], s);
    bv->m_basis->row[1] -= Vec4Cross(bv->m_basis->row[1], s);
    bv->m_basis->row[0] -= Vec4Cross(bv->m_basis->row[0], s);
    CarField<CMatrix *>(rec, 0xB8)->Orthonormalise();
    const CMatrix *pm = CarField<CMatrix *>(rec, 0xB8);
    CMat3 R, RT;
    R.row[0] = pm->row[0]; R.row[1] = pm->row[1]; R.row[2] = pm->row[2];
    // the game builds the transpose from x, y, z only (the w lanes of RT stay as they are)
    RT.row[0].x = R.row[0].x; RT.row[0].y = R.row[1].x; RT.row[0].z = R.row[2].x;
    RT.row[1].x = R.row[0].y; RT.row[1].y = R.row[1].y; RT.row[1].z = R.row[2].y;
    RT.row[2].x = R.row[0].z; RT.row[2].y = R.row[1].z; RT.row[2].z = R.row[2].z;
    CInertiaView *iv = (CInertiaView *)rec;
    // b = a copy-constructed RT (rep movsd, 0xC dwords); each product has its own block-scoped result (they share
    // RT's slot, and the game sets up the slot's address again for the second call)
    CMat3 rtb = RT;
    {
        CMat3 t;
        Mat3Mul(&t, rtb, iv->m_local);
        iv->m_world = t;
    }
    {
        CMat3 t;
        Mat3Mul(&t, iv->m_world, R);
        iv->m_world = t;
    }
    CarField<CVec4>(rec, 0x70).v = _mm_setzero_ps();
    CarField<CVec4>(rec, 0x80).v = _mm_setzero_ps();
}

#ifdef B3_WHOLE_PROGRAM
// g16 (g9 / g11 link-only form): Func_126520 0x126520 keeps its declared __stdcall in the game (car, part and dt
// all pushed, ret 0xC, at its three call sites 0x11C21E / 0x11C6DE / 0x123763). Nothing in the image explains
// that: no dword equals the address (g12), and `part` is used like a register parameter (first uses `lea
// ecx,[eax+eax*2]`, a register index; no R2 reason), which LTCG passes in EAX for this body in the whole-program
// link (in the unpinned harness it took car in EAX, esc465). So the declared convention is kept (R1) by something
// the linker removed. With this pin and the one for CVehicle::Func_11AEF0 in vehicle/playercarrumble.cpp,
// CPlayerCar::Func_11C490 0x11C490 MATCHes in the whole-program link. The harness driver has its own PIN_FUNC.
void LinkOnly_Pin126520(void (__stdcall **f)(CVehicle *, int, float))
{
    *f = &Func_126520;
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
float g_crashPartBounce = 0.7f;                          // 0x003EBF6C
float g_crashPartDrag = 3.0f;                            // 0x003EBF70
float g_crashPartVelDamp = 40.0f;                        // 0x003EBF74
float g_crashPartSpinKeep = 0.98f;                       // 0x003EBF78
float g_crashPartSwing = 0.05f;                          // 0x003EBF7C
float g_crashPartKnockOff = 300.0f;                      // 0x003EBF80
float g_crashWheelLever = 0.1f;                          // 0x003EBF84
signed char g_crashSettleFrames = 5;                     // 0x003EBF88 (q31x: from playercarrumble.cpp)
CVec4F g_boxClipMin(1000.0f, 1000.0f, 1000.0f, 0.0f);    // 0x0040A5E0 (q33x: from core/vecdata.cpp)
CVec4F g_boxClipMax(-1000.0f, -1000.0f, -1000.0f, 0.0f); // 0x0040A5F0
CVec4F g_vecZero4A3830(0.0f, 0.0f, 0.0f, 0.0f);         // 0x004A3830 (q34x: a constructor with zeros, LTCG's block 0x4A1F70-0x4A4390)
// ==== end of data ====
