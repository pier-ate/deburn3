// vehicle_r366. Part of C_vt_003B1108.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krFrontProbe  = 100.0f;                                     // no reader found
const float krRearProbe   = 120.0f;                                     // no reader found
const float krContactGap  = 0.1f;                                       // no reader found
const float krContactPull = -0.75f;                                     // no reader found

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include <string.h>
#include <stddef.h>

// The file's own constants, in the game's order (row 366 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krRestSpin        = 0.3f;                                   // read squared (0x109EA0)
const float krRestSpeed       = 0.3f;                                   // 0x109EA0 (vehicle/playercarrumble.cpp)
const float krSlideSpeed      = 1200.0f;                                // read squared (0x109EA0)
const float krContactFriction = -0.6f;                                  // 0x109EA0 (vehicle/playercarrumble.cpp)

extern const float krRestSpin2 = krRestSpin * krRestSpin;               // 0x005A3A94 0.09 read by 0x109EA0 (vehicle/playercarrumble.cpp: g_contactRestSpin)
extern const float krSkidMinSq = krSlideSpeed * krSlideSpeed;           // 0x005A538C 1.44e+06 read by 0x109EA0 (vehicle/playercarrumble.cpp: g_contactSlideImpulse)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants366(float r) { return r * krFrontProbe + r * krRearProbe + r * krContactGap + r * krContactPull + r * krRestSpeed + r * krContactFriction; }
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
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
#include "core/random.h"
#include "gamemodes/modes007.h"
#include "cg1/math_001.h"
#include "vehicle/carentity.h"
#include "game/raceobj.h"               // g_race.crashSetup2P

extern char g_contactLock;              // 0x00478A30
#include "core/rdataconst.h"            // g_k3B168C[] (0x003B168C, 1.0f, pool)

// One row of a 3x3 matrix from its components (f2c: the diagonal set-up of 0x109190 is three of these; the
// stores through the row reference keep the m_basis load below them and the plain `this`-relative operands).
static __forceinline void SetRow3(CVec4 &row, float x, float y, float z)
{
    row.x = x;
    row.y = y;
    row.z = z;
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
#include "vehicle/contactstore.h"
CRumbleHead g_rumbleHead;                                // 0x005A3AA0 (q34x: from C_vt_003B1108.cpp; it stands among this file's start-up values)
extern char g_contactLock;
