// Entity-table queries and crashed-car slots (config/tu_split.csv tu 375, 0x10F8D0-0x115FC0).
#include "core/inobject.h"
#include <string.h>
#include <stddef.h>
#include "core/defs.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "game/racers.h"
#include "core/conv.h"
#include "core/vec2.h"
#include "core/maths.h"
#include "traffic/carview.h"
#include "fx/fxtypes.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "app/racetask.h"
#include "vehicle/vehiclesim.h"
#include "gamemodes/modes007.h"
#include "vehicle/vtcar.h"
#include "vehicle/playercar.h"
#include "render/water.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/carentity.h"
#include "vehicle/crashprops.h"
#include "world/trafficlight.h"
#include "gamemodes/modec.h"
#include "physics/carphyscallees.h"
#include "game/raceobj.h"

// What 0x10F8D0 reads of a body: the world-space inverse inertia rows at +0x40, the mass at +0x1F0 and the
// body matrix pointer at +0x204 (the same layout as CImpulseBody in C_vt_003B1108.cpp).
struct CImpactBody
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1F0 - 0x70];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};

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

// FUNCTION: 0x0010fb20 ?IsCar@CEntitySlot@@QBE_NXZ
HEADER_INLINE(bool CEntitySlot::IsCar() const)

// FUNCTION: 0x0010fb50 ?IsPlainCar@CEntitySlot@@QBE_NXZ
HEADER_INLINE(bool CEntitySlot::IsPlainCar() const)

// FUNCTION: 0x0010fb70 ?GetShape@CEntitySlot@@QBEPAUCDebugShape@@XZ
CDebugShape *CEntitySlot::GetShape() const
{
    CDebugShape *shape = 0;
    if (type == 3) {
        if (obj->body)
            return &obj->body->shape;
    } else if (IsCar()) {
        shape = obj->shape;
    }
    return shape;
}

// FUNCTION: 0x0010fc30 ?CanCollide@CEntitySlot@@QBE_NPBU1@@Z
inline bool CEntitySlot::CanCollide(const CEntitySlot *other) const
{
    return g_collideTable[Category()][other->Category()];
}

// ---- 0x110280: the vehicle bank (all per-race car and rumble records) reset ----
struct CRumbleSlot;
struct CRumbleSlotB;
void ResetRumbleSlot(CRumbleSlot *s);           // 0x00119F40 (this=ESI; src/vehicle/playercarrumble.cpp)
void Func_1068A0(CRumbleSlotB *s);              // 0x001068A0 (this=ESI; src/vehicle/C_vt_003B1108.cpp)
extern int g_cullTotals[2][6];                  // 0x00479530 / 0x00479548 (interleaved zeroing)

// A car record as the group loops touch it: the kind byte at +0x215, the wheel count and its copy at
// +0x1169/+0x116A and the tuning pointer at +0x13F8. The two groups differ only in the record size.
#define BANK_CAR_FIELDS(size)                                               char pad000[0x215];                                                     char m_215;                         /* +0x215 */                        char pad216[0x1169 - 0x216];                                            char m_1169;                        /* +0x1169 */                       char m_116A;                        /* +0x116A */                       char pad116B[0x13F8 - 0x116B];                                          int  m_13F8;                        /* +0x13F8 */                       char pad13FC[(size) - 0x13FC];
struct CBankCarA { BANK_CAR_FIELDS(0x1580) };
struct CBankCarB { BANK_CAR_FIELDS(0x1560) };
struct CBankExtra { char pad000[0x215]; char m_215; char pad216[0x2430 - 0x216]; };     // +0x215 = 4

struct CVehicleBank
{
    char        pad0000[0x1CB70];
    int         m_1CB70;                // +0x1CB70
    int         m_1CB74;                // +0x1CB74
    char        pad1CB78[0x1CB80 - 0x1CB78];
    char        m_primary[2][0x4AD0];   // +0x1CB80 CVehicle records
    CBankCarA   m_groupA[5];            // +0x26120
    CBankCarB   m_groupB[5];            // +0x2CCA0
    CBankExtra  m_extra[0x40];          // +0x33780
    char        m_rumble[0x20][0x780];  // +0xC4380 (ResetRumbleSlot)
    char        m_rumbleB[0x40][0x4E0]; // +0xD3380 (Func_1068A0)
    int         m_zero[0x40];           // +0xE6B80
    int         m_E6C80[4];             // +0xE6C80
    char        padE6C90[0xE9C90 - 0xE6C90];
    int         m_E9C90;                // +0xE9C90
    char        padE9C94[4];
    int         m_E9C98[4];             // +0xE9C98
    int         m_E9CA8;                // +0xE9CA8 (-1 after ResetEntityTable)
};

static __forceinline float DotXY(const CVec2 &a, const CVec2 &b) { return a.x * b.x + a.y * b.y; }
static __forceinline float LenSq(const CVec2 &a) { return a.x * a.x + a.y * a.y; }

// m40x: the dot product in front of SegmentSegmentDistance's early return, b.y * a.y first. The compare, the equal arms and the two dead
// reads are there for the match only (89 -> 0 with SumXY): the arms and the compare give both x one use more, so the register allocator
// takes d1.x before d2.y, keeps d2.x (XMM5) and drops the clamps' zero, as in the game (tools/regorder.py: keys 200 / 195, 152 / 146);
// the dead reads set the order of a.x * b.x and of the sum. Plain y + x: 211.
static __forceinline float DotYX(const CVec2 &a, const CVec2 &b)
{
#if defined(_M_IX86) && _MSC_VER < 1400
    { float met = a.x; }
    float x;
    { float met = x; }
    float y = b.y * a.y;
    x = a.x * b.x;
    return b.x > a.x ? y + x : y + x;
#else
    return b.y * a.y + a.x * b.x;
#endif
}

// m40x: a + b; the volatile read makes a.y the first operand of the second sum, as in the game (15 with a plain read, a local or a
// pointer to b; the operand sort puts b.y first).
static __forceinline CVec2 SumXY(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x + b.x;
    r.y = *(const float MATCH_VOLATILE *)&a.y + b.y;
    return r;
}

// FUNCTION: 0x0010fce0 (m40x 89 -> MATCH, see DotYX and SumXY; before: h12v 109 -> 89: `best = sq` in front of the tA / tB stores; h10v 212 -> 109: d2 is copied, then reduced (`d2 = *s; d2 -= *r;`); older: h7v 385 -> 212: one variable per role across both halves (w, e, a1 / a2, len, n, sq) gives the game's frame and most slots; `1.0f / len` is written in both ClampF arguments (a named `inv` is sunk past the second difference), n is read before the second w. Left: d2.x keeps no register in ours (XMM roles of d1 / d2, slots -0x40 / -0x3c), the zero stored again between the two clamps. Older: w51a 385, no change: the game's frame has one more 8-byte slot (0x3c vs 0x34): its slots bottom to top -0x38 first operator result r (shared by r1/r2 and by the products), -0x30 d1 (reused for a1), -0x28 d2 (reused for w, dead after its registers load), -0x20/-0x10 the sum results, -8/-4 the e copy; ours packs r1 with d2 and puts r2 apart (-0x28/-0x20/-0x18). All operator expansions, the clamp stores and the copy-out through EBX are row-for-row the same, so it is slot packing only; w23a (385, no change): the game's first dot product has the d2.y term first (copy of d2.y times d1.y, then the d1.x copy times d2.x) with d1.x in XMM2 / d1.y in XMM1, ours does the d1.x term first; the operand orders `d2.y*d1.y + d1.x*d2.x` (388) and `d1.x*d2.x + d1.y*d2.y` (386) do not move it; the inlined CVec2 operator- results share one slot in the game (-0x38) but sit in 3 slots in ours; same ops, frame (0x3c, EBP, no and esp with ALIGN_PROVIDER in the driver), clamps, compares and tail; the temp/local stack slots and XMM roles differ: the game puts d1.x in XMM2/d1.y in XMM1, d2 in XMM5/XMM3 and uses [ebp-0x38] as the CVec2 return temp with d1 at -0x30, ours puts d1 at -0x18 and loads x into XMM1; tried: dot operand order, compare direction (fixed), CVec2 operator forms; permuter candidate; esc442 (385): the game
// uses ONE operator- result slot (-0x38) for every difference and gives d2 and the later w the same slot (-0x28), frame
// 0x3c vs ours 0x34 (two result slots); all 385: d1/d2 declared then assigned, w (both uses) in its own block, w declared
// then assigned)
// Closest points between segments P-Q and R-S in 2D (clamped projections of each end onto the other
// segment). Returns the distance; outA/outB get the two points, tA/tB their parameters along each segment
// (0 and 1 for end points). Parallel-looking pairs (|d1.d2| <= 1.5e-5) return 1000.
// Registers: R in ECX, S in EDX, outB in ESI, outA in EDI; P, Q, tA, tB on the stack (caller-pop).
float SegmentSegmentDistance(const CVec2 *p, const CVec2 *q, float *tA, float *tB,
                             const CVec2 *r, const CVec2 *s, CVec2 *outA, CVec2 *outB)
{
    CVec2 d1 = *q - *p;
    CVec2 d2 = *s - *r;
    if (1.52587890625e-05f >= Abs(DotYX(d2, d1)))
        return 1000.0f;
    float len = DotXY(d1, d1);
    CVec2 w = *r - *p;
    float n = DotXY(w, d1);
    w = *s - *p;
    float sR = ClampF(1.0f / len * n, 0.0f, 1.0f);
    float sS = ClampF(1.0f / len * DotXY(w, d1), 0.0f, 1.0f);
    CVec2 a1 = SumXY(d1 * sR, *p);
    CVec2 a2 = SumXY(d1 * sS, *p);
    CVec2 e = *r - a1;
    *outA = a1;
    *outB = *r;
    *tA = sR;
    *tB = 0.0f;
    float best = LenSq(e);
    e = *s - a2;
    float sq = LenSq(e);
    if (best > sq) {
        *outA = a2;
        *outB = *s;
        best = sq;
        *tA = sS;
        *tB = 1.0f;
    }
    len = DotXY(d2, d2);
    w = *p - *r;
    n = DotXY(w, d2);
    w = *q - *r;
    float tP = ClampF(1.0f / len * n, 0.0f, 1.0f);
    float tQ = ClampF(1.0f / len * DotXY(w, d2), 0.0f, 1.0f);
    a1 = SumXY(d2 * tP, *r);
    a2 = SumXY(d2 * tQ, *r);
    e = *p - a1;
    sq = LenSq(e);
    if (best > sq) {
        *outA = *p;
        *outB = a1;
        best = sq;
        *tA = 0.0f;
        *tB = tP;
    }
    e = *q - a2;
    sq = LenSq(e);
    if (best > sq) {
        *outA = *q;
        *outB = a2;
        *tA = 1.0f;
        best = sq;
        *tB = tQ;
    }
    return Sqrt(best);
}

// FUNCTION: 0x00110280
// Resets a vehicle bank to its initial state: all car slots, rumble slots, net counters and the per-slot tuning/cull totals.
void __stdcall Func_110280(CVehicleBank *bank)
{
    for (int i = 0; i < 2; i++)
        ((CVehicle *)bank->m_primary[i])->ResetNetState();
    for (int i = 0; i < 5; i++) {
        CBankCarA *car = &bank->m_groupA[i];
        Func_122500((CVehicle *)car);
        car->m_1169 = 4;
        car->m_116A = 4;
        car->m_13F8 = 0;
        car->m_215 = 2;
        if (g_netStampLead8 == -1)
            g_netStampLead8 = 0;
        if (!g_netClockFlag)
            g_netClockFlag = true;
    }
    for (int i = 0; i < 5; i++) {
        CBankCarB *car = &bank->m_groupB[i];
        Func_122500((CVehicle *)car);
        car->m_1169 = 4;
        car->m_116A = 4;
        car->m_13F8 = 0;
        car->m_215 = 3;
    }
    for (int i = 0; i < 0x40; i++) {
        CVehicle *extraCar = (CVehicle *)&bank->m_extra[i];
        Func_122500(extraCar);
        ((char *)extraCar)[0x215] = 4;
    }
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)bank->m_rumble[i]);
    for (int i = 0; i < 0x40; i++)
        Func_1068A0((CRumbleSlotB *)bank->m_rumbleB[i]);
    for (int i = 0; i < 0x40; i++)
        bank->m_zero[i] = 0;
    bank->m_1CB70 = 0;
    bank->m_1CB74 = 0;
    bank->m_E9C90 = 0;
    bank->m_E6C80[0] = 0;
    bank->m_E6C80[1] = 0;
    bank->m_E6C80[2] = 0;
    bank->m_E6C80[3] = 0;
    bank->m_E9C98[0] = 0;
    bank->m_E9C98[1] = 0;
    bank->m_E9C98[2] = 0;
    bank->m_E9C98[3] = 0;
    int *cullTotal = &g_cullTotals[1][0];
    CVehicleTuning *tuning = g_vehicleTuning;
    for (int remaining = 6; remaining; remaining--) {
        tuning->SetDefaults();
        cullTotal[-6] = 0;
        cullTotal[0] = 0;
        tuning++;
        cullTotal++;
    }
}
typedef char CheckA[sizeof(CBankCarA) == 0x1580 ? 1 : -1];
typedef char CheckB[sizeof(CBankCarB) == 0x1560 ? 1 : -1];
typedef char CheckX[sizeof(CBankExtra) == 0x2430 ? 1 : -1];
typedef char CheckG[offsetof(CVehicleBank, m_groupA) == 0x26120 ? 1 : -1];
typedef char CheckH[offsetof(CVehicleBank, m_groupB) == 0x2CCA0 ? 1 : -1];
typedef char CheckE[offsetof(CVehicleBank, m_E9C90) == 0xE9C90 ? 1 : -1];
typedef char CheckI[offsetof(CVehicleBank, m_E6C80) == 0xE6C80 ? 1 : -1];

// What 0x110420 reaches through the snapshot session and the crash-cue lists (placeholder views).
struct CSessionPeerView { char pad00[4]; };
struct CPeerView
{
    virtual int v0();
    virtual int v1();
    virtual int v2();
    virtual int v3();
    virtual int v4();
    virtual int v5();
    virtual int v6();
    virtual int v7();
    virtual int v8();
    virtual int v9();
    virtual int v10();
    virtual int v11();
    virtual int v12();
    virtual int v13();
    virtual int v14();
    virtual int v15();
    virtual int v16();
    virtual int v17();
    virtual int v18();
    virtual int v19();
    virtual int v20();
    virtual int v21();
    virtual int v22();
    virtual int v23();
    virtual int v24();
    virtual int v25();
    virtual int v26();
    virtual int v27();
    virtual int v28();
    virtual int v29();
    virtual int v30();
    virtual int v31();
    virtual int v32();
    virtual int v33();
    virtual int v34();
    virtual int v35();
    virtual int Mode();
    virtual int SubMode();
    virtual int v38();
    virtual int v39();
    virtual int v40();
    virtual int v41();
    virtual int v42();
    virtual int v43();
    virtual bool Active();
};
struct CSessionView { char pad000[0x1B8]; CPeerView *m_peer; };   // +0x1B8: object with vtable slots 36 (Mode), 37 (SubMode), 44 (Active)
struct SCueRec { unsigned short m_id; unsigned char m_vec; unsigned char pad03; };    // 4 bytes
#define g_netPlayers IN_OBJECT(g_netSession, 0x8, int *(*)[])  // 0x00572988 (g_netSession.m_players)
#define g_cueRows IN_OBJECT(g_world, 0x128c86, unsigned char *)  // 0x00737686
#define g_cueCounts IN_OBJECT(g_world, 0x128c88, unsigned char ***)  // 0x00737688
#define g_cueRecs IN_OBJECT(g_world, 0x128c8c, SCueRec ****)  // 0x0073768C
#define g_cueMatrices IN_OBJECT(g_world, 0x128c78, char **)  // 0x00737678 (0x40 bytes per matrix)
struct CStreamIndexView { char pad00[0x3C]; char *m_vectors; };    // +0x3C (0x70 bytes per vector)
struct CSlot5 { char type, dirty, index, pad03; const void *model, *vec; void *obj; char pad10[0x20]; };
struct CNetRacerSlot { char pad0000[0x19BC]; signed char m_player; char pad19BD[0x1AB0 - 0x19BD]; };
// The net racer slots at 0x0074A7C0 (right after the AI drivers, g_raceState.aiDrivers[5]), counted by g_raceState+0x44.
#define NetRacerSlots() ((CNetRacerSlot *)&g_raceState.aiDrivers[5])
// m3v: an object of its own. Indexed from the single int g_netStampLead8 0x3EBDC0 it ran over whatever the link puts behind
// that int (in our whole-program link g_worldStreams, whose -1 words became 0).
extern int g_netStampWords[28];                 // 0x003EBDCC (image: all -1)
#define NetStamp(i) (g_netStampWords[(i) - 3])  // i counts from 0x003EBDC0
bool Func_122710(CVehicle *car);                // 0x00122710 (car=ESI; src/traffic/C_vt_003B1188.cpp)

static __forceinline void Clear6(int *p)
{
    memset(p, 0, 6 * sizeof(int));
}

// esc593: the realigned frame of 0x110420 from a call-free forceinline helper, not a dead CVec4 in the body
// (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void EntityTableAlign16()
{
    CVec4 align;                        // dead: the game realigns this frame (and esp,-16)
    (void)align;
}

// The local player's car record 'i', or null when there is none.
static __forceinline CLocalSlot *LocalCarAt(int i)
{
    return i < g_localCountA ? &g_localSlotA + i : 0;
}

// h5v (45 holds, 76 forms): the game's section count is an int (`movsx edi` / `test edi,edi`); `int n` gives those rows but
// scores 50, because ours then keeps g_cueCounts[sec] across the i loop (guard + do-while, accessors, row pointers, index
// types and every loop spelling: no change).
// i1v (45, no change, ~250 builds): the cue rows / counts / records / matrices as fields of g_crashPropTable 0x737674
// (SCrashPropTable, debug/entitymgr.h), which they are, give the same 45; CONV_EXPOSE(sec) 90, short sec 62, unsigned sec 56.
// FUNCTION: 0x00110420 ResetEntityTable (m3v 39 -> MATCH in the harness: `int n` and a volatile read of sec in the j loop's test, neither alone
// better. History: j1p 45 -> 39: the -1 at bank +0xE9CA8 is a memset of the four id bytes (stored in front of the
// next memset's zero, as in the game). Left: g_cueCounts[sec] kept across the inner loop (the game reads it again each turn; ~75 forms,
// `int n` gives the game's movsx but 44). Older: best score 45 (h3c:73 -> 45: LocalCarAt(0) accessor, `n = 19` before the id read, start before n in the else arm, `short n` (as the game's index fields), an `index` local per section turn; ~60 forms of the cue walk (accessors, helpers, copies of sec, loop kinds) leave the i-loop unchanged) (esc319: 91 -> 73: returns bool true (the game ends `mov al,1`; behaviour fix), the cue-section loop runs on its own copy `sec` of start (start then stays in EAX to the join, spilled once), and `(start = blk->section) > 0` then start-- (dec eax, not lea); left: the i-loop of the cue walk: ours hoists g_cueCounts[sec] out of it (the game reloads [esp+8] and the row each i, so ours pads/jmps an aligned head), g_localCountA in EDI/ECX vs the game's ESI/EAX, the xor eax,eax before the -1 store); older: register allocation of the prologue: the game holds -1 in EAX and 0 in EDX across the 28 net-stamp tests and the 0..5 zero loops use ESI/EDI copies of the pointer (inlined 6-dword clear), ours holds -1 in ESI and 0 in EAX and keeps the loop pointer in ECX; convention (EBX table, and esp,-16 via a dead CVec4) and body shape are otherwise alike; tried: stack-param/ALIGN_PROVIDER, dead CVec4 local, Clear6 forceinline, do-while loops)
// Resets the whole entity table of the world (the argument is the table, in EBX): clears the net stamps,
// the car records and the slot pools, binds every racer's slot and adds the crash-cue slots of the
// sections around the local player.
bool ResetEntityTable(CVehicleBank *bank)
{
    char *b = (char *)bank;
    EntityTableAlign16();
    // Net stamps that are still -1 become 0.
    if (NetStamp(3) == -1)
        NetStamp(3) = 0;
    if (NetStamp(5) == -1)
        NetStamp(5) = 0;
    if (NetStamp(4) == -1)
        NetStamp(4) = 0;
    if (NetStamp(6) == -1)
        NetStamp(6) = 0;
    if (NetStamp(7) == -1)
        NetStamp(7) = 0;
    if (NetStamp(30) == -1)
        NetStamp(30) = 0;
    if (NetStamp(18) == -1)
        NetStamp(18) = 0;
    if (NetStamp(20) == -1)
        NetStamp(20) = 0;
    if (NetStamp(8) == -1)
        NetStamp(8) = 0;
    if (NetStamp(19) == -1)
        NetStamp(19) = 0;
    if (NetStamp(21) == -1)
        NetStamp(21) = 0;
    if (NetStamp(9) == -1)
        NetStamp(9) = 0;
    if (NetStamp(13) == -1)
        NetStamp(13) = 0;
    if (NetStamp(14) == -1)
        NetStamp(14) = 0;
    if (NetStamp(15) == -1)
        NetStamp(15) = 0;
    if (NetStamp(17) == -1)
        NetStamp(17) = 0;
    if (NetStamp(16) == -1)
        NetStamp(16) = 0;
    if (NetStamp(10) == -1)
        NetStamp(10) = 0;
    if (NetStamp(11) == -1)
        NetStamp(11) = 0;
    if (NetStamp(12) == -1)
        NetStamp(12) = 0;
    if (NetStamp(25) == -1)
        NetStamp(25) = 0;
    if (NetStamp(22) == -1)
        NetStamp(22) = 0;
    if (NetStamp(23) == -1)
        NetStamp(23) = 0;
    if (NetStamp(24) == -1)
        NetStamp(24) = 0;
    if (NetStamp(26) == -1)
        NetStamp(26) = 0;
    if (NetStamp(29) == -1)
        NetStamp(29) = 0;
    if (NetStamp(27) == -1)
        NetStamp(27) = 0;
    if (NetStamp(28) == -1)
        NetStamp(28) = 0;
    {
        int *p = (int *)(b + 0x1D848);
        int n = 2;
        do {
            Clear6(p);
            p = (int *)((char *)p + 0x4AD0);
        } while (--n);
    }
    {
        int *p = (int *)(b + 0x26DE8);
        int n = 5;
        do {
            Clear6(p);
            p = (int *)((char *)p + 0x1580);
        } while (--n);
    }
    {
        int *p = (int *)(b + 0x2D968);
        int n = 5;
        do {
            Clear6(p);
            p = (int *)((char *)p + 0x1560);
        } while (--n);
    }
    {
        int *p = (int *)(b + 0x34448);
        int n = 64;
        do {
            Clear6(p);
            p = (int *)((char *)p + 0x2430);
        } while (--n);
    }
    memset(&bank->m_E9CA8, 0xFF, sizeof(bank->m_E9CA8));    // four byte ids (SMgrBlast::m_ids), 0xFF = free
    bank->m_1CB70 = 0;
    bank->m_1CB74 = 0;
    bank->m_E9C90 = 0;
    bank->m_E6C80[0] = 0;
    bank->m_E6C80[1] = 0;
    bank->m_E6C80[2] = 0;
    bank->m_E6C80[3] = 0;
    memset(b + 0x70, 0, 0x3960 * 4);
    memset(b + 0xE5F0, 0, 0x3960 * 4);
    memset(b + 0xE6C90, 0, 0xC00 * 4);
    for (int i = 0; i < 0x40; i++) {
        char *e = (char *)&bank->m_extra[i];
        Func_122710((CVehicle *)e);
        memset(e + 0x1360, 0, 0x80);
        memset(e + 0x13E0, 0, 0x1040);
        *(int *)(e + 0x2420) = 0;
        *(int *)(e + 0x2424) = 0;
        e[0x2428] = 0;
        e[0x2429] = 0;
        e[0x242B] = 0;
        e[0x242C] = 1;
    }
    for (int i = 0; i < 0x40; i++)
        bank->m_zero[i] = 0;
    bank->m_E9C98[0] = 0;
    bank->m_E9C98[1] = 0;
    bank->m_E9C98[2] = 0;
    bank->m_E9C98[3] = 0;
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)bank->m_rumble[i]);
    for (int i = 0; i < 0x40; i++)
        Func_1068A0((CRumbleSlotB *)bank->m_rumbleB[i]);
    for (int i = 0; i < 6; i++) {
        b[0x60 + i] = 0;
        memset(b + i * 0x10, 0, 6);
    }
    CEntityTable *table = (CEntityTable *)bank;
    bank->m_E6C80[0] = g_raceState.numLocal;
    for (int i = 0; i < bank->m_E6C80[0]; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        table->InitRacerSlot(racer, i);
        *(char **)((char *)racer + 0x2440) = bank->m_primary[i];
        bank->m_1CB70++;
    }
    bank->m_E6C80[1] = g_raceState.numRemote;
    for (int i = 0; i < bank->m_E6C80[1]; i++) {
        CAIDriverSlot *drv = &g_raceState.aiDrivers[i];
        table->InitRacerSlot((CRacer *)drv, i);
        *(CBankCarA **)((char *)drv + 0x2440) = &bank->m_groupA[i];
        bank->m_1CB70++;
    }
    bank->m_E6C80[2] = *(int *)((char *)&g_raceState + 0x44);
    for (int i = 0; i < bank->m_E6C80[2]; i++) {
        CNetRacerSlot *net = &NetRacerSlots()[i];
        table->InitRacerSlot((CRacer *)net, i);
        *(CBankCarB **)((char *)g_netPlayers[net->m_player] + 0x6F4) = &bank->m_groupB[i];
        bank->m_1CB70++;
    }
    if (!((CSessionView *)g_session)->m_peer->Active()) {
        CPeerView *peer = g_session ? ((CSessionView *)g_session)->m_peer : 0;
        int start;
        int n;                          // sections to walk
        if (peer && (peer->Mode() == 6 || peer->SubMode() == 3 || peer->SubMode() == 4
                     || peer->SubMode() == 5)) {
            CLocalSlot *local = LocalCarAt(0);
            n = 19;
            int id = ((char *)local)[0x216];
            SStreamBlock *blk;
            if (id >= 0 && (blk = g_worldStreams[0].ReadyB(id)) != 0 && (start = blk->section) > 0)
                start--;
            else
                start = g_streamIndex->m_numSections - 1;
        } else {
            start = 0;
            n = g_streamIndex->m_numSections;
        }
        int sec = start;
        for (; n > 0; n--) {
            for (int i = 0; i < g_cueRows; i++) {
                // m3v: sec is read through volatile here only to make the compiler load it, and with it the row, again at
                // every test, as the game does (0x1105E4, 0x110662). Without it the row is kept across the loop (44).
                for (int j = 0; j < g_cueCounts[*(MATCH_VOLATILE int *)&sec][i]; j++) {
                    SCueRec *rec = &g_cueRecs[sec][i][j];
                    CSlot5 *slot = (CSlot5 *)&table->slots[bank->m_1CB70];
                    slot->obj = rec;
                    slot->type = 5;
                    slot->model = g_cueMatrices + (rec->m_id << 6);
                    slot->vec = ((CStreamIndexView *)g_streamIndex)->m_vectors + rec->m_vec * 0x70;
                    slot->dirty = 0;
                    slot->index = 0;
                    InitCrashSlot((CEntitySlot *)slot);
                    bank->m_1CB70++;
                }
            }
            sec = (sec + 1) % g_streamIndex->m_numSections;     // read again, as in the game (0x110A7E)
        }
    }
    for (int i = 0; i < bank->m_1CB70; i++)
        LinkSlot(table, i);
    return true;
}

// FUNCTION: 0x00110ad0
int __cdecl CompareFloatsDescending(const float *a, const float *b)
{
    if (*b > *a)
        return -1;
    return 1;
}

// An object of one of the table's six pools: only the vtable's slot 1 (Release) is called here.
struct CPoolObject
{
    virtual void V0();
    virtual void Release();             // slot 1 (+0x04)
};
// The six pools of the entity table, as seen by 0x111140 (the pool 3 and pool 4 ranges overlap, so they are
// addressed by byte offset): base offset, object stride, and the counts at +0xE6C80..+0xE6C88.
struct CPoolTableView
{
    char pad00[0xE6C80];
    int  count0;                        // +0xE6C80
    int  count1;                        // +0xE6C84
    int  count2;                        // +0xE6C88

    CPoolObject *Obj(int base, int stride, int i) { return (CPoolObject *)((char *)this + base + i * stride); }
};

// FUNCTION: 0x00111140
// Releases every object of the table's pools (the first three are filled up to their counts).
void ReleasePools(CPoolTableView *t)
{
    for (int i = 0; i < t->count0; i++)
        t->Obj(0x1CB80, 0x4AD0, i)->Release();
    for (int i = 0; i < t->count1; i++)
        t->Obj(0x26120, 0x1580, i)->Release();
    for (int i = 0; i < t->count2; i++)
        t->Obj(0x2CCA0, 0x1560, i)->Release();
    for (int i = 0; i < 0x40; i++)
        t->Obj(0x33780, 0x2430, i)->Release();
    for (int i = 0; i < 0x20; i++)
        t->Obj(0xC4380, 0x780, i)->Release();
    for (int i = 0; i < 0x40; i++)
        t->Obj(0xD3380, 0x4E0, i)->Release();
}

// One link entry of the entity table: 8 bytes, two per slot; 'id' names the slot it belongs to.
struct SLinkEntry
{
    int   a;                            // +0
    short id;                           // +4
    short b;                            // +6
};
// The table as UnlinkSlot sees it: three groups of 0x990 link entries from +0xE5F0, the slot count and the
// per-group link count.
struct CLinkTableView
{
    char       pad00[0xE5F0];
    SLinkEntry link[3 * 0x990];        // +0xE5F0
    int        slotCount;               // +0x1CB70
    int        linkCount;               // +0x1CB74
};

// One end of a slot's extent on an axis: the sorted-axis lists (three of 0x990 entries) keep a min and a max
// entry per slot ('id' names the slot, 'isMin' tells the ends apart).
struct SAxisEnd
{
    float          value;               // +0
    unsigned short id;                  // +4
    char           isMin;               // +6
    char           pad07;
};
struct CAxisTableView
{
    char           pad00[0xE5F0];
    SAxisEnd       axis[3][0x990];      // +0xE5F0
    int            slotCount;           // +0x1CB70
    int            linkCount;           // +0x1CB74 entries per axis
};

// One slot of the entity table as 0x111850 copies it down: the two header bytes, the index byte at +2
// (the effect pool slot of kinds 6 and 7), three pointers and two vectors.
struct SRetSlot
{
    char    type;                       // +0x00
    char    dirty;                      // +0x01 1 = retire this slot
    unsigned char index;                // +0x02
    char    pad03;
    void   *model;                      // +0x04
    void   *vec;                        // +0x08
    void   *obj;                        // +0x0C
    CVec4   lanes0;                     // +0x10
    CVec4   lanes1;                     // +0x20
};
struct SCuePoolEntry { char pad00[0x220]; unsigned *m_220; char pad224[0x780 - 0x224]; };
// The table as 0x111850 sees it.
struct CRetireView
{
    char           pad00[0x70];
    SRetSlot       slots[0x4C8];                // +0x70
    char           pad_links[0x1CB70 - 0xE5F0];
    int            slotCount;                   // +0x1CB70
    char           pad1CB74[0xC4380 - 0x1CB74];
    SCuePoolEntry  cuePool[0x20];               // +0xC4380 (the effect objects)
    char           padD3380[0xE6B80 - 0xD3380];
    CCarObject    *objects[64];                 // +0xE6B80 tracked objects
    char           padE6C80[0xE6C8C - 0xE6C80];
    int            objectCount;                 // +0xE6C8C
    char           padE6C90[0xE9C98 - 0xE6C90];
    unsigned __int64 busyMask7;                 // +0xE9C98
    unsigned __int64 busyMask6;                 // +0xE9CA0
};
typedef char CheckOff_CRetireView[offsetof(CRetireView, busyMask6) == 0xE9CA0 ? 1 : -1];

// FUNCTION: 0x00111850 RetireFinishedSlots
// (esc569: MATCH, 8 -> 0, by calling the real UnlinkSlot 0x111BD0 body below instead of the driver's opaque
// stand-in: the two spill slots (i, strided slot pointer) had come out swapped; earlier forms (loops, hoisted
// locals, permuter 1740 variants, esc325's "spill-colouring tie") all stayed at 8. The spill colouring follows the
// callee's real register use, not only this function's webs.)
// Retires every slot flagged dirty: releases its object, removes it from the tracking lists, unlinks it
// and moves the last slot down over it (table=ESI).
void RetireFinishedSlots(CRetireView *t)
{
    SRetSlot *s;
    SRetSlot *last;
    int n;
    int i = 0;
    while (i < t->slotCount) {
        s = &t->slots[i];
        if (s->dirty == 1) {
            t->slotCount--;
            if (s->type == 4) {
                if (g_fe_5A3759)
                    g_trafficDrivers[*((unsigned char *)s->obj + 0x2429)].m_16c = 0;
                ((CCarObject *)s->obj)->Reset();
                for (n = 0; n < t->objectCount; n++) {
                    if (t->objects[n] == (CCarObject *)s->obj)
                        break;
                }
                int lastObj = t->objectCount - 1;
                t->objectCount = lastObj;
                t->objects[n] = t->objects[lastObj];
            } else if (s->type == 6) {
                CCrashObj *o = (CCrashObj *)s->obj;
                SCueTable *ct = &g_crashCueTable;
                unsigned *cue = o->m_220;
                int c = 0;
                if (ct->count > 0) {
                    unsigned *p = ct->cues;
                    do {
                        if (cue == p)
                            break;
                        c++;
                        p++;
                    } while (c < ct->count);
                }
                ct->count--;
                unsigned *dst = &ct->cues[c];
                *dst = ct->cues[ct->count];
                int k = 0;
                SCuePoolEntry *e = t->cuePool;
                do {
                    if (e->m_220 == &ct->cues[ct->count]) {
                        t->cuePool[k].m_220 = dst;
                        break;
                    }
                    k++;
                    e++;
                } while (k < 0x20);
                t->busyMask6 &= ~((unsigned __int64)1 << s->index);
                o->Release();
            } else if (s->type == 7) {
                t->busyMask7 &= ~((unsigned __int64)1 << s->index);
                ((CCrashObj *)s->obj)->Release();
            }
            UnlinkSlot((CEntityTable *)t, i);
            if (i != t->slotCount) {
                last = &t->slots[t->slotCount];
                s->type = last->type;
                s->dirty = last->dirty;
                s->index = last->index;
                s->model = last->model;
                s->vec = last->vec;
                s->obj = last->obj;
                s->lanes0 = last->lanes0;
                s->lanes1 = last->lanes1;
                if (s->type == 3) {
                    ((CCrashCar *)s->obj)->m_slot = (CEntitySlot *)s;
                } else if (g_fe_5A3759 && s->type == 4) {
                    g_trafficDrivers[*((unsigned char *)s->obj + 0x2429)].m_16c = (int)s;
                }
            }
        } else {
            i++;
        }
    }
}

// FUNCTION: 0x00111ac0
// Appends the min and max ends of a slot's x, y and z extents to the three sorted-axis lists.
void LinkSlot(CEntityTable *table, int slotIndex)
{
    CAxisTableView *view = (CAxisTableView *)table;
    float xMin = table->slots[slotIndex].x0, xMax = table->slots[slotIndex].x1;
    SAxisEnd *end = &view->axis[0][view->linkCount];
    end->id = (unsigned short)slotIndex;
    end->value = xMin;
    end->isMin = 1;
    end = &view->axis[0][view->linkCount + 1];
    end->id = (unsigned short)slotIndex;
    end->value = xMax;
    end->isMin = 0;
    float yMin = table->slots[slotIndex].f14, yMax = table->slots[slotIndex].f24;
    end = &view->axis[1][view->linkCount];
    end->id = (unsigned short)slotIndex;
    end->value = yMin;
    end->isMin = 1;
    end = &view->axis[1][view->linkCount + 1];
    end->id = (unsigned short)slotIndex;
    end->value = yMax;
    end->isMin = 0;
    float zMin = table->slots[slotIndex].z0, zMax = table->slots[slotIndex].z1;
    end = &view->axis[2][view->linkCount];
    end->id = (unsigned short)slotIndex;
    end->value = zMin;
    end->isMin = 1;
    end = &view->axis[2][view->linkCount + 1];
    end->id = (unsigned short)slotIndex;
    end->value = zMax;
    end->isMin = 0;
    view->linkCount += 2;
}

// FUNCTION: 0x00111bd0
// (ddc: matches, compiled unconditionally now (was B3_MVP-only); RestartDriver 0x111680 still matches, and the
// driver's HarnessEntry71 calls it as RetireFinishedSlots does (table EDX, index EDI). Earlier: index in ESI and
// the scan counter in EDI, swapped vs the game. esc569: named UnlinkSlot (surfaces.h) instead of func_00111BD0,
// so RetireFinishedSlots and 0x111680 call this body rather than the driver stand-in.)
// Removes the two link entries of slot 'index' from each axis list, then renames the last slot's entries to 'index'.
void UnlinkSlot(CEntityTable *table, int index)
{
    CAxisTableView *view = (CAxisTableView *)table;
    for (int axis = 0; axis < 3; axis++) {
        int pos = 0;
        while ((short)view->axis[axis][pos].id != index)
            pos++;
        if ((short)view->axis[axis][pos + 1].id != index) {
            do {
                view->axis[axis][pos] = view->axis[axis][pos + 1];
                pos++;
            } while ((short)view->axis[axis][pos + 1].id != index);
        }
        for (; pos < view->linkCount - 2; pos++)
            view->axis[axis][pos] = view->axis[axis][pos + 2];
    }
    view->linkCount -= 2;
    for (int axis = 0; axis < 3; axis++) {
        for (int pos = 0; pos < view->linkCount; pos++) {
            if ((short)view->axis[axis][pos].id == view->slotCount)
                view->axis[axis][pos].id = (unsigned short)index;
        }
    }
}

// The objects the entity table owns (64 of 0x4E0 bytes from +0xD3380): the car they are bound to (+0x2B0), a score (+0x2B4),
// the part (+0x2B8) and kind (+0x2BA) of that car they follow.
struct CMgrObj
{
    virtual void v0();
    virtual void v1();
    virtual void Release(int racerIndex, int zero);     // slot 2 (+8)
    char          pad04[0x1D0 - 0x04];
    char          m_1D0;                // +0x1D0 (its address goes into the slot's +8)
    char          pad1D1[0x204 - 0x1D1];
    const CMatrix *m_204;               // +0x204 the model the slot copies
    char          pad208[0x210 - 0x208];
    char          m_210;                // +0x210 nonzero = tells the object to release
    char          pad211[0x218 - 0x211];
    signed char   m_218;                // +0x218
    char          pad219[0x2B0 - 0x219];
    CCarObject   *m_target;             // +0x2B0
    float         m_score;              // +0x2B4
    short         m_part;               // +0x2B8
    unsigned char m_kind;               // +0x2BA (0x111340: movzx)
    char          pad2BB[0x4E0 - 0x2BB];
};
// 0x001069C0 (part=EAX, car=ECX, obj=ESI, kind on the stack, ret 4; C_vt_003B1108.cpp): binds the object to a car; returns true (AL, unused by the callers).
bool __stdcall BindMgrObj(CCarObject *car, int part, char kind, CMgrObj *obj);
struct CMgrView
{
    char             pad00[0x70];
    SRetSlot         slots[0x990];      // +0x70
    int              slotCount;         // +0x1CB70
    char             pad1CB74[0xD3380 - 0x1CB74];
    CMgrObj          objs[64];          // +0xD3380
    char             padE6B80[0xE9C98 - 0xE6B80];
    unsigned __int64 used;              // +0xE9C98 bit per object in use
};
typedef char CheckSize_CMgrObj[sizeof(CMgrObj) == 0x4E0 ? 1 : -1];
typedef char CheckOff_CMgrView[offsetof(CMgrView, used) == 0xE9C98 && offsetof(CMgrView, objs) == 0xD3380 ? 1 : -1];

// FUNCTION: 0x00111340 CarMgrFind
// Binds a free object of the table to 'car' (the first clear bit of the in-use mask), or when all 64 are taken
// takes over the one with the highest score; returns the object (0 if none), with its entity slot (kind 7) set up.
CCarView *__stdcall CarMgrFind(CCarMgr *mgr, CCarView *car, int part, int kind)
{
    CMgrView *m = (CMgrView *) mgr;
    CMgrObj *obj;
    CMgrObj *c = (CMgrObj *) car;
    if (m->used == ~0ULL) {
        float best = -1.0f;
        int idx;
        {
            int i = 0;
            while (i < 64) {
                if (best < m->objs[i].m_score) {
                    best = m->objs[i].m_score;
                    idx = i;
                }
                i++;
            }
        }
        obj = &m->objs[idx];
        // esc510: kind and part read through m->objs[idx] (the game addresses them off the table row, the target
        // off obj) and the part re-read in each case.
        switch (m->objs[idx].m_kind) {
        case 0 :
            ((char *) obj->m_target->partState)[m->objs[idx].m_part + 0x4AC] = 4;
            break;
        case 1 :
            obj->m_target->partState->state[m->objs[idx].m_part] = 4;
            break;
        }
        BindMgrObj((CCarObject *) car, part, (char) kind, obj);
        if (c->m_210) {
            obj->Release(c->m_218, 0);
        }
        {
            int i = 0;
            while (i < m->slotCount) {
                SRetSlot *s = &m->slots[i];
                if (s->type == 7) {
                    if (s->index == idx) {
                        s->model = (void *) obj->m_204;
                        s->vec = &obj->m_1D0;
                        s->dirty = 0;
                        InitCrashSlot((CEntitySlot *) s);
                        return (CCarView *) obj;
                    }
                }
                i++;
            }
        }
    } else {
        unsigned __int64 bit = 1;
        int i;
        for (i = 0; i < 64; ++i) {
            if ((m->used & bit) == 0) {
                break;
            }
            bit <<= 1;
        }
        if (i == 64) {
            return 0;
        }
        m->used |= bit;
        obj = &m->objs[i];
        BindMgrObj((CCarObject *) car, part, kind, obj);
        if (c->m_210) {
            obj->Release(c->m_218, 0);
        }
        SRetSlot *s = &m->slots[m->slotCount];
        s->type = 7;
        s->obj = obj;
        s->model = (void *) obj->m_204;
        s->vec = &obj->m_1D0;
        s->dirty = 0;
        s->index = i;
        InitCrashSlot((CEntitySlot *) s);
        LinkSlot((CEntityTable *) m, m->slotCount);
        m->slotCount++;
    }
    return (CCarView *) obj;
}

// FUNCTION: 0x00111620 ?AddCrashedCar@CEntityTable@@QAEXPAUCCrashCar@@@Z
void CEntityTable::AddCrashedCar(CCrashCar *car)
{
    CEntitySlot *s = &slots[Count()];
    s->model = &car->m_world;
    s->obj = (CCarObject *)car;
    s->type = 3;
    *(char **)((char *)s + 8) = car->m_body + 0xE80;
    s->dirty = 0;
    ((char *)s)[2] = 0;
    car->m_slot = s;
    InitCrashSlot(s);
    LinkSlot(this, Count());
    *(int *)((char *)this + 0x1CB70) += 1;
}

// What 0x111230 reads of a racer: the pose it copies (+0x1798), its kind (+0x1920) and slot (+0x19BC).
struct CRacerPoseView
{
    char            pad0000[0x1798];
    CMatrix       **m_pose;             // +0x1798
    char            pad179C[0x1920 - 0x179C];
    int             m_kind;             // +0x1920 0, 1, 2: which of the three object pools the car lives in
    char            pad1924[0x19BC - 0x1924];
    signed char     m_slot;             // +0x19BC
};

// FUNCTION: 0x00111230
// Binds the racer's pool vehicle (kind 0: pool at +0x1CB80, 1: +0x26120, 2: +0x2CCA0) to its entity slot,
// copies the racer's pose into the vehicle and initialises the slot.
// The look matrix is copied row by row through a pointer local: that puts the NormaliseLook push after the third store.
void CEntityTable::InitRacerSlot(CRacer *racer, int index)
{
    CONV_STACK(racer);
    CONV_STACK(index);
    CRacerPoseView *r = (CRacerPoseView *)racer;
    CVtCar *vehicle;
    switch (r->m_kind) {
    case 0:
        vehicle = (CVtCar *)((char *)this + 0x1CB80 + index * 0x4AD0);
        break;
    case 1:
        vehicle = (CVtCar *)((char *)this + 0x26120 + index * 0x1580);
        break;
    case 2:
        vehicle = (CVtCar *)((char *)this + 0x2CCA0 + index * 0x1560);
        break;
    }
    ((CPlayerCar *)vehicle)->SetInput((CPlayerInput *)racer);
    CEntitySlot *slot = &slots[r->m_slot];
    switch (r->m_kind) {
    case 0:
        slot->type = 2;
        break;
    case 1:
        slot->type = 0;
        break;
    case 2:
        slot->type = 1;
        break;
    }
    slot->obj = (CCarObject *)vehicle;
    CMatrix pose;
    pose = **r->m_pose;
    CMatrix *matrix = vehicle->m_matrix;
    *matrix = pose;
    CMatrix *look = &vehicle->m_70;
    look->row[0] = pose.row[0];
    look->row[1] = pose.row[1];
    look->row[2] = pose.row[2];
    look->row[3] = pose.row[3];
    NormaliseLook(look);
    ((CPlayerCar *)vehicle)->Func_11F890(0, 0);
    slot->model = ((CVtCar *)slot->obj)->m_matrix;
    *(char **)((char *)slot + 8) = (char *)slot->obj + 0x1D0;
    slot->dirty = 0;
    ((char *)slot)[2] = (char)index;
    InitCrashSlot(slot);
}

// FUNCTION: 0x0010fbc0 ?Category@CEntitySlot@@QBEHXZ
int CEntitySlot::Category() const
{
    int mine = g_raceState.racerPool[0].progress.slot;
    switch (type) {
    case 0:
    case 2:
        return 0;
    case 1:
        return 1;
    case 3:
        return 2;
    case 4:
        return (((int)*((char *)obj + 0x242B) != mine) ? 2 : 0) + 3;
    case 5:
    case 6:
    case 7:
        return 6;
    }
    return 6;
}

// FUNCTION: 0x0010fc50 ?CollideKind@@YGHPBUCEntitySlot@@0@Z
int __stdcall CollideKind(const CEntitySlot *other, const CEntitySlot *self)
{
    CONV_STACK(other);
    int a = other->Category();
    int b = self->Category();
    if (a == 1 && b == 5) {
        if (*((char *)self->obj + 0x242B) == *((char *)*(char **)((char *)other->obj + 0x13F4) + 0x19BC))
            b = 4;
    } else if (b == 1 && a == 5) {
        if (*((char *)other->obj + 0x242B) == *((char *)*(char **)((char *)self->obj + 0x13F4) + 0x19BC))
            a = 4;
    }
    return g_collideKind[a][b];
}

// FUNCTION: 0x00112170 ?Func_112170@CCarView@@QAEX_NPAUCCarDamageView@@PAD@Z
void CCarView::Func_112170(bool hit, CCarDamageView *damage, char *player)
{
    CONV_STACK(player);
    if (hit)
        BreakerHit(player, (char *)this, &g_breakerState);
    *((char *)this + 0x13B8) = 0;
    if (m_242C && !damage->m_1023 && damage->m_1024)
        Func_125AC0();
    CCarView *towed = m_towed;
    if (towed) {
        *((char *)towed + 0x13B8) = 0;
        if (towed->m_242C && !towed->m_damage->m_1023 && towed->m_damage->m_1024)
            towed->Func_125AC0();
    }
}

// FUNCTION: 0x00111680
// Frees the entity slot of a traffic car: the last slot is moved into the hole and its owner re-pointed.
void RestartDriver(void *mgr, CB3TrafficVehicle *car)
{
    CEntityTable *table = (CEntityTable *)mgr;
    int index = ((char *)car->m_16c - (char *)table - 0x70) / (int)sizeof(CEntitySlot);
    *(int *)((char *)table + 0x1CB70) -= 1;
    UnlinkSlot(table, index);
    car->m_16c = 0;
    int last = table->Count();
    if (index != last) {
        CEntitySlot *src = &table->slots[last];
        CEntitySlot *dst = &table->slots[index];
        dst->type = src->type;
        dst->dirty = src->dirty;
        ((char *)dst)[2] = ((char *)src)[2];
        dst->model = src->model;
        *(int *)((char *)dst + 8) = *(int *)((char *)src + 8);
        *(int *)((char *)dst + 0xC) = *(int *)((char *)src + 0xC);
        *(CVec4 *)&dst->x0 = *(CVec4 *)&src->x0;
        *(CVec4 *)&dst->x1 = *(CVec4 *)&src->x1;
        if (dst->type == 3) {
            ((CCrashCar *)table->slots[index].obj)->m_slot = dst;
        } else if (g_fe_5A3759 && dst->type == 4) {
            g_trafficDrivers[*((unsigned char *)table->slots[index].obj + 0x2429)].m_16c = (int)dst;
        }
    }
}

// 0x00111750, solved in l2w (37 -> 0): the pair mark written once in each arm of the +0x2424 test (the compiler joins the copies but
// counts table, racer and the object twice). What was tried before (i9p, ~510 forms: with an `obj` local all 24 parameter orders give 97 (mgr
// goes to the stack), `X = e ? e : 0`, slot and object in one variable, count / slot pointers: none below 37. h2c (37, nothing kept): the `zero` block as a forceinline helper returning the object or taking it (97), taking otherSlot->obj per use (37), early return on !zero (37 / 42), `obj` as a reference to otherSlot->obj (37). g10 (37, nothing kept): the game's `mov ebp,[ebp+0xc]` sits between `test al,al` and `je` = the same load at the head of BOTH arms, merged at code generation (as the idx load between `test eax,eax` and `je`). Form `if (zero) { obj = otherSlot->obj; ..; return obj; } return otherSlot->obj;` reproduces the single hoisted load, `mov al,[esp+0x14]`, ret 8 and the found slot, but with obj in EAX (42; temps ecx/edx, `cmp byte [edx+0x2428],0`); a load placed BEFORE the `if` at source level (obj local 97, early-return 97, otherSlot reassigned in both arms 95 = hoisted by the optimiser, same code) moves mgr to the stack (ret 0xc); `res` set in both arms + one return 101 (obj EDX kept across the block, `mov eax,edx`, mgr on the stack); CONV_EXPOSE(found): no change. Open: what keeps the merged value out of the scratch rotation (the game: zero AL, obj EBP, m_2424 EAX, idx ECX, idx*12 EDX). f22a 44 -> 37: idx as `idx = n; if (..) idx -= 2; else idx -= 1;` with the m_6 store before the g_flowCars load (the game's `sub ecx,2` / `dec ecx` and store order). Left: mgr ESI / loop count EDI swapped (game regwebs: mgr w=5 gets ESI over the count w=9), and the game loads otherSlot->obj ONCE after the 114910 call into EBP (the slot's own register) before the `zero` branch and returns it, while ours re-reads it. Any single-load form (`obj` local, `otherSlot = otherSlot->obj` reuse, `other = ..` reuse, result variable with one return) puts obj in EAX and, with the plain slots[i] loop, moves mgr to the stack (97); with a `slots = table->slots` local mgr stays a register (49) but the lea is hoisted above the jle. No effect (37 each): parameter order (8 orders through a wrapper), a CEntityTable member (this=mgr; the game's call sites do set ESI last), no table/r copy locals, count local, do-while, row/col locals, direct [Category][Category]; worse: unsigned i 43, `!=` bound 43, slot pointer in the loop 73, `continue` form 67, count local at the top 99, found declared after the slot 114, positive if 80, inline find helper 201. Suspect: obj is a value the game's allocator sees as callee-saved (live across a call in the source, or the same variable as the slot in a form we have not found); mgr's ESI probably follows from it. esc537: an `obj = otherSlot->obj` local after the 114910 call (the game's EBP reuse) plus the m_6 store before the g_flowCars load: 108 (mgr goes back to the stack), reverted; esc500 93 -> 44: the aligned CarMgrCall 0x115130 now calls it through the inline BlastHitCar, so mgr is a register param again (ret 8); left: mgr and the loop count swap ESI/EDI against the game (register allocation only). Older: body shape and the 114910 call identical but LTCG passes mgr on the stack here (ret 0xc, mgr reloaded into EBP) while the game has mgr=ESI direct (ret 8); the loop count/row land in ESI instead of EDI; tried: CanCollide call (convention right, but not inlined), CanCollide marked inline, explicit g_collideTable[Category][Category], row/col locals, non-constant mgr in the driver; esc376: as a CEntityTable member (this=mgr, `this` declared last) the build is identical (93: racer still on the stack, table EDI); the game's tail order (g_slotPairs[idx].m_6 store before the g_flowCars[idx] load) 93 -> 100, plus an `obj = otherSlot->obj` local for the EBP reuse 112; all reverted; best score 93; f38ab: the count and the pair count as real members of a local view struct instead of `*(int *)((char *)table + K)` 37 (no effect), the same with an obj local 97; in the whole-program link racer is on the stack as well (ret 0xc) because of trafficmodels' aligned caller 0x19F560, so OnV21 0x26A70 needs that caller's call sites wrapped AND this function's ESI/EDI; docs/research/batches/f38ab.md)
// Marks pool car idx's pair record with the racer that hit it, unless the car is taken already.
static __forceinline void MarkSlotPair(int idx, CRacer *racer)
{
    // Only matching form (7 without): the game does not move the car load above the m_6 store. In the original both arrays are members
    // of one object (the entity manager, 0x60EA00), so the store may alias the load; here they are two globals.
    *(MATCH_VOLATILE char *) &g_slotPairs[idx].m_6 = 0;
    CPairFlowCar *c = (CPairFlowCar *) *(CFlowCar *MATCH_VOLATILE *) &g_flowCars[idx];
    if (!c->m_2428) {
        c->m_116B = 1;
        g_slotPairs[idx].m_5 = 0;
        g_slotPairs[idx].m_racer = racer;
    }
}

// FUNCTION: 0x00111750
CSlotCar *__stdcall Func_111750(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero)
{
    CEntityTable *table = (CEntityTable *) mgr;
    CSlotRacer *r = (CSlotRacer *) racer;
    CEntitySlot *found = 0;
    if (r->m_218 == -1) {
        r->m_218 = 0;
    }
    CEntitySlot *otherSlot = ((CSlotRacer *) other)->m_slot;
    for (int i = 0; i < table->Count(); i++) {
        if (table->slots[i].IsPlainCar()) {
            if ((void *)(table->slots[i]).obj == (void *) racer) {
                found = &table->slots[i];
                break;
            }
        }
    }
    int row = otherSlot->Category();
    if (!g_collideTable[row][found->Category()]) {
        return 0;
    }
    table->Func_114910(otherSlot, g_raceState.racerPool[0].progress.slot, r->m_218, 0, 1, 1);
    char *obj = (char *) otherSlot->obj;
    if ((char) zero) {
        // The last pool car, or the one before it when the other racer's car has just been added too.
        if (*(int *)(obj + 0x2424))
            MarkSlotPair(*(int *)((char *) table + 0xE6C8C) - 2, racer);
        else
            MarkSlotPair(*(int *)((char *) table + 0xE6C8C) - 1, racer);
    }
    return (CSlotCar *) obj;
}

// ---- 0x1135E0: contact response of two cars (p227_veh) ----
// What the response reads of a car (the entity slot's object): the previous-frame matrix copy, the velocity
// bookkeeping at +0x130, the world matrix (+0x204), the collision shape (+0x208) and a few state bytes.
struct CHitCar
{
    char          pad000[0x70];
    CMatrix       m_70;                 // +0x70
    char          padB0[0xC4 - 0xB0];
    float         m_C4;                 // +0xC4
    char          padC8[0x130 - 0xC8];
    CVec4         m_130;                // +0x130 (accumulates the positional drift since the last response)
    char          pad140[0x204 - 0x140];
    CMatrix      *m_matrix;             // +0x204
    CDebugShape  *m_shape;              // +0x208
    char          pad20C[0x210 - 0x20C];
    char          m_210;                // +0x210
    char          m_211;                // +0x211
    char          pad212[0x218 - 0x212];
    signed char   m_218;                // +0x218
};

// The block 0x10ABC0 consumes (collisionhull.h's CCollisionPair, formerly clashed with surfaces.h's name for the slot
// pair): both bodies' hull, matrices and the previous-frame matrices; the contact point and normal come back at +0x200/+0x1F0.
struct CHullPairBlock
{
    CDebugShape  *hullA;                // +0x000
    char          pad004[0x30 - 0x04];
    CMatrix       matrixA;              // +0x030
    CMatrix       prevMatrixA;          // +0x070
    char          padB0[0xF0 - 0xB0];
    CDebugShape  *hullB;                // +0x0F0
    char          padF4[0x120 - 0xF4];
    CMatrix       matrixB;              // +0x120
    CMatrix       prevMatrixB;          // +0x160
    char          pad1A0[0x1E0 - 0x1A0];
    int           flag;                 // +0x1E0
    int           hasDrift;             // +0x1E4
    char          pad1E8[0x1F0 - 0x1E8];
    CVec4         normal;               // +0x1F0
    CVec4         point;                // +0x200
};

// The slot pair (surfaces.h CSlotContact) seen as the contact result: point, normal, penetration, hit flag.
struct CHitResult
{
    CVec4         point;                // +0x00
    CVec4         normal;               // +0x10
    float         depth;                // +0x20
    char          pad24[0x2C - 0x24];
    bool          hit;                  // +0x2C
};

// 0x0010ABC0 GenerateContacts (vehicle_004.cpp; pair in EAX). CHullPairBlock is this file's view of the head of
// collisionhull.h's CCollisionPair (included further down).
// esc687: called by its real name through a cast. It used to be reached through a linker /alternatename alias
// (GenerateContactsFor): in the whole-program link the alias is an external reference LTCG cannot see through,
// which pinned GenerateContacts to its declared cdecl form (pair on the stack; game EAX). No esc568 wrapper is
// needed: the cast call written at the two sites keeps EAX as well (sublinks, batches/esc687.md).
struct CCollisionPair;
bool GenerateContacts(CCollisionPair *pair);
static __forceinline bool GenerateContactsCall(CHullPairBlock *block)
{
    return GenerateContacts((CCollisionPair *)block);
}
// 0x0010A490 (carB=EDI, carA=ESI, five stack arguments, ret 0x14): the impulse response; returns the strength and
// writes the force to apply to the first car.
float __stdcall Func_10A490(CHitCar *carB, CHitCar *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force);
extern int g_netClockTick;              // 0x004A1D9C

// FUNCTION: 0x001135e0 HandleCarContact (h5v 48 -> MATCH: driver without PIN_FUNC, 48 -> 11; the real Func_10A490 and
// VelocityAt linked (surfaces.bind.cpp), and `vel` first takes the VelocityAt result, then the difference, with `force`
// a local of its own. History, wrong harness: pushes of EDI/ESI are placed at entry here vs after the first matrix copies in the game (lazy saves), the game reads the VelocityAt result straight through EAX (movaps xmm1,[eax]) before the scale load while ours reloads it from the slot, and the game moves slotB->obj into EDI (mov edi,ecx) before the 0x10A490 call; the frame size, block layout, matrix copies, hull switch, contact call and force branch match; tried: scope-shared v/force slots, one shared force/velocity local, intrinsic vs Vec4Sub drift, assign-form VelocityAt)
void __stdcall HandleCarContact(void *world, CSlotContact *pair)
{
    CHitCar *carA = (CHitCar *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    CHullPairBlock c;
    c.matrixA = *carA->m_matrix;
    c.prevMatrixA = carA->m_70;
    c.hullA = carA->m_shape;
    c.matrixB = *slotB->model;
    c.prevMatrixB = *slotB->model;
    NormaliseLook(&c.prevMatrixB);
    CDebugShape *hull = 0;
    if (slotB->type == 3) {
        if (slotB->obj->body)
            hull = &slotB->obj->body->shape;
    } else if (slotB->IsCar()) {
        hull = slotB->obj->shape;
    }
    c.hullB = hull;
    c.flag = 1;
    CHitResult *res = (CHitResult *)pair;
    res->hit = GenerateContactsCall(&c);
    if (!res->hit)
        return;
    carA->m_211 = 1;
    if (carA->m_210) {
        ((CEntityTable *)world)->Func_114910(slotB, g_raceState.racerPool[0].progress.slot, carA->m_218, 1, 1, 1);
        ((CHitCar *)slotB->obj)->m_211 = 1;
        SContactWorld w = { world };
        Func_113960(w, pair);
        return;
    }
    res->point = c.point;
    res->normal = c.normal;
    if (c.hasDrift) {
        CVec4 dB, dA;
        dB.v = _mm_sub_ps(c.matrixB.row[3].v, slotB->model->row[3].v);
        dA.v = _mm_sub_ps(c.matrixA.row[3].v, carA->m_matrix->row[3].v);
        carA->m_130 = Vec4Add(carA->m_130, Vec4Sub(dA, dB));
    }
    CVec4 vel;
    vel = ((CPlayerCar *)carA)->VelocityAt(&res->point);
    CHitCar *carB = (CHitCar *)slotB->obj;
    float scale = carB->m_C4;
    vel.v = _mm_sub_ps(_mm_mul_ps(slotB->model->row[2].v, _mm_load1_ps(&scale)), vel.v);
    CVec4 force;
    float strength = Func_10A490(carB, carA, &res->point, &vel, &res->normal, g_netClockTick, &force);
    if (strength > 0.0f) {
        ((CCarEntity *)carA)->ApplyForce(force, res->point);
        res->depth = strength;
    } else {
        res->depth = 0.0f;
    }
}

// The hull test of a crashed pair: the matrix product and its row copy live in this helper, not in
// HandleCrashedPair's own scope, so that body's `and esp,-16` frame doesn't limit its callees' register
// parameters (R11: Func_1084E0 a=EAX, b=EDX, c=ECX as the game). inline_depth(1) below inlines this helper
// but keeps operator* (depth 2) out of line, as in the game.
// esc687 (esc568 wrapper): the call alone in a plain helper. Inside CrashedPairHulls (which holds the matrices and is
// expanded into the aligned HandleCrashedPair) Func_1084E0 0x1084E0 still lost a=EAX in the whole-program link
// (hubscan: this object, depth 1); with it 0x108EF0 matches there and 0x113890 scores 74 -> 60 in its harness.
static __forceinline bool CrashedHullTest(const CMatrix *m, void *hullB, int hullA)
{
    return Func_1084E0(hullB, hullA, m, 0, 0, 0);
}

static __forceinline bool CrashedPairHulls(const CEntitySlot *b, const CCarObject *objA, void *hullB, int hullA)
{
    CMatrix tmp = b->model->operator*(*(const CMatrix *)((char *)objA + 0x70));
    CMatrix m;
    for (unsigned i = 0; i < 4; ++i)
        *(__m128 *)&m.row[i] = *(__m128 *)&tmp.row[i];
    return CrashedHullTest(&m, hullB, hullA);
}

// A racer's slot (kinds 0 to 2). It takes the slot, so each inlined test reads the type again.
static __forceinline bool SlotIsRacer(const CEntitySlot *s)
{
    return s->type == 2 || s->type == 0 || s->type == 1;
}

// operator* is called out of line in the game.
#pragma inline_depth(1)
// h5v (40 holds, 27 forms): helper signatures, named or re-read slot pointers, matrix parameters by reference: 40 or more;
// the pins of HandleCrashedPair (54) and Func_113960 (50) have to stay.
// h8v: 40 -> 33, Func_1084E0's parameters are (b, c, a, s1, pt, dir) (47 in the whole-program relink).
// FUNCTION: 0x00113890
// (h12v 33 -> MATCH: the two hulls are read through the pair's slot array (slots[0] / slots[1]: the game's copy of pair->a
// in EDX), the type test is the inlined SlotIsRacer. History: h3c 40 unchanged: CrashedPairHulls taking (a, b), (a, b, objA), the pair or the car's matrix, hulls read before / after / inside: 40-50; CrashKindIsLow for the type test 67. w49s: 40 (w49r) re-measured after the harness fix; the game loads objA, adds 0x70 and pushes it, then reads hullA through a copy of pair->a (edx) and hullB, ours reads both hulls before the objA spill; `CEntitySlot *a = pair->a` / `*b` locals, hulls inside the call, hullB before hullA: 40, 40, 47, 47 (no change or worse); left: 6 moved + 6 regalloc rows (the pair->a reload in edx vs eax, hull load order); earlier: frame and copy shape: game frame 0x84, ours 0x94; game keeps objA in a stack slot [esp+8] before the matrix call and reads it after (ours keeps it in a register); game copies tmp to prod with inline movaps rows, ours too but at other offsets; tried: hull locals before/after the matrix, hulls inline in the call, objA after the matrix, prod = tmp (operator=, 96), CMatrix prod(tmp) and copy-ctor prod = tmp (84), block-scoped tmp (84), prod from the call directly (102); suspect: a missing local/slot that holds objA across the call; best score 84. esc348: the call to 0x114730 now matches (slot=ESI, world=EAX); what is left is Func_1084E0's c, which our build pushes (game ECX) since Func_111CD0 calls this through CrashedPairCall: 60 without that wrapper but then 0x114730 is 209 (Init vec on the stack), 74 with it; a forceinline wrapper around the Func_1084E0 call inside CrashedPairHulls (needs depth 2, which would inline operator*) is untried; esc367: score now 74, scorebisect confirms the 68 -> 74 step is esc348 (2d6a0f27), the deliberate trade for 0x114730 192 -> 159)
void __stdcall HandleCrashedPair(void *world, CSlotContact *pair)
{
    CONV_STACK(pair);           // h9v: pushed in the game; without this the whole-program link passes it in EBX (0x111CD0)
    CCarObject *objA = pair->a->obj;
    CEntitySlot *const *slots = &pair->a;       // the pair's two slots as an array: a, b
    int hullA = *(int *)((char *)slots[0] + 8);
    void *hullB = *(void **)((char *)slots[1] + 8);
    if (CrashedPairHulls(slots[1], objA, hullB, hullA)) {
        if (SlotIsRacer(pair->a))
            ScoreTakedownEvent(&objA->racer->progress);
        if (Func_114730(world, pair->b)) {
            if (pair->a->type < 8) {
                SContactWorld w = { world };
                Func_113960(w, pair);
            }
        }
    }
}
#pragma inline_depth()

// Tuning floats 0x112E70 reads (.data, image values: 0.1, 75, 20, 100, 2000, 0.1).
extern float g_carTrafficLift;          // 0x003EBE40 height of the bounce impulse point above the car
extern float g_carTrafficCrashMph;      // 0x003EBE44 impact (mph) x car+0x1534 above which a hit is a crash
extern float g_carTrafficCrashMphRep;   // 0x003EBE48 the same while the replay shows
extern float g_carTrafficImpulseScale;  // 0x003EBE6C
extern float g_carTrafficImpulseCap;    // 0x003EBE70
extern float g_carTrafficDepthScale;    // 0x003EBE74

template <class T> static inline T &TrafAt(void *p, int off) { return *(T *)((char *)p + off); }

// Game-mode rules (g_session+0x1B8), slot 21 (+0x54): told of every car-vs-traffic bounce (car, traffic object).
#define TRAF_DUMMY_VSLOT(n) virtual void s##n();
struct CTrafficHitRules
{
    TRAF_DUMMY_VSLOT(0) TRAF_DUMMY_VSLOT(1) TRAF_DUMMY_VSLOT(2) TRAF_DUMMY_VSLOT(3)
    TRAF_DUMMY_VSLOT(4) TRAF_DUMMY_VSLOT(5) TRAF_DUMMY_VSLOT(6) TRAF_DUMMY_VSLOT(7)
    TRAF_DUMMY_VSLOT(8) TRAF_DUMMY_VSLOT(9) TRAF_DUMMY_VSLOT(10) TRAF_DUMMY_VSLOT(11)
    TRAF_DUMMY_VSLOT(12) TRAF_DUMMY_VSLOT(13) TRAF_DUMMY_VSLOT(14) TRAF_DUMMY_VSLOT(15)
    TRAF_DUMMY_VSLOT(16) TRAF_DUMMY_VSLOT(17) TRAF_DUMMY_VSLOT(18) TRAF_DUMMY_VSLOT(19)
    TRAF_DUMMY_VSLOT(20)
    virtual void CarHitTraffic(void *car, void *traffic);  // slot 21
    TRAF_DUMMY_VSLOT(22) TRAF_DUMMY_VSLOT(23) TRAF_DUMMY_VSLOT(24)
    // slot 25 (CB3GameMode::V25, ret 0x10): a car-vs-car contact of kind 1 (plain bump), 3/5 (light/hard side
    // swipe), 4/6 (light/hard rear shunt) by `attacker` on `victim`; returns whether the mode took it (0x1121F0).
    virtual bool CarContact(int kind, void *attacker, void *victim, float strength);
};
#undef TRAF_DUMMY_VSLOT

#define g_raceMode4D5370 IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370

// h9v 222 -> 215: the racer test of the crash path through SlotIsRacer(pair->a). About 230 other builds (the six points
// through helpers, box and model read again at each use, no slotB local, other orders): none better.
// The ends of a traffic car's core segment along its length: its box pulled in by the radius (box[0]). Calls, not
// values: the game computes each sum again per component (0x1130FC, 0x113115).
static __forceinline float BoxRear(const CEntitySlot *slot)
{
    const float *box = *(const float **)((const char *)slot + 8);
    return box[6] + box[0];
}
static __forceinline float BoxFront(const CEntitySlot *slot)
{
    const float *box = *(const float **)((const char *)slot + 8);
    return box[2] - box[0];
}

// m12v (119 kept, 48 forms on m6v's 111): the variables share slots as in the game, only the order is off: from the top the game has qa / pos,
// outA, objB, then outB / info; ours outA, qa / pos, outB / info, objB. One more use of outA or objB, declaration orders, n / vA / vB in the
// outer block: same 111; pos in the outer block gives rules, objB and outA their slots but 0x10 more frame (218); pos merged with vA / rel /
// vB 207-228; d written by component, in equal arms or by copy 274-367; info outside its block 228; equal-arm stores for pair 111-146.
// s3x 119 -> 0, 37 builds: (1) 119 -> 25: `pair` read again from its home at the two last calls and no CONV_STACK_ASM(point) in
// ApplyImpulseCapped's harness copy (the pin let `pos` escape, so MinF's asm block counted 2 more references for it: 7 slots); (2) 25 -> 0: slotB->model
// read again through a reference for the last segment end.
// FUNCTION: 0x00112e70 ?Func_112E70@@ (history: m6v unchanged, 50 builds: 111 with two equal-arm ternaries (not kept):
// `SlotIsRacer(slotB ? pair->a : pair->a)` gives slotB a register and the game's reloads, `canCrash ? mb : mb` for qb.y. Left: pair ESI / slotB
// EDI exchanged and the slots of qa, outA, objB. i6v 138 -> 119: the push-out length its own local, splatted from its slot; about 90 forms (which name reads pair->b, slotB / objRef order, a second read of `mb`): slotB stays in ESI and pair in EDI, the game the reverse; i3v 158 -> 138: `mb` read before pb.y, the depth stored after speed, qa / qb / pa / pb declared in that order (about 400 climbed forms; left: slotB EDI and pair ESI, reversed here); h15v 210 -> 158: the box sums as calls per component, the segment ends written through a pointer, the car's own ends in two steps, `mb` read last, `+0x130` through a reference; 300 further combinations of these and of the local order stay at 158 (left: pair wants ESI and slotB EDI, qa / qb slots 0x70 / 0xa0). Older: h12v 215 -> 210: slotB declared in front of plain; older: h7v 375 -> 222: one shared `!canCrash` test (the plain arm jumps into the else arm; two separate tests 249), `sep` assigned, then reduced (its box read through slotB again), `speed` starting as mph, the six points declared before f in the order outA outB qa pb qb pa, f * row in all four products. Left: pair=ESI / slotB=EDI swapped, the box sums recomputed per component (ours CSEs them; an inline helper with pointers 237, a CVec2 constructor 355, box re-read through the slot 222). Older: w59e 409 -> 381: the crash-path dispatch `type == 2 || type == 0 || type == 1` is a bool first (`bool racerCar = ..; if (racerCar)`, w48f: a direct || chain laid the Func_10E580 arm first, the game has the CrashStart arm first and the same two tails; the conv DIFF lines for 0x10DCA0/0x10E580 were that layout swap, not a stand-in convention); tried again, worse: the sep box read through the slotB local (the game reads it from slotB's spill slot [esp+0x2c], but the frame then shrinks 0x2b4 -> 0x2a4: 398; pair->b is what keeps the frame the game's); left: pair=ESI/slotB=EDI swap (both webs 7 uses, game loads pair->a before pair->b, ours pair->b first), the extra 16-byte frame slot, box[6]+box[0] recomputed per component; w49s 439 -> 409 under the faithful ApplyImpulseCapped stand-in (w49r; its old 391 was tuned against the wrong convention, frame 0x10 short): the abs check reads `pair->b->model` and the `sep` box read `pair->b + 8` instead of the slotB local (the frame is then exactly the game's 0x2b4 and the objRef slot [esp+0x9c] agrees; replacing the other three slotB reads (Category, mb, box) or Func_114910's argument cost 2-35: 411-474); tried, no change or worse: hull/`res` declared first, rules after car, slotA local, slotB declared late/first, ints/operand order of pa.x / pb.x, qa/qb through a float pointer, box CSE variants, `ta` in the crash-path chain (452), inverted crash-path if (409); left: the game's pair=ESI/slotB=EDI (ours the other way, whatever slotB's uses; first row `mov esi,[ebp+0xc]`), the crash-path layout (game: CrashStart block then Func_10E580 block; ours the reverse), box[6]+box[0] recomputed per component (ours CSEs), spill slot order (slotB/rules/objB at 0x20/0x40/0x58 in the game, packed low in ours); earlier: draft from the disassembly (mvploop63), harness-visible since p565; esc443 400 -> 391: `bool canCrash = Generate.. && table[..][..];` (the game stores 1, then 0 on either failure); tried: objB = slotB->obj before objRef 427, qa/qb stored through a float pointer 391 (no change); left: the game swaps pair=ESI/slotB=EDI against ours, recomputes box[6]+box[0] / box[2]-box[0] for each component after the qa.x/qb.x stores (ours CSEs them), ApplyImpulseCapped stand-in convention DIFF (esc356: fixing it cost 400 -> 411))
// w18a 391 -> 390: the crash-path type dispatch is the game's `== 2 || == 0 || == 1` chain (not a switch), and
// `res->point.v = pos.v` (the CVec4 assignment was an out-of-line call; the game copies with movaps); tried, no change:
// qa/qb as a CVec2 array. Left: slot numbers of the stack temporaries (the game's qa/qb/pa/pb sit at other offsets
// with the same frame size 0x2b4), the non-shared box sums, esi/edi swap.
// A racer's car (slot a, kinds 0/1/2/4) against a traffic car (slot b, kind 3). Contacts from the hull pair as for
// HandleCarContact; a crash is allowed when g_collideTable says so and the traffic car is not flagged (+0x174 & 8).
// A car not already crashed (+0x210) is first tested in 2D: the segment along its length against the traffic car's
// (SegmentSegmentDistance); if they overlap the contact normal is that separation, and a hit slower than
// car+0x1534 x 75 mph is a bounce (positional push-out at +0x130, a capped impulse, rules slot 21); otherwise the
// crash path: start the car's crash (0x10DCA0 for a racer, 0x10E580 for another car), log the pair (0x114910),
// mark the traffic car hit and run the crashed-pair response 0x113960.
void __stdcall Func_112E70(void *world, CSlotContact *pair)
{
    CTrafficHitRules *rules = *(CTrafficHitRules **)((char *)g_raceMode4D5370 + 0x1B8);
    char *car = (char *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    bool plain = false;
    CCarObject *&objRef = pair->b->obj;
    char *objB = (char *)objRef;
    char ta = pair->a->type;
    if ((ta == 2 || ta == 0 || ta == 1) && (TrafAt<unsigned char>(car, 0x1353) & 2))
        return;
    if (!TrafAt<char>(car, 0x210)) {
        plain = true;
        // esc630: 2.0f (comiss [0x3B1688] = 2.0 at 0x112F06); was 0.5f
        if (Abs(pair->a->model->row[3].y - pair->b->model->row[3].y) > 2.0f)
            return;
    }
    CHitResult *res = (CHitResult *)pair;
    res->depth = 0.0f;
    CHullPairBlock c;
    c.matrixA = *TrafAt<CMatrix *>(car, 0x204);
    c.prevMatrixA = TrafAt<CMatrix>(car, 0x70);
    c.hullA = (CDebugShape *)(car + 0x220);
    c.matrixB = *pair->b->model;
    c.prevMatrixB = *pair->b->model;
    NormaliseLook(&c.prevMatrixB);
    c.hullB = pair->b->GetShape();
    c.flag = 1;
    bool canCrash = GenerateContactsCall(&c) && g_collideTable[slotB->Category()][pair->a->Category()];
    if (pair->b->type == 3 && (TrafAt<unsigned char>(pair->b->obj, 0x174) & 8))
        canCrash = false;
    if (plain) {
        const CMatrix *m = TrafAt<CMatrix *>(car, 0x204);
        float tA, tB;
        CVec2 outA, outB, qa, qb, pa, pb;
        float f = TrafAt<float>(car, 0x1E8) + TrafAt<float>(car, 0x1D0);
        pa.x = f * m->row[2].x;
        pa.x += m->row[3].x;
        pa.y = f * m->row[2].z;
        pa.y += m->row[3].z;
        f = TrafAt<float>(car, 0x1D8) - TrafAt<float>(car, 0x1D0);
        pb.x = f * m->row[2].x;
        pb.x += m->row[3].x;
        const CMatrix *mb = slotB->model;       // i3v: the game loads it here (0x11309E)
        pb.y = f * m->row[2].z;
        pb.y += m->row[3].z;
        CVec2 *end = &qa;
        end->x = BoxRear(slotB) * mb->row[2].x + mb->row[3].x;
        end->y = BoxRear(slotB) * mb->row[2].z + mb->row[3].z;
        end = &qb;
        end->x = BoxFront(slotB) * mb->row[2].x + mb->row[3].x;
        const CMatrix *&modelB = slotB->model;  // s3x: read again through a reference: the game's `mov edi,ecx` (0x113153)
        end->y = BoxFront(slotB) * modelB->row[2].z + modelB->row[3].z;
        float sep = SegmentSegmentDistance(&pa, &pb, &tA, &tB, &qa, &qb, &outA, &outB);
        sep -= (*(const float **)((char *)slotB + 8))[0] + TrafAt<float>(car, 0x1D0);
        if (sep > 0.0f)
            return;
        CVec2 d = outA - outB;
        float inv = 1.0f / Sqrt(d.x * d.x + d.y * d.y);
        d.x *= inv;
        d.y *= inv;
        CVec4 n;
        n.x = d.x;
        n.y = 0.0f;
        n.z = d.y;
        res->hit = true;
        res->normal = n;
        if (canCrash && !(TrafAt<unsigned char>(car, 0x1353) & 0x10) && 0.0f > TrafAt<float>(car, 0x152C)) {
            CVec4 vA, vB;
            vA = TrafAt<CMatrix *>(car, 0x204)->row[2] * TrafAt<float>(car, 0xBC);
            vB = TrafAt<CVec4>(objB, 0x90) * TrafAt<float>(objB, 0xC4);
            CVec4 rel(_mm_sub_ps(vB.v, vA.v));
            float mph = Abs(rel.Dot(res->normal) * 2.2369363f);
            float speed = mph, limit;
            res->depth = (((TrafAt<float>(car, 0x1F0) * 2.0f) * mph) * g_carTrafficDepthScale) * 0.5f;
            if (g_game.IsShowingReplay()) {
                speed = rel.Length() * 2.2369363f;
                limit = TrafAt<float>(car, 0x1534) * g_carTrafficCrashMphRep;
            } else {
                limit = TrafAt<float>(car, 0x1534) * g_carTrafficCrashMph;
            }
            if (speed > limit)
                plain = false;
        }
        if (!TrafAt<char>(car, 0x212) || TrafAt<char>(car, 0x215) == 3) {
            if (plain) {
                float overlap = 0.0f - sep;     // i6v: its own local, splatted from its slot (138 -> 119)
                CVec4 &shift = TrafAt<CVec4>(car, 0x130);
                shift.v = _mm_add_ps(shift.v, _mm_mul_ps(n.v, _mm_load1_ps(&overlap)));
                CVec4 pos;
                pos.x = outA.x - TrafAt<float>(car, 0x1D0) * d.x;
                pos.y = TrafAt<CMatrix *>(car, 0x204)->row[3].y + g_carTrafficLift;
                pos.z = outA.y - TrafAt<float>(car, 0x1D0) * d.y;
                n *= MinF(TrafAt<float>(car, 0x1F0), g_carTrafficImpulseCap) * g_carTrafficImpulseScale;
                ((CCarEntity *)car)->ApplyImpulseCapped(n, pos);
                rules->CarHitTraffic(car, objB);
                res->point.v = pos.v;
                return;
            }
            goto check;     // the game shares this test between the two arms (0x11350D)
        }
    } else {
check:
        if (!canCrash)
            return;
    }
    // Crash path.
    res->hit = true;
    TrafAt<char>(car, 0x211) = 1;
    int playerSlot;         // declared apart: the goto above may not jump over an initialiser
    playerSlot = g_raceState.racerPool[0].progress.slot;
    bool racerCar;
    racerCar = SlotIsRacer(pair->a);
    if (racerCar) {
        struct { char kind; char one; char pad[6]; void *other; int zero; } info;
        info.one = 1;
        info.kind = 0;
        info.other = objB;
        info.zero = 0;
        CrashStartCall(g_64ACE8, (CSlotCar *)car, *(signed char *)(TrafAt<char *>(car, 0x13F4) + 0x19BC),
                    (int)*(CSlotContact *MATCH_VOLATILE *)&pair, (int)&info);
    } else {
        Func_10E580((CRecordTable *)g_64ACE8, (ICrashSlotOwner *)car, TrafAt<signed char>(car, 0x218));
    }
    ((CEntityTable *)world)->Func_114910(slotB, playerSlot, TrafAt<signed char>(car, 0x218), 1, 1, 1);
    TrafAt<char>((char *)objRef, 0x211) = 1;
    SContactWorld w = { world };
    // s3x: this read of `pair` and the one in the CrashStartCall are volatile only to match: the game loads both from the parameter's
    // home ([ebp+0Ch], 0x113553 and 0x1135BA), so the value kept in a register is another one and gets ESI (else EDI, 187)
    Func_113960(w, *(CSlotContact *MATCH_VOLATILE *)&pair);
}

#include "vehicle/collisionhull.h"
#include "audio/sfxplayer.h"
// Tuning floats 0x1121F0 reads (.data; the image values, the same in the running original).
extern float g_carCarRestitution;       // 0x003EBE3C 0.1: e of the two-body impulse
extern float g_carCarCrashMph;          // 0x003EBE4C 150: closing mph above which the collide table may crash a car
extern float g_carCarSwipeMphBase;      // 0x003EBE5C 30
extern float g_carCarRearMphBase;       // 0x003EBE60 20
extern float g_carCarSwipeMphRange;     // 0x003EBE64 20
extern float g_carCarRearMphRange;      // 0x003EBE68 50
extern float g_carCarLightFraction;     // 0x003EBE80 0.3: strengths up to this are the light kinds (3/4)
extern float g_carCarSwipeMph;          // 0x0041A4C4 35: any side contact faster than this counts
extern float g_carCarSwipeMphLow;       // 0x0041A4C8 20
extern float g_carCarSwipeAngle;        // 0x0041A4CC 40: heading difference (degrees) for the low threshold
extern float g_carCarPushScale;         // 0x0041A4D0 20
extern const float g_k3B1B68;           // 0x003B1B68 17.8816f (LTCG pool: the initialiser of Func_1121F0's function static)

// Where `p` lies along each car's length, 0 (rear, +0x1E8) to 1 (front, +0x1D8).
// w49s: the game builds both cars' start / dir vectors first, then both dot pairs (dir.dir, then d.dir), then both
// divides and clamps (two separate per-car calls did A completely, then B: 0x1121F0 652 -> 354).
// w48a: the float splat goes through a stack slot (lea + movss + shufps): CVec4::operator*(float).
static __forceinline void CarLengthParams(char *carA, char *carB, const CVec4 &p, float &tA, float &tB)
{
    const CMatrix *ma = TrafAt<CMatrix *>(carA, 0x204);
    CVec4 startA(_mm_add_ps(ma->row[3].v, (ma->row[2] * TrafAt<float>(carA, 0x1E8)).v));
    CVec4 dirA = ma->row[2] * (TrafAt<float>(carA, 0x1D8) - TrafAt<float>(carA, 0x1E8));
    const CMatrix *mb = TrafAt<CMatrix *>(carB, 0x204);
    CVec4 startB(_mm_add_ps(mb->row[3].v, (mb->row[2] * TrafAt<float>(carB, 0x1E8)).v));
    CVec4 dirB = mb->row[2] * (TrafAt<float>(carB, 0x1D8) - TrafAt<float>(carB, 0x1E8));
    CVec4 dA(_mm_sub_ps(p.v, startA.v));
    CVec4 dB(_mm_sub_ps(p.v, startB.v));
    float lenA = dirA.Dot(dirA);            // w48a: the game computes the denominator first
    float numA = dA.Dot(dirA);
    float lenB = dirB.Dot(dirB);
    float numB = dB.Dot(dirB);
    tA = ClampF(numA / lenA, 0.0f, 1.0f);
    tB = ClampF(numB / lenB, 0.0f, 1.0f);
}

// Tells the mode of a contact by `x` on `y` and, if it takes it, marks the side each car was hit on.
// h3c: which car is `x` is a constant flag (a `x == carA` test stayed a compare for the B-on-A call), the kind is a call
// per arm (tail-merged: the game's `push 3 / push 5`), the side an int narrowed at the store (`mov eax,1 / xor eax,eax`).
static __forceinline bool CarContactTell(CTrafficHitRules *rules, CSlotContact *pair, char *x, char *y, bool aOnB,
                           float s, float side, bool light, char hitKind)
{
    if (!(light ? rules->CarContact(3, x, y, s) : rules->CarContact(5, x, y, s)))
        return false;
    pair->pad2D[0] = hitKind;
    int v = aOnB ? (0.0f > side) : (side > 0.0f);
    TrafAt<char>(y, 0x153C) = (char)v;
    if (light)
        TrafAt<bool>(x, 0x153C) = (char)v != 1;
    return true;
}

// The rear shunt of Func_1121F0 (the game expands it twice: `aOnB` = car A's nose on car B's tail, else B on A).
// `took` is the caller's flag for the mode's answer: one variable for both expansions (h5v).
static __forceinline void RearShunt(CTrafficHitRules *rules, CSlotContact *pair, char *carA, char *carB, bool aOnB, float mph,
                                    float side, float spdA, float spdB, bool &took)
{
    if (!(mph > g_carCarRearMphBase))       // w48a: comiss mph, base; jbe (`<=` is comiss base, mph; jae)
        return;
    if (aOnB ? !(spdA > spdB) : !(spdB > spdA))
        return;
    char *x = aOnB ? carA : carB;
    char *y = aOnB ? carB : carA;
    bool light = false;
    float s = (mph - g_carCarRearMphBase) / g_carCarRearMphRange;
    if (s > 1.0f)
        s = 1.0f;
    if (s <= g_carCarLightFraction) {
        light = true;
        if (s > 0.0f)
            s /= g_carCarLightFraction;
        took = rules->CarContact(4, x, y, s);
    } else {
        took = rules->CarContact(6, x, y, s);
        g_sfx.Func_141700((CCarEntity *)carB, (CCarEntity *)carA);
    }
    if (!took)
        return;
    pair->pad2D[0] = 2;
    int v = aOnB ? (0.0f > side) : (side > 0.0f);
    TrafAt<char>(y, 0x153C) = (char)v;
    if (light)
        TrafAt<bool>(x, 0x153C) = (char)v != 1;
}

// h5v 158 -> MATCH: the mode's answer to a shunt goes into the function's `hit` (a local of RearShunt gave the shunt's and
// the swipe's `light` one byte slot and `took` its own: 158 -> 65), `big` starts false and is set by an if (16), car B's
// matrix is read after dirA (6), `+=` for car B's impulse (0).
// FUNCTION: 0x001121f0 ?Func_1121F0@@YGXPAUCSlotContact@@@Z (History: h3c 324 -> 158: dA reused for the total push, fA / fB read the matrices again, CarContactTell with a constant aOnB flag and a call per kind, int side values, `light` declared first in both places; left: the byte slots: the game has the swipe's `light` and the shunt's `took` in one byte ([esp+0xf]) and the shunt's `light` in its own ([esp+0x1f]), ours the two `light`s in one and `took` apart, which shifts every temporary by 4 (47 rows) and merges the wrong tail; no effect: names, char / int took, one result variable, a helper for the strength, a helper for the swipe; a `char light` in the swipe alone gives the shunt its own slot (108) but turns the swipe's flag into a register: not kept. w51g 324 unchanged: the hand-written guard (`g_carCarSwipeGuard & 1` + `g_carCarSwipeSpeedGap` externs) is now the function static `static float s_swipeSpeedGap = g_k3B1B68;` (guard bit 1 of 0x754B8C, initialised from the .rdata pool object 0x3B1B68 as the game: `test byte [guard],1 / or eax,1 / mov [guard],eax / movss [static],xmm1` rows identical to the old form); w49s 652 -> 324 (the old 747 was under the ECX stand-in; w49r: 652): CarLengthParams does both cars at once (both start/dir, both dot pairs, both divides + clamps: 354), carA read before carB and `r` computed between dA.y = 0 and dB.y = 0 (343), `rev.depth = MaxF(0.0f, j)` (the game's maxss 0.0, j: 335), the swipe tail keeps `aAhead` and `bAhead = !aAhead` (`else if (bAhead) .. else return`: the game's `test al,al; sete cl` and third return path: 324; the same as `if (tA > tB) .. else ..` over an `aAhead` bool alone, `else if (!aAhead)`, `<=`, duplicated tell arms were 335-426); tried, no change or worse: char / int bool v (422 / 437), int / char light (465 / 343), `light ? 3 : 5` stays sete+lea (the game pushes 3 / 5 in two branches); left: dA / dB slots swapped (game dB 0x50 lower, d shares dA's 0x60), the byte slot of `light` ([esp+0x1f] in the game, 0xF ours: every 4-byte temp below it is 4 higher in the game), spinB's load before the carA store (game after), `mov eax,1` / `xor eax,eax` for the side bools (game; ours `mov al`), the swipe `push 3` / `push 5` branches; earlier: w48a 825 -> 747 (skeleton 193 -> 133, insns 752 -> 748 of 769): CarLengthParam splats its floats through CVec4::operator*(float) (the game's lea + movss + shufps; `_mm_set1_ps` was the direct shufps: 825 -> 800) and computes the denominator first (`len2 = dir.Dot(dir); t = d.Dot(dir) / len2`: 796); fA / fB are `CVec4 f(row.v)` (movaps copies, the CVec4 copy is four dword moves: 779); RearShunt's tests are `!(mph > base)` / `!(spdA > spdB)` (the game's comiss a,b; jbe, `<=` gives comiss b,a; jae: 757); harness: the ApplyImpulseCapped stand-in keeps impulse across two calls (ret 4 like the game; impulse still ECX where the game has EDI, 747), the Func_141700 stand-in is conv SAME (PIN_FUNC'd direct sink, neutral); tried, worse: `int kind; if (light) kind = 3; else kind = 5;` (820, 773 insns; the game pushes 3 / 5 in two branches then one call, ours `sete; lea eax,[eax+eax+3]`, a duplicated-call source would tail-merge to it but is not plausible); left: (1) the game computes both cars' start / dir first (A, B), then both dot pairs (dir.dir then d.dir), then both divides + clamps, ours does A completely then B; (2) the swipe tail: the game's `al = tA > tB` is a bool (`test al,al; sete cl; test al,al; je`) with a third path that returns when neither al nor cl holds; (3) frame 0x2a4 vs 0x2c4: ours keeps more 16-byte temps below `work` (the game's dA/dB slots 0x50/0x60 are reused by fA/fB, ours separate); w36c 1558 -> 825 (skeleton 489 -> 193, insns 704 -> 752 of 769, calls 22 -> 25 = the game's): the tail is three arms (A on B / the swipe / B on A) with the rear shunt a forceinline RearShunt expanded twice (the merged aOnB/bOnA form had one copy: 1558 -> 1157); the crash arm comes first (`if (mph > crash) {..} else CarContact(1..)`: 1109); CarLengthParam ends in ClampF(t, 0, 1) (maxss/minss, 980), the impulse caps are MinF, rev.depth MaxF; `h = y * 2.0f; h * 0.5f + lift` keeps the game's two mulss (one expression folds them away); the side pushes and the d * (1 - r) / d * (0 - r) terms go through CVec4::operator*(float) chains (the game's spill + lea + shufps): 923 -> 825; left: 159 stack-slot rows (frame), regalloc, 17 more insns than the game; esc448 1566; MVP draft from the disassembly (mvploop66); esc448: CarLengthParam and CarContactTell __forceinline (the game expands both): 1815 -> 1566)
// Plain car-vs-car contact (neither car crashed). Hull pair contacts (SetupPair); the cars are pushed apart in
// the ground plane by mass; the two-body impulse (0x10F8D0) and a side push scaled by each car's spin (+0x1408)
// are applied. Above 150 mph closing speed the collide table may start a crash of either car (0x10DCA0; the
// second car gets the reversed contact). Then the contact is classified for the mode (slot 25): nose on tail is
// a rear shunt (4 light / 6 hard, the hard one with a sound cue), otherwise a side swipe (3 light / 5 hard)
// when fast enough for the heading difference; the attacker is the car behind unless the other is 40 mph faster.
void __stdcall Func_1121F0(CSlotContact *pair)
{
    char *carA = (char *)pair->a->obj;
    char *carB = (char *)pair->b->obj;
    CTrafficHitRules *rules = *(CTrafficHitRules **)((char *)g_session + 0x1B8);
    CCollisionPair work;
    bool hit = SetupPair(&work, false, (CCollisionBody *)carA, (CCollisionBody *)carB);
    pair->hit = hit;
    if (!hit)
        return;
    TrafAt<char>(carA, 0x211) = 1;
    TrafAt<char>(carB, 0x211) = 1;
    if (work.f1E4) {
        CVec4 dA(_mm_sub_ps(work.matrixA.row[3].v, TrafAt<CMatrix *>(carA, 0x204)->row[3].v));
        CVec4 dB(_mm_sub_ps(work.matrixB.row[3].v, TrafAt<CMatrix *>(carB, 0x204)->row[3].v));
        dA.y = 0.0f;
        float r = TrafAt<float>(carA, 0x1F0) / (TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0));
        dB.y = 0.0f;
        dA = Vec4Sub(dA, dB);               // h3c: the total push reuses dA (the game's slot)
        if (TrafAt<char>(carB, 0x212)) {
            TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, dA.v);
        } else {
            CVec4 dPartB;
            if (TrafAt<char>(carA, 0x212)) {
                dPartB = -dA;
            } else {
                TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, (dA * (1.0f - r)).v);
                dPartB = dA * (0.0f - r);
            }
            TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, dPartB.v);
        }
    }
    pair->point = work.contactPoint;
    float fullHeight = TrafAt<CMatrix *>(carA, 0x204)->row[3].y * 2.0f;
    pair->point.y = fullHeight * 0.5f + g_carTrafficLift;
    pair->normal = work.contactNormal;
    pair->normal.y = 0.0f;
    TrafAt<CVec4>(carA, 0x150) = pair->point;
    TrafAt<CVec4>(carB, 0x150) = pair->point;
    float tA, tB;
    CarLengthParams(carA, carB, pair->point, tA, tB);
    CVec4 vA;
    vA = ((CPlayerCar *)carA)->VelocityAt(&pair->point);
    CVec4 rel(_mm_sub_ps(((CPlayerCar *)carB)->VelocityAt(&pair->point).v, vA.v));
    float mph = Abs(rel.Dot(pair->normal) * 2.2369363f);
    CVec4 imp;
    float j = Func_10F8D0((CImpactBody *)carA, (CImpactBody *)carB, &pair->point, &pair->point, &rel, &pair->normal,
                          g_carCarRestitution, &imp);
    if (j > 0.0f) {
        TrafAt<CVec4>(carA, 0x110).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x110).v, imp.v);
        imp = -imp;
        TrafAt<CVec4>(carB, 0x110) += imp;
        float spinB = Abs(TrafAt<float>(carB, 0x1408));
        float mB = MinF(TrafAt<float>(carB, 0x1F0), g_carTrafficImpulseCap);
        CVec4 push = pair->normal * mB * (0.0f - g_carCarPushScale) * (spinB + 1.0f);
        TrafAt<CVec4>(carA, 0xF0).v = _mm_add_ps(TrafAt<CVec4>(carA, 0xF0).v, push.v);
        ((CCarEntity *)carA)->ApplyImpulseCapped(push, pair->point);
        float spinA = Abs(TrafAt<float>(carA, 0x1408));
        float mA = MinF(TrafAt<float>(carA, 0x1F0), g_carTrafficImpulseCap);
        push = pair->normal * mA * g_carCarPushScale * (spinA + 1.0f);
        TrafAt<CVec4>(carB, 0xF0).v = _mm_add_ps(TrafAt<CVec4>(carB, 0xF0).v, push.v);
        ((CCarEntity *)carB)->ApplyImpulseCapped(push, pair->point);
    }
    pair->depth = (TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0)) * mph * g_carTrafficDepthScale * 0.5f;
    if (mph > g_carCarCrashMph) {
        int slot;
        if (g_collideTable[pair->a->Category()][pair->b->Category()]) {
            CrashStartCall(g_64ACE8, (CSlotCar *)carA, *(signed char *)(TrafAt<char *>(carA, 0x13F4) + 0x19BC), (int)pair, 0);
            slot = *(signed char *)(TrafAt<char *>(carA, 0x13F4) + 0x19BC);
        } else {
            slot = *(signed char *)(TrafAt<char *>(carB, 0x13F4) + 0x19BC);
        }
        if (g_collideTable[pair->b->Category()][pair->a->Category()]) {
            CSlotContact rev;
            rev.hit = pair->hit;
            rev.normal = -pair->normal;
            rev.a = pair->b;
            rev.b = pair->a;
            rev.point = pair->point;
            rev.depth = MaxF(0.0f, j);
            CrashStartCall(g_64ACE8, (CSlotCar *)carB, slot, (int)&rev, 0);
        }
    } else {
        rules->CarContact(1, carA, carB, 1.0f);
    }
    const CMatrix *mxA = TrafAt<CMatrix *>(carA, 0x204);
    const CMatrix *mxB = TrafAt<CMatrix *>(carB, 0x204);
    CVec4 off(_mm_sub_ps(mxB->row[3].v, mxA->row[3].v));
    float side = mxB->row[0].Dot(off);
    float spdA = TrafAt<float>(carA, 0xBC);
    float spdB = TrafAt<float>(carB, 0xBC);
    const float eps = 1.5258789e-05f;
    // w36c: the game has three arms (A nose on B's tail, the swipe, B on A) with the rear shunt expanded twice
    if (Abs(1.0f - tA) <= eps && Abs(0.0f - tB) <= eps) {
        RearShunt(rules, pair, carA, carB, true, mph, side, spdA, spdB, hit);
        return;
    }
    if (Abs(1.0f - tB) <= eps && Abs(0.0f - tA) <= eps) {
        RearShunt(rules, pair, carA, carB, false, mph, side, spdA, spdB, hit);
        return;
    }
    CVec4 fA(TrafAt<CMatrix *>(carA, 0x204)->row[2].v);     // w48a: movaps copies (a CVec4 copy is four dword moves)
    fA.y = 0.0f;
    CVec4 fB(TrafAt<CMatrix *>(carB, 0x204)->row[2].v);
    fB.y = 0.0f;
    float ang = AngleBetween(&fA, &fB);
    bool big = false;
    if (mph > g_carCarSwipeMph)
        big = true;
    if (mph > g_carCarSwipeMphLow && Abs(ang) > g_carCarSwipeAngle)
        big = true;
    if (!(mph > (g_carCarSwipeMph - g_carCarSwipeMphLow) / g_carCarSwipeAngle * ang + g_carCarSwipeMphLow) && !big)
        return;
    bool light = false;
    static float s_swipeSpeedGap = g_k3B1B68;   // 0x754B88 (guard bit 1 of 0x754B8C), 17.8816 m/s = 40 mph
    float s = (mph - g_carCarSwipeMphBase) / g_carCarSwipeMphRange;
    if (s > 1.0f)
        s = 1.0f;
    if (s <= g_carCarLightFraction) {
        light = true;
        if (s > 0.0f)
            s /= g_carCarLightFraction;
    }
    // w49s: the game keeps `tA > tB` as a byte and its negation (`test al,al; sete cl`) and has a third path that
    // returns when neither holds
    bool aAhead = tA > tB;
    bool bAhead = !aAhead;
    bool aAttacks;
    if (aAhead)
        aAttacks = !(spdB - spdA > s_swipeSpeedGap);
    else if (bAhead)
        aAttacks = spdA - spdB > s_swipeSpeedGap;
    else
        return;
    if (aAttacks)
        CarContactTell(rules, pair, carA, carB, true, s, side, light, 1);
    else
        CarContactTell(rules, pair, carB, carA, false, s, side, light, 1);
}
// (0x1121F0 ends; 0x113960 below is harness-visible since p567)

#include "vehicle/collisionhull.h"
#include "audio/sfxplayer.h"
// g_app.debug (CDebugDisplay at 0x4A52A0) +0x13: set to 1 by ResetDebugDisplay 0x116080 at boot; the box-box
// test for two type-1 cars. The game reads it absolute (0x4A52B3); g_app is src-defined, so read it through g_app
// (a blob alias of 0x4A52B3 stays 0 in our link: mvploop66 r1).
#include "app/appstate.h"
#include "vehicle/debugdisplay.h"
#define g_carBoxContacts (((CDebugDisplay *)g_app.debug)->b13)
extern float g_crashPairRestitution;    // 0x004A1D98 (.data, 0.0): e of the crashed-pair impulse
extern float g_crashPairNormalBlend;    // 0x0041A4C0 (.data, -0.9): the normal is bent towards the closing velocity by this
extern float g_crashPairCrashDepth;     // 0x003EBE50 5000: impulse above which a racer hitting a wreck crashes too
extern float g_crashPairCrashDepthRacer; // 0x003EBE54 2500: the same against a racer's wreck
extern float g_crashPairTakedownGap;    // 0x003EBE7C 1.5 s since the last takedown/slam of that pair

// The type-6 car object (vtable slot 2: told which racer's wreck hit it).
struct CCrashPairType6
{
    virtual void s0();
    virtual void s1();
    virtual void HitByWreck(int racerSlot, int zero);  // slot 2 (thiscall, ret 8)
};

// The game calls Normalise (0x11640), the negation (0x11570), operator= (0x116A0), operator-=, operator*=(float),
// IsNearZero and CanCollide (0x10FC30) out of line from 0x113960 and 0x111CD0. They are called from these wrappers:
// under the bodies' inline_depth(1) a wrapper is inlined (depth 1) and the call inside it (depth 2) stays out of line.
// (Plain inline: a __forceinline wrapper also expands what it calls.)
static inline void SlotNormalise(CVec4 *d)
{
    d->Normalise();
}

// 0x113960 calls both the negation and operator= out of line for `d = -s` (its other copies are inline). operator=
// is called from this wrapper, compiled under inline_depth(0) and itself inlined (__forceinline: as plain inline
// 0x113960's inlining budget leaves it a call); the negation is written in 0x113960 itself (inside the wrapper its
// argument is a register copy, `mov eax,edi`, where the game has `lea eax,[esp+0x70]`).
#pragma inline_depth(0)
static __forceinline void SlotAssign(CVec4 &d, const CVec4 &s)
{
    d = s;
}
#pragma inline_depth()

// The kind test of CrashKindIsLow (0x10C550: kinds 0, 1 and 2), as 0x113960 inlines it: the byte is read
// through the inlined parameter, so each test reloads it rather than sharing the caller's `slot->type`.
static inline bool SlotKindIsLow(const unsigned char *kind)
{
    return *kind == 2 || *kind == 0 || *kind == 1;
}

// h8v 81 -> 13: the two negated vectors go through SlotAssign with `-dir` / `-imp` written at the call (only operator= sits
// under inline_depth(0)): that is the `mov eax,edi` below. The last 13 were the argument set-up of the box-box call:
// Func_108EF0's parameters are (b, m, c, p4, a, s1, pt, dir) (13 -> 0). In the whole-program relink it still scores 159:
// after the SlotKindIsLow call the game reloads `pair` and its slot from the stack, ours keeps them in registers.
// h5v 285 -> 81: Func_114F30 without its pointer pins (293 -> 263 with the real callees now in the harness), one `r` for
// the three push arms (it gets the game's slot, frame 0x2B4) and a CVec4 of its own for the blend (169), the boxes in a
// block of their own around the box-box call with both matrices read as locals (81). Left, a handful of rows and the
// jump targets behind them: `mov eax,edi` for `lea eax,[esp+0x70]` (&dir again after the call), the registers of the
// box-box call's arguments (matB as an argument expression gives the game's EAX / ECX but moves its push: 86).
// FUNCTION: 0x00113960 ?Func_113960@@ (history: h3c 285 unchanged: boxes in their own block or helper (329), a box struct (313), `work.contactNormal = -dir` (310), dA / dB in the one-sided pushes (305); stand-ins without pinned pointers: VelocityAt 273 but 0x1121F0 158 -> 264, SetupPair / ApplyForce no change, the real GenerateContacts body worse (287, 0x112E70 375 -> 407). w58c 285 (no change: the whole box-box block (boxA, boxB, pt, dir, depth) moved into a `static __forceinline` helper so depth would be a local of an inlined body packed with the operator*(float) argument temporaries: identical code, frame still 0x2c4; the game puts depth at the shared 4-byte slot 0x10); w49l 285 (no change; conventions agree, 570 insns each; frame 0x2c4 vs the game's 0x2b4: the one 16-byte slot is NOT `depth`: `float &depth = imp.x` removes depth's own slot and the frame stays 0x2c4, 285; boxA/boxB/pt/dir declaration order has no effect, 285; the extra slot is among the CVec4 temporaries the game packs lower: its vectors at 0x14/0x24/0x44/0x64/0x74/0x84/0x94/0xa4, ours also 0xb4, and the box copies sit boxA low / boxB high in the game, boxB low in ours); w16d 311 -> 285 (both found by the permuter and kept as plain source: the normal-blend copy of `rel` reuses the dead `vA` instead of a new CVec4 `t` (302; frame 0x2d4 -> 0x2c4, game 0x2b4), and `CVec4 imp` is declared at function scope (285: the slot rows 95 -> 88); hoisting `rel` too = 285, ptA/ptB/n = 315; the permuter's other 285 form had a no-op `if (carB) {}` and a wrapped body, not kept); one 16-byte slot left; namesearch.py INSENSITIVE (16 builds: not an identifier-slot case); `float depth` at function scope = 311; game: `depth` shares the 4-byte scratch slot 0x10 of the operator*(float) argument temps (ours: own slot 0x8c), boxA 0x50/0x60, pt 0x70, boxB 0x90/0xa0, work 0xb0 (ours work 0xd0); 96.4%: code shape matches; the stack frame is 0x2d4 vs the game's 0x2b4, so most
// remaining rows are slot offsets. The tail reads pair->a directly (a `sa` local makes VC cache the type byte in a spill);
// the stores before each tow update are _mm_store_ps (the game reloads the tow pointer after them; only those two:
// more of them swap carA/carB between ESI/EBX).)
// Contact response for a pair with at least one crashed car (and for car pairs that are not two plain racers).
// Contacts come from the box-box test 0x108EF0 when both are type-1 objects (+0x20C) and g_carBoxContacts is
// set, else from the hull pair (SetupPair). The cars are pushed apart by mass (a car of collide kind 2 does not
// move; a towing car moves with its tow), the normal is bent towards the closing velocity, and the two-body
// impulse (0x10F8D0) is applied as a force. A racer still driving whose impulse exceeds 5000 (2500 against a
// racer's wreck) is crashed too (0x10DCA0) unless the collide table, a flagged traffic car or the 1.5 s
// takedown gap forbid it. Type-6 objects are told when a wreck hits them.
void __stdcall Func_113960(SContactWorld world, CSlotContact *pair)
{
    CVec4 imp;
    CCollisionPair work;
    char *carA = (char *)pair->a->obj;
    char *carB = (char *)pair->b->obj;
    int kA = CollideKind(pair->a, pair->b);
    int kB = CollideKind(pair->b, pair->a);
    pair->hit = false;
    if (kA == 2 && kB == 2)
        return;
    if (pair->a->type == 4 && pair->b->type == 4 && TrafAt<char *>(carA, 0x2424) == carB)
        return;
    if (g_carBoxContacts && TrafAt<char>(carA, 0x20C) == 1 && TrafAt<char>(carB, 0x20C) == 1) {
        CVec4 pt, dir;
        float depth;
        {
            __m128 boxA[2], boxB[2];
            boxA[0] = TrafAt<CVec4>(carA, 0x1D0).v;
            CMatrix *matB = TrafAt<CMatrix *>(carB, 0x204);
            boxA[1] = TrafAt<CVec4>(carA, 0x1E0).v;
            CMatrix *matA = TrafAt<CMatrix *>(carA, 0x204);
            boxB[0] = TrafAt<CVec4>(carB, 0x1D0).v;
            boxB[1] = TrafAt<CVec4>(carB, 0x1E0).v;
            pair->hit = Func_108EF0(boxA, matA, (int)boxB, matB, (const CMatrix *)(carB + 0x70), &depth, &pt, &dir);
        }
        if (pair->hit) {
            work.f1E4 = 1;
            work.matrixA.row[3].v = _mm_add_ps(TrafAt<CMatrix *>(carA, 0x204)->row[3].v, (dir * depth * 0.5f).v);
            work.matrixB.row[3].v = _mm_sub_ps(TrafAt<CMatrix *>(carB, 0x204)->row[3].v, (dir * depth * 0.5f).v);
            work.contactPoint = pt;
            SlotAssign(work.contactNormal, -dir);
        }
    } else {
        pair->hit = SetupPair(&work, true, (CCollisionBody *)carA, (CCollisionBody *)carB);
    }
    if (!pair->hit)
        return;
    char ta = pair->a->type;
    if ((ta == 2 || ta == 0 || ta == 1) && !TrafAt<char>(pair->a->obj, 0x210))
        kA = 2;
    TrafAt<char>(carA, 0x211) = 1;
    TrafAt<char>(carB, 0x211) = 1;
    if (work.f1E4) {
        // How far the contact pushes each car out of the other.
        __m128 offA = _mm_sub_ps(work.matrixA.row[3].v, TrafAt<CMatrix *>(carA, 0x204)->row[3].v);
        __m128 offB = _mm_sub_ps(work.matrixB.row[3].v, TrafAt<CMatrix *>(carB, 0x204)->row[3].v);
        CVec4 dA(offA);
        CVec4 dB(offB);
        if (kA == 2) {
            TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, _mm_sub_ps(offB, offA));
        } else if (kB == 2) {
            TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, _mm_sub_ps(offA, offB));
        } else {
            float r;                    // car A's share of the mass (one variable for the three arms: its own slot)
            pair->Func_114F30(&dA, &dB);
            if (pair->a->type == 4 && TrafAt<char *>(carA, 0x2424)) {
                float mA = TrafAt<float>(TrafAt<char *>(carA, 0x2424), 0x1F0) + TrafAt<float>(carA, 0x1F0);
                r = mA / (TrafAt<float>(carB, 0x1F0) + mA);
                dA -= dB;
                _mm_store_ps((float *)(carA + 0x130), _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, (dA * (1.0f - r)).v));
                CVec4 &towA = TrafAt<CVec4>(TrafAt<char *>(carA, 0x2424), 0x130);
                towA.v = _mm_add_ps(towA.v, (dA * (1.0f - r)).v);
                TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, (dA * (0.0f - r)).v);
            } else if (pair->b->type == 4 && TrafAt<char *>(carB, 0x2424)) {
                r = TrafAt<float>(carA, 0x1F0)
                    / (TrafAt<float>(TrafAt<char *>(carB, 0x2424), 0x1F0) + TrafAt<float>(carB, 0x1F0)
                       + TrafAt<float>(carA, 0x1F0));
                dA -= dB;
                _mm_store_ps((float *)(carA + 0x130), _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, (dA * (1.0f - r)).v));
                _mm_store_ps((float *)(carB + 0x130), _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, (dA * (0.0f - r)).v));
                CVec4 &towB = TrafAt<CVec4>(TrafAt<char *>(carB, 0x2424), 0x130);
                towB.v = _mm_add_ps(towB.v, (dA * (0.0f - r)).v);
            } else {
                r = TrafAt<float>(carA, 0x1F0) / (TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0));
                dA -= dB;
                TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, (dA * (1.0f - r)).v);
                TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, (dA * (0.0f - r)).v);
            }
        }
    }
    {
        CVec4 ptA, ptB, n;
        ptA = work.contactPoint;
        ptB = work.contactPoint;
        n = work.contactNormal;
        CVec4 vA;
        vA = ((CPlayerCar *)carA)->VelocityAt(&ptA);
        CVec4 rel;
        rel.v = _mm_sub_ps(((CPlayerCar *)carB)->VelocityAt(&ptB).v, vA.v);
        if (!IsNearZero(rel)) {
            CVec4 dir;                  // the closing direction
            dir = rel;
            dir.Normalise();
            n += dir * g_crashPairNormalBlend;
            n.Normalise();
        }
        float j = Func_10F8D0((CImpactBody *)carA, (CImpactBody *)carB, &ptA, &ptB, &rel, &n, g_crashPairRestitution, &imp);
        pair->point = ptA;
        pair->normal = n;
        if (j > 0.0f) {
            if (kA == 2) {
                imp *= -1.0f;
                ((CCarEntity *)carB)->ApplyForce(imp, ptB);
            } else if (kB == 2) {
                ((CCarEntity *)carA)->ApplyForce(imp, ptA);
            } else {
                ((CCarEntity *)carA)->ApplyForce(imp, ptA);
                SlotAssign(imp, -imp);
                ((CCarEntity *)carB)->ApplyForce(imp, ptB);
            }
            pair->depth = j;
        } else {
            pair->depth = 0.0f;
        }
    }
    float thr;
    if (SlotKindIsLow((const unsigned char *)pair->a) && !TrafAt<char>(pair->a->obj, 0x210) && pair->a->type != 2
        && CrashKindIsLow((const unsigned char *)pair->b) && TrafAt<char>(pair->b->obj, 0x210) && pair->b->type == 2)
        thr = g_crashPairCrashDepthRacer;
    else
        thr = g_crashPairCrashDepth;
    if (SlotKindIsLow((const unsigned char *)pair->a) && !TrafAt<char>(pair->a->obj, 0x210) && pair->depth > thr
        && pair->a->CanCollide(pair->b)) {
        struct { char kind; char one; char pad[6]; void *p8; void *pC; } info;
        void *infoPtr = 0;
        info.one = 0;
        info.kind = 0;
        info.p8 = 0;
        info.pC = 0;
        bool crash = true;
        if (CrashKindIsLow((const unsigned char *)pair->b)) {
            char *racerB = TrafAt<char *>(carB, 0x13F4);
            char *racerA = TrafAt<char *>(carA, 0x13F4);
            float since = 1000.0f;
            info.pC = racerB;
            infoPtr = &info;
            if (pair->a->type == 2 || pair->b->type != 2) {
                if (TrafAt<char>(racerB, 0x15D6) && TrafAt<char *>(racerB, 0x15DC) == racerA) {
                    since = TrafAt<float>(racerA, 0x10DC) - TrafAt<float>(racerB, 0x140C);
                } else {
                    float &when = TrafAt<float>(racerA, 0x15A8 + 4 * TrafAt<signed char>(racerB, 0x19BC));
                    if (when > 0.0f)
                        since = TrafAt<float>(racerA, 0x10DC) - when;
                }
                if (since < g_crashPairTakedownGap)
                    crash = false;
            }
        }
        CEntitySlot *sb = pair->b;
        if (sb->type == 3 && (TrafAt<unsigned char>(sb->obj, 0x174) & 8))
            crash = false;
        if (!(sb->type == 4 && (TrafAt<unsigned char>(pair->a->obj, 0x1353) & 0x10)) && crash == true)
            CrashStartCall(g_64ACE8, (CSlotCar *)pair->a->obj, TrafAt<signed char>(sb->obj, 0x218), (int)pair, (int)infoPtr);
    }
    if (pair->a->type == 6) {
        CCrashPairType6 *wa = (CCrashPairType6 *)pair->a->obj;
        if (!TrafAt<char>(wa, 0x210) && TrafAt<char>(pair->b->obj, 0x210))
            wa->HitByWreck(TrafAt<signed char>(pair->b->obj, 0x218), 0);
    }
    if (pair->b->type == 6) {
        CCrashPairType6 *wb = (CCrashPairType6 *)pair->b->obj;
        if (!TrafAt<char>(wb, 0x210) && TrafAt<char>(pair->a->obj, 0x210))
            wb->HitByWreck(TrafAt<signed char>(pair->a->obj, 0x218), 0);
    }
}

// What 0x114610 reads of an entity slot's car object: the flag at +0x20E, the section at +0x216 and the
// flag byte at +0x1353 (bit 2 set while the car is wrecked or being towed; placeholder meaning).
struct CSlotCarFlags
{
    char        pad000[0x20E];
    char        m_20E;                  // +0x20E
    char        pad20F[0x216 - 0x20F];
    signed char m_216;                  // +0x216 -1 = none
    char        pad217[0x1353 - 0x217];
    char        m_1353;                 // +0x1353
};

// w62a: componentwise min/max are collisionhull.h's Vec4Min / Vec4Max (included above; the old SlotMin / SlotMax
// were file-local copies of the same asm).

// What 0x114270 reads of a slot: the model matrix (+4) and the local bounding box (+8: min, max).
struct CSlotBoundsView
{
    char           pad00[4];
    const CMatrix *m_model;             // +0x04
    const CVec4   *m_box;               // +0x08 [0] = min, [1] = max
};

// esc669 (38 -> MATCH): the sums are written x+y+z and the hi product comes before the lo one (sv72_06's forms,
// which had drifted out of the file: 38 -> 15); what was left was the 16-byte slot of each of the six products
// (game: x lo 0x40, x hi 0x50, y lo 0x70, y hi 0x30, z lo 0x60, z hi 0x20). Those slots follow the products'
// IDENTIFIERS, not their declaration order or the statements: the same body with the names xlo..zhi scores 6-15
// over 20 declaration orders, with pa..pf 12, with g..l 15-18, and with the names below it matches in either
// declaration order (found by a random search over naming schemes, 247 builds of a one-function harness case,
// build/agent_esc669/hash/search.py). Renaming any OTHER identifier (cx, minX, slot, lo, the helpers' pa/r)
// changes nothing. The locals in question are the ones bound to the reference parameters of the inlined
// __asm helpers Vec4Min/Vec4Max (SlotMin/SlotMax before w62a). Lost before that: products declared with their initialisers 9-15, results
// declared up front 18, y statements swapped 6 (same slots, registers flipped).
// FUNCTION: 0x00114270 InitCrashSlot
// Fits the slot's x/z rectangle (+0x10/+0x20) around its local box transformed by its matrix, then moves
// both corners to the matrix position (the standard "transform an AABB" sum of the per-axis min/max).
void InitCrashSlot(CEntitySlot *slot)
{
    const CMatrix *m = ((CSlotBoundsView *) slot)->m_model;
    const CVec4 *box = ((CSlotBoundsView *) slot)->m_box;
    __m128 lo = box[0].v;
    __m128 hi = box[1].v;
    CVec4 cx, cy, cz;
    cx.x = m->row[0].x;
    cx.y = m->row[1].x;
    cx.z = m->row[2].x;
    cy.x = m->row[0].y;
    cy.y = m->row[1].y;
    cy.z = m->row[2].y;
    cz.x = m->row[0].z;
    cz.y = m->row[1].z;
    cz.z = m->row[2].z;
    // The six column products: (min*, za) = column * box min, (max*, zb) = column * box max. Their NAMES and
    // this declaration order are load-bearing (esc669): the stack order of locals that reach an inlined __asm
    // helper follows the identifiers, so do not rename them without re-running the harness.
    CVec4 zb, maxx, minx, za, maxy, miny;
    maxx.v = _mm_mul_ps(cx.v, hi);
    minx.v = _mm_mul_ps(cx.v, lo);
    maxy.v = _mm_mul_ps(cy.v, hi);
    miny.v = _mm_mul_ps(cy.v, lo);
    zb.v = _mm_mul_ps(cz.v, hi);
    za.v = _mm_mul_ps(cz.v, lo);
    CVec4 minX = Vec4Min(maxx, minx);
    CVec4 maxX = Vec4Max(maxx, minx);
    CVec4 minY = Vec4Min(maxy, miny);
    CVec4 maxY = Vec4Max(maxy, miny);
    CVec4 minZ = Vec4Min(zb, za);
    CVec4 maxZ = Vec4Max(zb, za);
    slot->x0 = minX.x + minX.y + minX.z;
    slot->x1 = maxX.x + maxX.y + maxX.z;
    slot->f14 = minY.x + minY.y + minY.z;
    slot->f24 = maxY.x + maxY.y + maxY.z;
    slot->z0 = minZ.x + minZ.y + minZ.z;
    slot->z1 = maxZ.x + maxZ.y + maxZ.z;
    CVec4 *lowCorner = (CVec4 *) & slot->x0;
    CVec4 *highCorner = (CVec4 *) & slot->x1;
    lowCorner->v = _mm_add_ps(lowCorner->v, m->row[3].v);
    highCorner->v = _mm_add_ps(highCorner->v, m->row[3].v);
}

// FUNCTION: 0x00114610
// Whether two entity slots may interact: false for two crashed cars or two kind-5 slots, for two cars with
// +0x20E set, when either plain car has bit 2 of +0x1353, for a 5/3 pair, or when a car has no section.
bool CanSlotsInteract(const CEntitySlot *slotA, const CEntitySlot *slotB)
{
    if (slotA->type == 3 && slotB->type == slotA->type)
        return false;
    if (slotA->type == 5 && slotB->type == slotA->type)
        return false;
    if (slotA->IsCar() && ((CSlotCarFlags *)slotA->obj)->m_20E == 1 && slotB->IsCar() && ((CSlotCarFlags *)slotB->obj)->m_20E == 1)
        return false;
    if (slotA->IsPlainCar() && (((CSlotCarFlags *)slotA->obj)->m_1353 & 4))
        return false;
    if (slotB->IsPlainCar() && (((CSlotCarFlags *)slotB->obj)->m_1353 & 4))
        return false;
    if (slotA->type == 5 && slotB->type == 3)
        return false;
    if (slotB->type == 5 && slotA->type == 3)
        return false;
    if (slotA->IsCar() && ((CSlotCarFlags *)slotA->obj)->m_216 == -1)
        return false;
    if (slotB->IsCar() && ((CSlotCarFlags *)slotB->obj)->m_216 == -1)
        return false;
    return true;
}

// FUNCTION: 0x00114730
// f13a 159 -> MATCH. The mask loop was never the only gap: (1) the cue count and the cue array are one object
// (SCueTable at 0x737680, as CleanUpCrashSlots reads it), so the game reloads the count after the cues[count]
// store; (2) the stolen object's cue (`owned`) is read through world + pick * 0x780 before the cue search and the
// object pointer formed after it; (3) the stores go through one `cue` pointer; (4) `s->type = 6` precedes `pick = 0`.
// With those in place esc409's loop (`do { if (!(mask & bit)) break; bit <<= 1; } while (++i < 16);`, 196 on its
// own) gives the game's registers. Convention notes (esc348): world=EAX, slot=ESI; SetCarMatrix must resolve in the
// harness and Func_111CD0 calls HandleCrashedPair through CrashedPairCall.
// Gives the slot a crash-effect object: the first free one of the 16 (marked in the 64-bit mask), else the
// oldest stealable one, whose slot is freed (kind 8) and whose cue handle is reused.
bool Func_114730(void *world, CEntitySlot *slot)
{
    CCrashSlot6 *s = (CCrashSlot6 *)slot;
    unsigned *handle = (unsigned *)s->obj;
    int i = 0;
    unsigned __int64 bit = 1;
    SCueTable *ct = &g_crashCueTable;
    do {
        if ((*(unsigned __int64 *)((char *)world + 0xE9CA0) & bit) == 0)
            break;
        bit <<= 1;
    } while (++i < 16);
    if (i == 16) {
        float best = 999999.0f;
        s->type = 6;
        int pick = 0;
        int k = 0;
        do {
            CCrashObj *p = (CCrashObj *)((char *)world + 0xC4380) + k;
            if (p->m_220 && !p->m_210 && p->m_224 < best) {
                best = p->m_224;
                pick = k;
            }
            k++;
        } while (k < 16);
        CEntityTable *tab = (CEntityTable *)world;
        for (k = 0; k < tab->Count(); k++) {
            if (tab->slots[k].type == 6 && tab->slots[k].obj == (CCarObject *)((CCrashObj *)((char *)world + 0xC4380) + pick)) {
                tab->slots[k].dirty = 1;
                tab->slots[k].type = 8;
                tab->slots[k].obj = 0;
                break;
            }
        }
        unsigned *owned = ((CCrashObj *)((char *)world + 0xC4380))[pick].m_220;
        int c = 0;
        for (; c < ct->count; c++) {
            if (owned == &ct->cues[c])
                break;
        }
        CCrashObj *o = (CCrashObj *)((char *)world + 0xC4380) + pick;
        o->Release();
        unsigned *cue = &ct->cues[c];
        *cue = *handle;
        ((char *)handle)[3] = 2;
        ((char *)cue)[3] = 1;
        o->Init(s->model, s->vec, cue);
        s->obj = o;
        s->index = (char)pick;
        return true;
    }
    s->index = (char)i;
    s->type = 6;
    *(unsigned __int64 *)((char *)world + 0xE9CA0) |= bit;
    ct->cues[ct->count] = *handle;
    unsigned *cue = &ct->cues[ct->count];
    ct->count++;
    ((char *)handle)[3] = 2;
    ((char *)cue)[3] = 1;
    CCrashObj *n = (CCrashObj *)((char *)world + 0xC4380) + i;
    n->Init(s->model, s->vec, cue);
    s->obj = n;
    return true;
}

// The session's race host as 0x114D10 calls it: three virtual slots (the others are unnamed).
struct CRaceHost
{
    virtual void s0();  virtual void s1();  virtual void s2();  virtual void s3();
    virtual void s4();  virtual void s5();  virtual void s6();  virtual void s7();
    virtual void s8();  virtual void s9();  virtual void s10(); virtual void s11();
    virtual void s12(); virtual void s13(); virtual void s14(); virtual void s15();
    virtual void s16(); virtual void s17(); virtual void s18();
    virtual void Detach(CCarObject *car);               // slot 19 (+0x4C)
    virtual void Attach(CCarObject *car);               // slot 20 (+0x50)
    virtual void s21(); virtual void s22(); virtual void s23(); virtual void s24();
    virtual void s25(); virtual void s26(); virtual void s27(); virtual void s28();
    virtual void s29(); virtual void s30(); virtual void s31(); virtual void s32();
    virtual bool Active(int racerIndex);                // slot 33 (+0x84)
    virtual void s34(); virtual void s35();
    virtual int  Mode();                                // slot 36 (+0x90)
    virtual int  Kind();                                // slot 37 (+0x94)
};
struct CSessionHostView { char pad000[0x1B8]; CRaceHost *m_host; };    // g_session+0x1B8

// The car object's matrix pointer (+0x204), racer index (+0x218) and the reset flag at +0x1554.
struct CSlotCarState
{
    char        pad000[0x204];
    CMatrix    *m_matrix;               // +0x204
    char        pad208[0x218 - 0x208];
    signed char m_racerIndex;           // +0x218
    char        pad219[0x1554 - 0x219];
    char        m_1554;                 // +0x1554
};

// ---- 0x114910: moves an entity slot onto a free crashed-car record ------------------------------------------
// The table's car records: 0x40 of 0x2430 bytes from +0x33780 (+0x210 = in use), and the car list at +0xE6B80.
struct CPoolCar
{
    char     pad000[0x210];
    char     m_210;                     // +0x210 in use
    char     pad211[0x2424 - 0x211];
    CPoolCar *m_2424;                   // +0x2424 partner car (a pair of linked crash records)
    char     m_2428;                    // +0x2428 1 = trailing partner
    char     pad2429[0x2430 - 0x2429];
};
struct CCarPoolView
{
    char     pad000[0x33780];
    CPoolCar m_pool[0x40];              // +0x33780
    char     padC4380[0xE6B80 - 0xC4380];
    CPoolCar *m_cars[0x43];             // +0xE6B80
    int      m_numCars;                 // +0xE6C8C
};
// What the function reads and clears of the car being replaced.
struct COldCarView
{
    char          pad000[0x10C];
    void         *m_10C;                // +0x10C linked crash record (towed)
    void         *m_110;                // +0x110 linked crash record (towing)
    CTrafficCar  *m_114;                // +0x114 traffic route
    int           m_118;                // +0x118
    float         m_11C;                // +0x11C
    char          pad120[0x174 - 0x120];
    unsigned char m_174;                // +0x174
    char          pad175[0x17A - 0x175];
    unsigned char m_17A;                // +0x17A
};
// CTrafficCar::Reset (0x1A0940) expanded here: trafficmodels.cpp's matched ResetCarFields body verbatim (esc508).
static __forceinline void ResetRouteFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->m_38 = 0;
    c->m_47 = 0xFF;
    c->path = 0xFF;
    c->behind = 0xFF;
    c->ahead = 0xFF;
    c->m_2C = 0.0f;
    c->m_00 = 0.0f;
    c->m_04 = 0.0f;
    c->pathParam = 0.0f;
    c->m_34 = 0.0f;
    c->m_20 = 0.0f;
    c->m_1C = 0.0f;
    c->m_08 = 5.0f;
    c->m_0C = -5.0f;
    c->m_flags = flags;
    c->m_4A = 0xFF;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->m_14 = 5.0f;
    c->m_4D = 0;
    c->m_18 = 0.0f;
    c->m_owner = 0xFF;
    c->m_24 = 0.0f;
    c->m_4C = 0;
    c->m_48 = 0;
    c->m_42 = 0xFF;
    c->m_43 = 0xFF;
    c->m_3C = 0xFFFF;
    c->m_3E = 0xFFFF;
}
struct CTrafficAudioCar;
struct CTrafficAudioParams;
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params);    // 0x00134ED0
extern struct CVehicleStats g_vehicleStats[];  // 0x00479560
#define g_vehicleStatsBytes IN_OBJECT(g_vehicleStats, 0, char (*)[])  // 0x00479560 g_vehicleStats (0xB0-byte records)

// FUNCTION: 0x00120ba0
// esc608: matched (was 24; permuter move_stmt + dp, cleaned up). car=EAX, old and slot on the stack, ret 8.
// Turns a free pool car into the crashed copy of `old` (a traffic car hit by a racer): copies its snapshot
// (0x120EC0 into +0x1360), the definition's part matrices (def +0xD00 -> +0x1560, def +0xB80 -> +0x13E0, with the
// part masses at +0x18B0), binds it (0x122830 sets +0x204 to the snapshot's matrix), copies the matrix to the world
// and previous-frame matrices, the audio record, the inertia box (0x109BB0), and the speed/velocity along +Z.
bool __stdcall InitCrashRecord(CPoolCar *carp, void *oldp, int racerPoolSlot)
{
    // esc608: the car is the EAX parameter cast at each use (CAR); a `char *car = (char *)carp` copy, or the
    // counter declared before the memset/CopySnapshot, changes the loops' homes (24 and 119 vs MATCH).
#define CAR ((char *)carp)
    char *old = (char *)oldp;
    memset(CAR + 0x13E0, 0, 0x410 * 4);
    CopySnapshot((const CCarSnapshot *)(old + 0x70), (CCarSnapshot *)(CAR + 0x1360));
    int i = 0;
    for (; i < *(signed char *)(*(char **)(CAR + 0x13A0) + 0xC); i++)
        ((CMatrix *)(CAR + 0x1560))[i] = ((CMatrix *)(*(char **)(CAR + 0x13A0) + 0xD00))[i];
    for (i = 0; i < *(signed char *)(*(char **)(CAR + 0x13A0) + 0xD); i++) {
        ((CMatrix *)(CAR + 0x13E0))[i] = ((CMatrix *)(*(char **)(CAR + 0x13A0) + 0xB80))[i];
        ((float *)(CAR + 0x18B0))[i] = ((float *)(*(char **)(CAR + 0x13A0) + 0x1C))[i] * *(float *)(*(char **)(CAR + 0x13A0) + 0x18);
    }
    *(float *)(CAR + 0x13A4) = 0.0f;
    *(float *)(CAR + 0x13A8) = 1.0f;
    *(float *)(CAR + 0x13AC) = 0.0f;
    *(float *)(CAR + 0x13B0) = 1.0f;
    *(int *)(CAR + 0x2420) = *(signed char *)(old + 0x173);
    CAR[0x242A] = old[0x176];
    ((CVehicle *)CAR)->Func_122830(CAR + 0x1360, CAR + 0x13E0);
    CMatrix *snap = (CMatrix *)(CAR + 0x1360);
    **(CMatrix **)(CAR + 0x204) = *snap;
    *(CMatrix *)(CAR + 0x70) = *snap;
    NormaliseLook((CMatrix *)(CAR + 0x70));
    SetTrafficAudioParams((CTrafficAudioCar *)CAR,
                          (const CTrafficAudioParams *)(g_vehicleStatsBytes + (unsigned char)old[0x176] * 0xB0));
    ((CVehicle *)CAR)->Func_109BB0();
    *(float *)(CAR + 0x1F4) = (*(float *)(CAR + 0x1D4) - *(float *)(CAR + 0x1E4)) * 0.3f;
    CAR[0x13B8] = old[0xC8];
    *(float *)(CAR + 0xBC) = *(float *)(old + 0xC4);
    *(CVec4 *)(CAR + 0xC0) = (*(CMatrix **)(CAR + 0x204))->row[2];
    CVec4 vel = *(CVec4 *)(CAR + 0xC0) * *(float *)(CAR + 0xBC);
    *(float *)(CAR + 0xB0) = vel.x;
    *(float *)(CAR + 0xB4) = vel.y;
    *(float *)(CAR + 0xB8) = vel.z;
    CAR[0x242B] = (char)racerPoolSlot;
    CAR[0x2429] = old[0x177];
    *(int *)(CAR + 0x2424) = 0;
    CAR[0x2428] = 0;
    CAR[0x2403] = 0;
    char *def = *(char **)(CAR + 0x13A0);
    if (*(signed char *)(def + 0x16C8) > 0)
        *(char **)(CAR + 0x2404) = *(char **)(def + 0x16C0) + (unsigned char)old[0x171] * 12;
    else
        *(int *)(CAR + 0x2404) = 0;
    CAR[0x242C] = 1;
    return true;
#undef CAR
}

// esc575: Func_114910's ReleaseCar call goes through this forceinline helper (esc500: a call written in an inline
// candidate carries no aligned context). Written directly, it gave ReleaseCar 0x1A3970 this=EDI/car=ESI and
// RestartDriver 0x111680 an `and esp` frame with car on the stack in the whole-program link (ltcgfull sublink
// surfaces + trafficmodels); through the helper both keep the game's convention (this=ESI/car=EAX, car=EBX).
static __forceinline void SlotReleaseCar(COldCarView *old) { g_trafficSystem.ReleaseCar((CB3TrafficVehicle *)old, true); }

// FUNCTION: 0x00114910 ?Func_114910@CEntityTable@@QAEXPAUCEntitySlot@@HHHHH@Z
// h2c 97 -> MATCH: Func_10E580 declared (table, owner, index); its `Left` notes below are superseded. (esc508 131 -> 97: ResetRouteFields is the matched CTrafficCar::Reset 0x1A0940 body (flags read into a local first, the game's `mov dl,[eax+0x4b]` early; 120) and the driver's Unlink/Clear stand-ins are call-free with the game's clobber sets (the game keeps -1.0f in XMM2 across both calls for stopDistance and m_11C; 97). The callee-saved homes now equal the game's (old note below is stale on that). Left: scratch rotation from the Func_10E580 call set-up (the game loads racerSlot between the count and the car pointer) and the recursive calls' argument load order; tried: a shared `float none = -1.0f` (no change). Older note: block layout, the 4x unrolled free-record scan and all callee calls match; differs: callee-saved homes (game this=EBP, other=EDI, old car=EBX, ours this=EDI, other=EBX, old=EBP), the game pushes `a` raw to BreakerAddTracked (ours setne from the bool conversion; the game's `a` is probably a bool param) and loads other->obj once less; tried: one build only (budget))
void CEntityTable::Func_114910(CEntitySlot *other, int racerPoolSlot, int racerSlot, int a, int b, int c)
{
    COldCarView *old = (COldCarView *)other->obj;
    CCarPoolView *t = (CCarPoolView *)this;
    other->type = 4;
    int i = 0;
    for (; i < 0x40; i++) {
        if (!t->m_pool[i].m_210)
            break;
    }
    t->m_cars[t->m_numCars] = &t->m_pool[i];
    other->obj = (CCarObject *)t->m_cars[t->m_numCars];
    InitCrashRecord(t->m_cars[t->m_numCars], old, racerPoolSlot);
    Func_10E580((CRecordTable *)g_64ACE8, (ICrashSlotOwner *)t->m_cars[t->m_numCars], racerSlot);
    other->model = ((CSlotCarState *)t->m_cars[t->m_numCars])->m_matrix;
    ((CSlotBoundsView *)other)->m_box = (CVec4 *)((char *)t->m_cars[t->m_numCars] + 0x1D0);
    t->m_numCars++;
    if (g_session) {
        CRaceHost *host = ((CSessionHostView *)g_session)->m_host;
        if (host && (host->Mode() == 6 || host->Kind() == 3 || host->Kind() == 4 || host->Kind() == 5))
            BreakerAddTracked(&g_breakerState, (char *)other->obj, (char *)old, *(bool *)&a);
    }
    if ((char)c && old->m_110) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == 3 && slots[j].obj == old->m_110)
                break;
        }
        Func_114910(&slots[j], racerPoolSlot, racerSlot, a, 0, 1);
        CPoolCar *p = (CPoolCar *)slots[j].obj;
        CPoolCar *mine = (CPoolCar *)other->obj;
        p->m_2428 = 1;
        p->m_2424 = mine;
        mine->m_2428 = 0;
        mine->m_2424 = p;
    }
    if ((char)b && old->m_10C) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == 3 && slots[j].obj == old->m_10C)
                break;
        }
        Func_114910(&slots[j], racerPoolSlot, racerSlot, a, 1, 0);
        CPoolCar *p = (CPoolCar *)slots[j].obj;
        CPoolCar *mine = (CPoolCar *)other->obj;
        mine->m_2428 = 1;
        mine->m_2424 = p;
        p->m_2428 = 0;
        p->m_2424 = mine;
    }
    old->m_174 |= 2;
    if (g_trafficFrozen)
        return;
    old->m_17A |= 1;
    if (old->m_114) {
        old->m_114->Unlink();
        ((CTrafficRoute *)old->m_114)->Clear();
        CTrafficCar *route = old->m_114;
        ResetRouteFields(route);
        route->behind = g_trafficSystem.m_routeCursor->m_49;
        g_trafficSystem.m_routeCursor = route;
        ClearSlotBit(g_trafficSystem.m_freeRoutes, route->m_49);
        route->m_flags &= ~CARFLAG_FREE;
        old->m_114 = 0;
    }
    if (old->m_118) {
        old->m_118 = 0;
        old->m_11C = -1.0f;
    }
    if (g_trafficFrozen) {
        if (old->m_110)
            ((CB3TrafficVehicle *)old->m_110)->Remove();
    } else if (old->m_110 && !(old->m_174 & 2)) {
        ((CB3TrafficVehicle *)old->m_110)->Remove();
    }
    SlotReleaseCar(old);
    old->m_174 = 0;
}

// FUNCTION: 0x00114d10
// Releases every car of racer `racerIndex` from the session host, then (when the host is still active for that
// racer) resets the racer's cars in the entity table: the crash kinds are reset and flagged dirty, a plain car is
// moved far off the track, anything else is just reset; finally the host re-attaches the released cars.
// (SetCarMatrix takes the car in EDX in the driver's stand-in, as in vehicle_001.standins.cpp.)
void __stdcall Func_114D10(CEntityTable *table, int racerIndex)
{
    CRaceHost *host = ((CSessionHostView *)g_session)->m_host;
    bool released[kMaxRacers];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CCarObject *car = table->slots[i].obj;
        released[i] = false;
        if (((CSlotCarState *)car)->m_racerIndex == racerIndex) {
            host->Detach(car);
            released[i] = true;
        }
    }
    if (host->Active(racerIndex)) {
        for (int j = 0; j < table->Count(); j++) {
            CEntitySlot *slot = &table->slots[j];
            if (table->slots[j].IsCar()) {
                CCarObject *car = slot->obj;
                if (((CSlotCarState *)car)->m_racerIndex == racerIndex) {
                    if (slot->type == 4 || slot->type == 6 || slot->type == 7) {
                        car->Reset();
                        slot->dirty = 1;
                    } else if (slot->type != 1) {
                        car->Reset();
                    } else {
                        ((CSlotCarState *)car)->m_matrix->row[3].y = -100000.0f;
                        SetCarMatrix((CVtCar *)car, ((CSlotCarState *)car)->m_matrix);
                        ((CSlotCarState *)car)->m_1554 = 1;
                    }
                }
            }
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (released[i])
            host->Attach(table->slots[i].obj);
    }
}

// FUNCTION: 0x00114e60
void BuildNearLists(CProximityTable *table)
{
    int racers = g_raceState.numRacers;
    for (int i = 0; i < racers; i++) {
        table->count[i] = 0;
        for (int j = 0; j < table->objectCount; j++) {
            CVec4 diff = Vec4Sub(table->slots[i].model->row[3], table->objects[j]->model->row[3]);
            float d = LengthSq(diff);
            if (d < 256.0f && table->count[i] < 16) {
                ((unsigned char *)table->list)[i * 16 + table->count[i]] = (unsigned char)j;
                table->count[i]++;
            }
        }
    }
}

// The game inlines the dot product and the scaled subtraction here but calls Length, Normalise, operator-,
// operator*= and IsNearZero out of line, so the SSE maths is written out (inline_depth(0) stops helpers inlining).
// Removes the part of a contact velocity that points into either car's surface normal (+0x170), keeping its
// length; falls back to the car's own reversed velocity when nothing is left.
#pragma inline_depth(0)
// The dot product's `float r` and the scale's `float t` are the locals of the two inlined helper bodies (Dot,
// operator*(float)), so each sits in its own block: sibling blocks share one slot (0x1C), as in the game (esc50_slots).
// FUNCTION: 0x00114F30
// (formerly not matching:  every stack slot now equals the game (esc50_slots: helper-local blocks); left: the out-of-line CVec4::operator- call (0x11570) has the game's convention (this pushed, return slot in EAX) only in the core harness: here LTCG builds it as thiscall (this ECX, slot pushed), which also shifts the lea registers of block 2; tried: extra operator- callers in the driver, -inlT56 link flags)
// For each car in the contact whose surface flag is set, removes the part of its vector that
// points into the surface normal (dot < -0.1), keeping the vector's length.
void CSlotContact::Func_114F30(CVec4 *vecA, CVec4 *vecB)
{
    float dot, length;
    CCarView *carA = (CCarView *)a->obj;
    CCarView *carB = (CCarView *)b->obj;
    if (carA->m_212 && !IsNearZero(*vecA)) {
        CVec4 dir;
        dir.v = vecA->v;
        CVec4 normal;
        normal.v = carA->m_170.v;
        {
            __m128 prod = _mm_mul_ps(dir.v, normal.v);
            __m128 yzwx = _mm_shuffle_ps(prod, prod, 0x39);
            __m128 sum = _mm_add_ss(prod, yzwx);
            __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
            sum = _mm_add_ss(sum, zwxy);
            float r;
            _mm_store_ss(&r, sum);
            dot = r;
        }
        if (dot < -0.1f) {
            length = dir.Length();
            {
                float t = dot;
                dir.v = _mm_sub_ps(dir.v, _mm_mul_ps(normal.v, _mm_load1_ps(&t)));
            }
            if (!IsNearZero(dir))
                dir.Normalise();
            else
                dir.v = (-carA->m_vel).v;
            dir *= length;
            vecA->v = dir.v;
        }
    }
    if (carB->m_212 && !IsNearZero(*vecB)) {
        CVec4 dir;
        dir.v = vecB->v;
        CVec4 normal;
        normal.v = carB->m_170.v;
        {
            __m128 prod = _mm_mul_ps(dir.v, normal.v);
            __m128 yzwx = _mm_shuffle_ps(prod, prod, 0x39);
            __m128 sum = _mm_add_ss(prod, yzwx);
            __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
            sum = _mm_add_ss(sum, zwxy);
            float r;
            _mm_store_ss(&r, sum);
            dot = r;
        }
        if (dot < -0.1f) {
            length = dir.Length();
            {
                float t = dot;
                dir.v = _mm_sub_ps(dir.v, _mm_mul_ps(normal.v, _mm_load1_ps(&t)));
            }
            if (!IsNearZero(dir))
                dir.Normalise();
            else
                dir.v = (-carB->m_vel).v;
            dir *= length;
            vecB->v = dir.v;
        }
    }
}
#pragma inline_depth()

// ---- 0x00115130 CarMgrCall: the shock wave of a crashing car --------------------------------------------------
#include "core/random.h"
#include "audio/sound3d.h"
#include "camera/cartables.h"
#include "debug/entitymgr.h"
// TODO(merge): local views of the car, the manager and its pools; the fields belong in CCarView / the entity table.
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
struct SBlastRacerId { char pad000[0x1970]; CgsID m_id; };                  // +0x1970
// A body the wave pushes: crash-effect pool objects (0x780 bytes) and manager objects (0x4E0 bytes).
struct SBlastObj
{
    char    pad000[0x1CC];
    float   m_1CC;                      // +0x1CC spin scale
    char    pad1D0[0x1F0 - 0x1D0];
    float   m_1F0;                      // +0x1F0 mass
    char    pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x20E - 0x208];
    bool    m_20E;                      // +0x20E
};
struct SBlastObjA : SBlastObj { char tail[0x4E0 - sizeof(SBlastObj)]; };
struct SBlastObjB : SBlastObj { char tail[0x780 - sizeof(SBlastObj)]; };
typedef char CheckSize_SBlastObjA[sizeof(SBlastObjA) == 0x4E0 ? 1 : -1];
typedef char CheckSize_SBlastObjB[sizeof(SBlastObjB) == 0x780 ? 1 : -1];
struct SBlastCar
{
    char           pad000[0x1F0];
    float          m_1F0;               // +0x1F0 mass
    char           pad1F4[0x204 - 0x1F4];
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0x215 - 0x208];
    unsigned char  m_215;               // +0x215 kind
    char           pad216[0xCC4 - 0x216];
    CPartState    *m_damage;            // +0xCC4
    char           padCC8[0x13F4 - 0xCC8];
    SBlastRacerId *m_racer;             // +0x13F4
    char           pad13F8[0x2429 - 0x13F8];
    unsigned char  m_2429;
    unsigned char  m_242A;
};
struct SMgrBlast
{
    char             pad0000[0xC4380];
    SBlastObjB       m_crash[32];       // +0xC4380 crash-effect pool
    SBlastObjA       m_objs[64];        // +0xD3380
    SBlastCar       *m_cars[64];        // +0xE6B80 racers' cars
    char             padE6C80[0xE6C8C - 0xE6C80];
    int              m_carCount;        // +0xE6C8C
    char             padE6C90[0xE9C98 - 0xE6C90];
    unsigned __int64 m_used;            // +0xE9C98 in-use mask of m_objs
    unsigned __int64 m_usedCrash;       // +0xE9CA0 in-use mask of m_crash
    unsigned char    m_ids[4];          // +0xE9CA8 cars that already made a wave (0xFF = free)
};
typedef char CheckOff_SMgrBlast[offsetof(SMgrBlast, m_objs) == 0xD3380 && offsetof(SMgrBlast, m_cars) == 0xE6B80
                                && offsetof(SMgrBlast, m_carCount) == 0xE6C8C && offsetof(SMgrBlast, m_ids) == 0xE9CA8 ? 1 : -1];
struct SBlastTune { float force; float range; };
extern SBlastTune g_blastTable[];       // 0x005A8D18 per car index: force, range
extern float g_blastRangeB;             // 0x003EBE84 20
extern float g_blastRangeA;             // 0x003EBE88 30
extern float g_blastForceB;             // 0x003EBE8C 2
extern float g_blastForceA;             // 0x003EBE90 3
extern int   g_blastDirs;               // 0x003EBE94 6
extern CVec4 g_40ADE0;                  // 0x0040ADE0 (1,0,0,0)
extern float g_blastDebrisScale;        // 0x003EBE98 35
extern float g_blastSpinScale;          // 0x003EBE9C 0.35
struct CSlotCar;

// One manager or crash-pool object inside the radius: a random push, applied with ApplyForce.
// m41x: d (the push direction) and rv (the random offset) are CarMgrCall's own locals, one pair for the cars' loop and both pools:
// that makes every stack slot the game's.
static __forceinline void BlastObject(SBlastObj *o, const CVec4 &myPos, float range, CVec4 &d, CVec4 &rv)
{
    CVec4 pos = o->m_matrix->row[3];
    d.v = _mm_sub_ps(pos.v, myPos.v);
    float dist = d.Length();
    if (range > dist) {
        if (IsNearZero(d)) {
            d.x = 0.0f;
            d.z = 0.0f;
        } else
            d.Normalise();
        d.y = 0.65f;
        d.Normalise();
        float fall = ClampF((1.0f - dist / range) * 2.0f, 0.0f, 1.0f);
        float f = o->m_1F0 * fall;
        f *= g_blastDebrisScale;
        d *= f;
        CRandom *rng = (CRandom *)g_64ACE8;
        float rx = (float)(unsigned)rng->Int() * g_breakerRandScale;
        rx -= 0.5f;
        rv.x = rx;
        rv.y = 0.5f * ((float)(unsigned)rng->Int() * g_breakerRandScale);
        rv.z = (float)(unsigned)rng->Int() * g_breakerRandScale - 0.5f;
        rv.Normalise();
        float t = (float)(unsigned)rng->Int() * g_breakerRandScale;
        t = t * g_blastSpinScale * o->m_1CC;
        rv *= t;
        CVec4 at =o->m_matrix->row[3];
        CVec4 p;
        p.v = _mm_add_ps(at.v, rv.v);
        ((CCarEntity *)o)->ApplyForce(d, p);
        o->m_20E = false;
    }
}

// esc500: the call to 0x111750 sits in an inline helper. A call written in CarMgrCall's own body (an aligned frame)
// carries its aligned context, which re-homes 0x111750's callee-saved register params on the stack (mgr pushed,
// ret 0xc); a call expanded from an inline function's body does not, so the game's racer=EBX / mgr direct form
// needs this (0x111750 93 -> 44, 0x115130 610 -> 604; ltcg-matching.md "esc500").
inline void BlastHitCar(SBlastCar *car, CCarMgr *mgr, CB3TrafficVehicle *drv)
{
    Func_111750(mgr, (CRacer *)drv, (CRacer *)car, 1);
}

// A car's shock-wave radius and force from the table (each looks the car up again, as the game does).
static __forceinline float BlastRangeOf(CgsID id)
{
    int i = FindCarIndex(id);
    if (i == -1)
        return 0.0f;
    return g_blastTable[i].range;
}
static __forceinline float BlastForceOf(CgsID id)
{
    int i = FindCarIndex(id);
    if (i == -1)
        return 0.0f;
    return g_blastTable[i].force;
}

// h9v 376 -> 329: range and force through two inline lookups with an early return (the zero is stored after the compare,
// as in the game), the car read from its parameter each time (no typed local), 1600 * (force * ..) and the spin scale as
// two statements. Left: the game's frame is 0x10 smaller and holds the car in EBX, the manager in ESI.
// m8v (159 unchanged, 122 forms), not used (equal arms): `CVec4 myPos = (car->m_matrix ? car->m_matrix : car->m_matrix)->row[3];` for the four
// word copies (car in EBX, `add eax,30h`, the fmul order) with `nd[k] = c ? dist : dist;`: 145 here; a 146 variant of it was 96 in the
// whole-program link (109 for the form below). Left there: stack slots only, plus the last loop's pad, which follows a slot's displacement size (0x7c / 0x8c). The
// slots do not move with names, declaration order, equal arms or ClampF's form.
// m15v (unchanged, 44 link builds): `CVec4 myPos = (m ? m : m)->row[3];` replaces the word copies (same code). One vector object more or less in the
// first BlastObject expansion permutes all the tied slots (pos / rv, the switch arms), always to another wrong order; blocks and pins do nothing.
// s2x: the harness gives the link's 109 now (0x125100's stand-in pinned its vector), so it can be judged here. Slots only: pos / nd and three
// clamp slots exchanged; the slot model asks for nd made before the car loop's pos (docs/research/batches/s2x.md).
// m41x 109 -> 21: one d and one rv for the whole function; all stack slots are the game's (the notes above on slots are settled). 6, not
// used: with it `CVec4 myPos = (m ? m : m)->row[3];` for the word copies (m = car's m_matrix; equal arms) and `float spin = o->m_1CC;`
// in BlastObject; left there only the second pool's fmul order (its o->m_1CC loads through a temporary whose number must be a multiple of 4).
// FUNCTION: 0x00115130 CarMgrCall (NONMATCHING 21; older notes: 109; m3v, on purpose: the pools' two vectors are block locals again (l3v's shared pair scores 88
// here but 269 in the whole program, where the frame becomes 0x124; now 109 there, frame 0x114 and nearly every slot the game's). Judge it
// in the link, not here. Left there: nd / pos exchanged, three clamp slots, three arm vectors, `add eax,30h`. m2v 140 -> 88: my position copied word by word through carIn gives carIn the game's EBX
// (four reads count as four uses; reading the id twice or an equal-arm ternary on it gives EBX too, but turns EAX/ECX/EDX: 121); the last
// loop's target copied by component gives its BL / EDX. Left: the row's address (add eax,30h) before that copy, one fmul order, slots
// 0x20 / 0x30 and the three clamp slots 0x50-0x58. l3v 209 -> 140: the pool objects' push and offset vectors are one pair of locals
// for both pool loops (one of the two alone 209 / 358; pos, p or at the same way 335 to 429). Left: slots 0x20 / 0x30 (the pools' length
// temporaries / the directions) exchanged, carIn's register, the last loop's 0xF0. l2w 328 -> 209: 0x111750 matches, so its caller gets the game's registers (234); no copy of
// nearCount in the last loop, rv.x in two steps (209). Left: carIn in EBX from the entry on (ours EDI, then memory), the 0xF0 constant in BL
// and no alignment before the last loop, one fmul order in the first BlastObject; the slot rows are pairs exchanged (car's pos / nd, d / the
// first arm's v). Same code: names and places of the arms' vectors, of nd / nc, BlastHitCar's forms, bit field for the dirty nibble. h16v 349 -> 328 (the 300 below was scored with FindCarIndex and SetPartTarget as opaque stand-ins; with their real bodies linked the old source is 349): the racer id read once as a value, as the game loads it; the kick direction index a local; f in two statements. Left: d and the shared kick slot 0x10 apart, the car loop's index in EDI (ours EBX), the last loop steps n after the first store. h13v 307 -> 300: the racer read once, m_mode stored before m_flags; 100 forms: the id as a local, by value or by reference, the car position copy-initialised (the game's four dword moves), nd / nc order, my position's place: no gain. h11v 329 -> 307 with a behaviour fix: the near list's insertion compares with nd[k], not nd[k - 1] (alone 329 -> 437, car then in EBX as in the game); the kick vectors in their own arms, pos assigned, the part state through one pointer, the last loop a while; the id is read twice here (the game loads it once; a local scored 398 in an earlier variant that is 321 without it). Left: d and the shared kick slot exchanged (0x30 / 0x20), nd / nc 0x10 / 0x30 high; older: 329; older: w51a 376, not re-tuned: first rows read: the game homes car in EBX at the entry (`push ebx; mov ebx,[ebp+0xc]`), pushes ESI/EDI after the `cmp cl,4`, mgr in ESI for the id scan, and reloads car from [ebp+0xc] after the 64-bit id (`mov edi,[eax+0x1970]; mov ebx,[eax+0x1974]` clobbers EBX, `mov ebx,[ebp+0xc]` after the second FindCarIndex); ours homes car in ESI and mgr in EDI, so the id halves land in ESI/EBX; the game's range/force arms store `xorps; movss [esp+0x18]` after the compare, ours before; frame 0x114 vs 0x124; w4b 604 -> 376: pool loops name the singleton g_carMgr (absolute 0x71E894/0x70F894 pointer walks ending on `cmp esi,end`, masks at 0x734FA8/0x734FB0), not the mgr parameter; the traffic loop is an index `for` over &g_trafficDrivers[ti] (pointer end compare instead of a stack down-counter); near list = float dist + nd[4]/nc[4] indexed k-1 with `0 < k - 1` (the operand direction of that test moved d/case-0 to the game's slots 0x30/0x20; `k - 1 > 0` is +150); d block-scoped in the cars loop (frame 0x134 -> 0x114 -> 0x124); case 1/4/default vectors at function scope (permuter); m_flags |= 1 before m_mode = 2. Left: frame 0x124 vs 0x114 (nc/myPos slots 0x10 high), car in EBX/mgr in ESI/loop counter in EDI vs ours (callee 0x111750 takes mgr in EDI, game ESI), final loop's pointer IV; esc500 610 -> 604: the 0x111750 call through BlastHitCar; frame 0x144 vs the game's 0x114 (about three extra CVec4 slots from the BlastObject helper's pos/at/rv copies), so every [esp+N] differs; the prologue, id scan, range/force selection, SSE maths and the call set-ups follow the game; the driver loop is a pointer walk with a down-counter in ours (the game compares edi to the array end); tried: CONV_STACK on both flags (needed, else wide arrives in AL), volatile flags (game rereads them), BlastObject as a forceinline helper shared by both pools; esc468 944 -> 610: per-arm `CVec4 v; v.v = g.v;` (movaps into its own slot per arm, one shared call: 710), the traffic loop's distance on its own local (the game never stores it; the shared address-taken d did: 653 with the p sum below), the car loop's row copied into `pos` (int moves at [esp+0x90]: 610); ApplyForce's point is a separate sum `p` (game: at at 0x60, at+rv at 0xC0); tried: d shared with BlastObject by reference (748). Left: frame still 0x134 vs 0x114 (slot packing) and Func_111750's convention (game racer EBX, mgr ESI; ours pushes mgr), which is that function's open problem)
// The shock wave of a crash: pushes nearby traffic, racers' cars, manager objects and crash-pool objects.
void __stdcall CarMgrCall(CCarMgr *mgrIn, CCarView *carIn, MATCH_VOLATILE bool wide, MATCH_VOLATILE bool narrow)
{
    CONV_STACK(wide);
    CONV_STACK(narrow);
    SMgrBlast *mgr = (SMgrBlast *)mgrIn;
    CVec4 myPos;                            // copied word by word: each word reads carIn again (m2v)
    ((int *)&myPos)[0] = ((const int *)&((SBlastCar *)carIn)->m_matrix->row[3])[0];
    ((int *)&myPos)[1] = ((const int *)&((SBlastCar *)carIn)->m_matrix->row[3])[1];
    ((int *)&myPos)[2] = ((const int *)&((SBlastCar *)carIn)->m_matrix->row[3])[2];
    ((int *)&myPos)[3] = ((const int *)&((SBlastCar *)carIn)->m_matrix->row[3])[3];
    CVec4 d, rv;                            // m41x: push direction (cars and pools) and random offset (pools), see BlastObject
    int nearCount = 0;
    if (((SBlastCar *)carIn)->m_215 == 4) {
        unsigned char cid = ((SBlastCar *)carIn)->m_2429;
        int i = 0;
        do {
            unsigned char id = mgr->m_ids[i];
            if (id == 0xFF) {
                mgr->m_ids[i] = cid;
                break;
            }
            if (id == cid)
                return;
            i++;
        } while (i < 4);
    }
    float range, force;
    if (wide) {
        range = g_blastRangeA;
        force = g_blastForceA;
    } else if (narrow) {
        range = g_blastRangeB;
        force = g_blastForceB;
    } else {
        CgsID id = ((SBlastCar *)carIn)->m_racer->m_id;
        range = BlastRangeOf(id);
        force = BlastForceOf(id);
    }
    float limit = range;
    if (wide)
        carIn->Func_127180();
    for (int ti = 0; ti < 254; ti++) {
        CB3TrafficVehicle *drv = &g_trafficDrivers[ti];
        if (1 & drv->m_174) {
            if (!(drv->m_174 & 2)) {
                CVec4 dt;
                dt.v = _mm_sub_ps(drv->m_matrix.row[3].v, myPos.v);
                {
                    if (range > dt.Length())
                        BlastHitCar((SBlastCar *)carIn, mgrIn, drv);
                }
            }
        }
    }
    float nd[4];
    SBlastCar *nc[4];
    for (int i = 0; i < mgr->m_carCount; i++) {
        SBlastCar *c = mgr->m_cars[i];
        CVec4 pos = c->m_matrix->row[3];
        d.v = _mm_sub_ps(pos.v, myPos.v);
        float dist = d.Length();
        if (dist < range) {
            if (IsNearZero(d)) {
                d.x = 0.0f;
                d.z = 0.0f;
            } else
                d.Normalise();
            d.y = 0.7f;
            d.Normalise();
            float fall = ClampF((1.0f - dist / range) * 2.0f, 0.0f, 1.0f);
            float f = 1600.0f * (force * (fall / c->m_1F0));
            ((CSlotCar *)c)->Func_125100(0x10, f, &d);
            int dir = i % g_blastDirs;
            switch (dir) {
            case 0: {
                CVec4 v; v.v = g_40ADF0.v;
                ((CSlotCar *)c)->Func_125100(1, f, &v);
                break;
            }
            case 1: {
                CVec4 kickB; kickB.v = g_40ADF0.v;
                ((CSlotCar *)c)->Func_125100(8, f, &kickB);
                break;
            }
            case 2: {
                CVec4 v; v.v = g_40ADE0.v;
                ((CSlotCar *)c)->Func_125100(0x20, f, &v);
                break;
            }
            case 3: {
                CVec4 v; v.v = g_40ADE0.v;
                ((CSlotCar *)c)->Func_125100(0x40, f, &v);
                break;
            }
            case 4: {
                CVec4 kickE; kickE.v = g_40ADF0.v;
                ((CSlotCar *)c)->Func_125100(4, f, &kickE);
                break;
            }
            case 5: {
                CVec4 v; v.v = g_40ADE0.v;
                ((CSlotCar *)c)->Func_125100(0x40, f, &v);
                break;
            }
            default: {
                CVec4 kickD; kickD.v = g_40ADF0.v;
                ((CSlotCar *)c)->Func_125100(2, f, &kickD);
                break;
            }
            }
            CPartState *parts = c->m_damage;
            parts->m_mode = 2;
            parts->m_flags |= 1;
            ((CCarView *)c)->Func_1253C0(true);
            if (g_trafficCarIds[c->m_242A] == 0x77042838671E0800ULL && range * 0.5f > dist) {
                SetPartTarget((const CPartVec3 *)&c->m_matrix->row[3], (CVehicle *)c);
                ((CCarView *)c)->Func_127180();
            } else if ((1 << c->m_215) & 2) {
                if (limit > dist) {
                    int n = nearCount;
                    if (n < 4)
                        nearCount = ++n;
                    // Behaviour fix (h11v): the game compares with entry k itself (0x1156B0), not with the one
                    // before it. While the list grows, that entry is the new slot, so what it holds there decides
                    // how far the car moves up: the original's own bug, kept.
                    int k = n - 1;
                    while (0 < k && dist < nd[k]) {
                        nc[k] = nc[k - 1];
                        nd[k] = nd[k - 1];
                        k--;
                    }
                    nc[k] = c;
                    nd[k] = dist;
                    if (n == 4)
                        limit = nd[3];
                }
            }
        }
    }
    // The pool loops name the manager object itself (absolute addresses in the game), not the parameter.
    SMgrBlast *pools = (SMgrBlast *)&g_carMgr;
    for (int i = 0; i < 64; i++) {
        SBlastObjA *o = &pools->m_objs[i];
        if (((1ULL << i) & pools->m_used) != 0 && o)
            BlastObject(o, myPos, range, d, rv);
    }
    for (int i = 0; i < 32; i++) {
        SBlastObjB *o = &pools->m_crash[i];
        if (((1ULL << i) & pools->m_usedCrash) != 0 && o)
            BlastObject(o, myPos, range, d, rv);
    }
    SetPartTarget((const CPartVec3 *)&((SBlastCar *)carIn)->m_matrix->row[3], (CVehicle *)carIn);
    while (nearCount) {
        SBlastCar *c = nc[--nearCount];
        c->m_damage->m_dirty |= 0xF0;
        c->m_damage->m_flags |= 0x10;
        const CPartVec3 *src = (const CPartVec3 *)&c->m_matrix->row[3];
        CPartVec3 *dst = &c->m_damage->m_target;
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        c->m_damage->m_targetTime = g_worldTime;
    }
}

// Entity-slot kinds, written out because the game inlines these tests here (0x10FB20 / 0x10FB50 are called
// out of line elsewhere in the same function).
// They take the slot, not its type byte, so each inlined test reads the type again (the game reloads it at every test).
static __forceinline bool SlotIsCar(const CEntitySlot *s)
{
    return s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4 || s->type == 6 || s->type == 7;
}
static __forceinline bool SlotIsPlain(const CEntitySlot *s)
{
    return s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4;
}
// IsCar where the game calls it (0x10FB20): plain inlining expands the first of the four calls.
#pragma inline_depth(0)
static __forceinline bool SlotIsCarCall(const CEntitySlot *s) { return s->IsCar(); }
#pragma inline_depth()
static __forceinline void SwapSlots(CSlotContact *c)
{
    CEntitySlot *t = c->a;
    c->a = c->b;
    c->b = t;
}

// 0x0012FA40 (physics_002.cpp; damage=EAX, c=ECX, the rest on the stack, ret 0x2C): spawns one piece.
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70

// The object the session keeps at +0x1B8; slot 42 (+0xA8) tells whether the replay is a network one.
#define SESSION_DUMMY_VSLOT(n) virtual void s##n();
struct CSessionRules
{
    SESSION_DUMMY_VSLOT(0) SESSION_DUMMY_VSLOT(1) SESSION_DUMMY_VSLOT(2) SESSION_DUMMY_VSLOT(3)
    SESSION_DUMMY_VSLOT(4) SESSION_DUMMY_VSLOT(5) SESSION_DUMMY_VSLOT(6) SESSION_DUMMY_VSLOT(7)
    SESSION_DUMMY_VSLOT(8) SESSION_DUMMY_VSLOT(9) SESSION_DUMMY_VSLOT(10) SESSION_DUMMY_VSLOT(11)
    SESSION_DUMMY_VSLOT(12) SESSION_DUMMY_VSLOT(13) SESSION_DUMMY_VSLOT(14) SESSION_DUMMY_VSLOT(15)
    SESSION_DUMMY_VSLOT(16) SESSION_DUMMY_VSLOT(17) SESSION_DUMMY_VSLOT(18) SESSION_DUMMY_VSLOT(19)
    SESSION_DUMMY_VSLOT(20) SESSION_DUMMY_VSLOT(21) SESSION_DUMMY_VSLOT(22) SESSION_DUMMY_VSLOT(23)
    SESSION_DUMMY_VSLOT(24) SESSION_DUMMY_VSLOT(25) SESSION_DUMMY_VSLOT(26) SESSION_DUMMY_VSLOT(27)
    SESSION_DUMMY_VSLOT(28) SESSION_DUMMY_VSLOT(29) SESSION_DUMMY_VSLOT(30) SESSION_DUMMY_VSLOT(31)
    SESSION_DUMMY_VSLOT(32) SESSION_DUMMY_VSLOT(33) SESSION_DUMMY_VSLOT(34) SESSION_DUMMY_VSLOT(35)
    SESSION_DUMMY_VSLOT(36) SESSION_DUMMY_VSLOT(37) SESSION_DUMMY_VSLOT(38) SESSION_DUMMY_VSLOT(39)
    SESSION_DUMMY_VSLOT(40) SESSION_DUMMY_VSLOT(41)
    virtual bool IsNetworkReplay();     // slot 42
};
struct CSessionRulesOwner { char pad[0x1B8]; CSessionRules *m_rules; };     // +0x1B8

// Classifies a contact between two entity slots (cars, crashed cars, walls), runs the handler for that pair
// and, for two plain cars with locked parts, spawns the debris for both and tells the breaker scorer.
// The game calls Normalise (0x11640) and the negation (0x11570) out of line; they are called through member pointers so
// they stay out of line under inline_depth(1). The depth is 1, not 0, so that CarHit112170 is inlined: a direct call to
// 0x112170 from this body (which holds the CVec4 `dir`) re-homes 0x112170's EBX `player` on the stack under LTCG, a call
// from a forceinline wrapper with no aligned object does not (esc44; the game passes it in EBX).
static __forceinline void CarHit112170(CCarView *car, bool replay, CCarDamageView *dmg, char *player)
{
    car->Func_112170(replay, dmg, player);
}

// esc348: HandleCrashedPair from a wrapper too, for the same reason two levels down: a direct call left
// CCrashObj::Init's EBX `vec` (HandleCrashedPair -> 0x114730 -> 0x11A020) on the stack, so 0x114730 kept
// `slot` in EBX instead of the game's ESI.
static __forceinline void CrashedPairCall(void *world, CSlotContact *pair)
{
    HandleCrashedPair(world, pair);
}

// esc72: Normalise and the negation are called from these wrappers (inlined at depth 1, so the calls inside them are at
// depth 2 and stay out of line) rather than through member pointers: a member pointer takes the function's address,
// and an address-taken function keeps plain thiscall (this=ECX) for every caller, while the game's copies take
// this in EAX (0x11640, 0x11570: 10 matched callers differed at their call in the final link).
// (SlotNormalise is defined above Func_113960; the negation is written at its one call.)

#pragma inline_depth(1)
// h9v 457 -> MATCH: no slot locals: `a` / `b` are read through the members at every use and the kind tests take the slot
// (457 -> 204: that also puts each arm right after its own condition); the cars read again after Normalise (67), `-dir`
// written at the call (14), one `def` for both cars (0). With `sa` / `sb` or type-byte locals: 320-392.
// FUNCTION: 0x00111CD0 Func_111CD0 (history: w49g 457 no change; layout read from both listings: for `(A && B) || (C && D)` the game emits A-false -> C, B-true -> THEN (forward), C-false -> ELSE, D-false -> ELSE and falls into THEN (so THEN sits right after the condition and the next else-if follows the arm); ours ends the second pair with `cmp bl,3; je THEN` and falls into the next else-if's conditions, so every else-if condition precedes every arm (arms land in the order 1, 3, 2: the THEN blocks are sunk, not source order). The game also re-reads `mov al,[edi]` (sa->type) at the head of each else-if chain while ours reuses BL; w25a 457 (was 467 in this TU's last build; no source change this wave); tried, all 456-457: ta/tb type-byte locals (head tests only, or all), both slots loaded before an `||` of the two ==8 tests, the whole else-if chain inverted (`if (!c1) { c2..c4 } else { arm1 }`), the c1 condition in a `bool` local: VC canonicalises them all to the same layout; the layout difference is not the source order: ours emits every condition of the chain first (arm1/arm2 bodies after the IsCar tests, 110 moved rows), the game places each arm right after its own condition and ends it with `jmp 0x111E53`; the conv lines naming 0x1135E0/0x10C550/0x11570 are call-pairing artifacts of that reordering (symbols.csv has 0x1135E0 = HandleCarContact, 0x10C550 = CrashKindIsLow); esc448 467; re-enabled esc44; the shape, this=EAX->ESI copy and tail calls follow the game; differs: the game keeps the sa/sb type bytes in DL/CL and the slots in EDI/EBX, ours caches a type byte in BL and spills sa, so the register homes and frame offsets shift; tried (p406): ta/tb locals vs direct reads)
void CSlotContact::Func_111CD0(void *world)
{
    CONV_STACK(world);
    point.v = _mm_setzero_ps();
    normal.v = _mm_setzero_ps();
    hit = false;
    depth = 0.0f;
    pad2D[0] = 0;
    if (a->type == 8)
        return;
    if (b->type == 8)
        return;
    if ((SlotIsCar(a) && b->type == 3) || (SlotIsCar(b) && a->type == 3)) {
        if (a->type == 3)
            SwapSlots(this);
        if (SlotIsPlain(a))
            Func_112E70(world, this);
        else
            HandleCarContact(world, this);
    } else if (SlotIsRacer(a) && SlotIsRacer(b)) {
        if (!*((char *)a->obj + 0x210) && !*((char *)b->obj + 0x210)) {
            Func_1121F0(this);
        } else {
            if (!*((char *)b->obj + 0x210))
                SwapSlots(this);
            SContactWorld w = { world };
            Func_113960(w, this);
        }
    } else if ((SlotIsCarCall(a) && b->type == 5) || (SlotIsCarCall(b) && a->type == 5)) {
        if (a->type == 5)
            SwapSlots(this);
        CrashedPairCall(world, this);
    } else if (SlotIsCarCall(a) && SlotIsCarCall(b)) {
        if (CrashKindIsLow((const unsigned char *)b))
            SwapSlots(this);
        SContactWorld w = { world };
        Func_113960(w, this);
    }
    if (!hit)
        return;
    if (!SlotIsPlain(a) || !b->IsPlainCar())
        return;
    if (!*((char *)a->obj + 0x210) || !*((char *)b->obj + 0x210))
        return;
    bool replay = g_game.IsShowingReplay();
    bool scoreHeat = replay ? ((CSessionRulesOwner *)g_session)->m_rules->IsNetworkReplay() : false;
    CVec4 dir;
    dir.v = _mm_sub_ps(a->model->row[3].v, b->model->row[3].v);
    SlotNormalise(&dir);
    float heat, fA, fB;
    int cval;
    CgsID owner;
    CCarView *carA = (CCarView *)a->obj;
    CCarDef *def = carA->m_def;
    CCarDamageView *dmgA = carA->m_damage;
    if (a->type == 4) {
        owner = g_trafficCarIds[*((unsigned char *)carA + 0x242A)];
        cval = *(int *)((char *)carA + 0x2420);
        if (CrashKindIsLow((const unsigned char *)b))
            CarHit112170(carA, replay, dmgA, (char *)b->obj);
        else
            CarHit112170(carA, replay, dmgA, 0);
    } else {
        owner = *(CgsID *)(*(char **)((char *)carA + 0x13F4) + 0x1970);
        cval = 1;
    }
    if (scoreHeat)
        heat = *(float *)((char *)dmgA + 0x370);
    SpawnDebrisPiece(dmgA, cval, (char *)dmgA + 0x300, carA, def, owner, a->type, 0, &point, &dir, depth, 0);
    if (scoreHeat) {
        fA = *(float *)((char *)dmgA + 0x370) - heat;
        if (fA < 0.0f)
            fA = 0.0f;
    }
    CCarView *carB = (CCarView *)b->obj;
    CCarDamageView *dmgB = carB->m_damage;
    def = carB->m_def;
    if (b->type == 4) {
        owner = g_trafficCarIds[*((unsigned char *)carB + 0x242A)];
        cval = *(int *)((char *)carB + 0x2420);
        if (CrashKindIsLow((const unsigned char *)a))
            CarHit112170(carB, replay, dmgB, (char *)a->obj);
        else
            CarHit112170(carB, replay, dmgB, 0);
    } else {
        owner = *(CgsID *)(*(char **)((char *)carB + 0x13F4) + 0x1970);
        cval = 1;
    }
    if (scoreHeat)
        heat = *(float *)((char *)dmgB + 0x370);
    SpawnDebrisPiece(dmgB, cval, (char *)dmgB + 0x300, carB, def, owner, b->type, 0, &point, &-dir, depth, 0);
    if (scoreHeat) {
        fB = *(float *)((char *)dmgB + 0x370) - heat;
        if (fB < 0.0f)
            fB = 0.0f;
        // esc634: BEHAVIOUR FIX: the breaker call is inside this if (game 0x112111 `je 0x112150` skips
        // the call at 0x11214b); ours called it on every hit with fA/fB uninitialised outside a replay.
        g_breakerState.Func_17DD20((char *)carA, fA, fB, (char *)carB);
    }
    Func_10E690((CRandom *)g_64ACE8, (SCrashHit *)this);
}
#pragma inline_depth()

// ---- 0x110AF0: the entity bank's per-frame update (bank and dt on the stack, ret 8) -----------------------
// From the disassembly (0x110AF0-0x111121). Called by CB3World's update (0x1AA85A) with
// g_world+0x3C910. Refits the slot rectangles, sweeps the sorted x extents for overlapping slot pairs
// (at most 0x100 contacts at +0xE6C90), runs the cars' pre-step (vtable +0x10), the contact handlers, the
// near lists and crash-prop timers, then every pool object's update (vtable slot 0) and the debris of the
// crashed racers.
#include <stdlib.h>
#include "core/maths.h"
struct CCarDamageView;
struct CCarView;
struct CCarDef;
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);     // 0x12FA40
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b);     // 0x114610
void InitCrashSlot(CEntitySlot *slot);                                  // 0x114270

// The pool objects' per-frame update (vtable slot 0, dt on the stack) and the cars' pre-step (slot 4).
struct CBankObject
{
    virtual void Update(float dt);      // slot 0
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void PreStep();             // slot 4 (+0x10)
};

#define BK(T, off) (*(T *)(bank + (off)))
#define BANK_SLOTS (((CEntityTable *)bank)->slots)

// The team index a car's debris is tagged with, from its racer's mode (+0x1920).
static __forceinline int DebrisKind(int mode)
{
    switch (mode) {
    case 0: return 2;
    case 2: return 1;
    case 1:
    case 3: return 0;       // k3p: one arm for both (an arm each moves the caller's scratch registers on by one)
    default: return 0;
    }
}

// FUNCTION: 0x00110AF0 ?EntityBankUpdate_110AF0@@YGXPAXM@Z
// k3p 14 -> MATCH: racer, spin, kind, fx as locals (23, only registers left) and DebrisKind's cases 1 and 3 as one arm: every
// arm of a switch takes a scratch register for its result, also when two arms are merged afterwards.
// (formerly NONMATCHING, h3c 68 -> 14 with no source change:the driver no longer pins its address (a pinned function has no aligned entry) and its caller is aligned; left: the last loop, DebrisKind's mode in EDX (game EAX) and fx (+0xCC4) loaded before the switch (game after); racer, spin, kind, fx locals in that order give all the game's instructions with racer / kind in EDX / ECX for ECX / EDX (23), `int kind = 0` in the helper the right registers with the xor hoisted (18), ~60 forms. h2c 182 -> 68: `last` was VC's own strength-reduced `numActive - 1` (175), the pair test uses `short ia, ib` and slots[ia] / slots[ib] per use (157), each bit loop has its own 64-bit bit shifted at the end of the body (99), IsCar() (93), DebrisKind as the call argument (84), `s++, i++` in loop 1 (78), `if (w->isMin)` with a store per arm (68). Left: 54 of the 68 rows are one dead dword at the bottom of the game's frame (0x224 vs ours 0x220); the rest is the last loop's set-up: with the switch written inline (77) every instruction agrees and racer / kind sit in EDX / ECX where the game has ECX / EDX, as if the game used one temp more before it (tried: HasContact helper, kind / spin by reference, call helper with either order, copies of kind / spin, def / owner / pos locals, bool reads). Older: w49l 240 -> 182: (1) the sweep base is a view macro `((SSweep *)(bank + 0xE5F0))`, no cached local (a local keeps the base in ESI across the first loop and qsort: 303; the game re-forms the lea); (2) `SSweep entry = sweep[e]` dropped, the type test reads sweep[e].isMin (the copy was 5 extra insns and 2 slots: 249 -> 203); (3) the PreStep loop walks `s++` (an index loop makes VC pick the highest-offset field as the induction pointer, [esi - 0xC]; a walked struct pointer gives the game's [esi + 0xC] with esi = &slot[0]: 203 -> 182); left: the first sweep loop's induction pointer is &sweep[i].isMin (+6) in ours, the element base in the game (a walked `w++` gets the base but then CSEs `lea esi,[ebp+0xE5F0]` with the qsort argument above the loop test: 260), e / numActive / last / k / cur slots (game e 0x14, k 0x18, numActive 0x1c, last 0x20, cur 0x24; frame 0x224 vs 0x21c), the game keeps ia in EBX and ib in a slot where ours keeps a in EBX and reloads active[k]; tried: `ib, ia` declaration order (225), `last` at function scope (190); earlier w4b 315 -> 240: the sweep entry is copied (`SSweep entry = sweep[e]`), the overlap test is two nested ifs with the last x test written `a.0x84 < b.0x94` (the operand direction of the comparison changes the code, as in CarMgrCall); permuter 240 also hoisted `char t`/`racer` to function scope (not kept, no gain after the nesting); NONMATCHING score 315; esc438: the aligned-frame remark is stale, ours is frameless too (sub esp,0x21c vs the game's 0x224: one 8-byte slot short); the game re-forms `lea eax,[ebp+0xe5f0]` for each sweep loop and for qsort (ours keeps the sweep base in ESI), keeps `cur` in [esp+0x24] and loads *cur / active[k] as shorts before the movsx; tried: PIN_FUNC in driver, count reloads in the first loops, `short sa = *cur, sb = active[k]` locals (315))
// Promoted from the MVP draft (behaviour unchanged). Suspect: the ALIGN_NEED stand-in of SpawnDebrisPiece makes this an aligned provider.
void __stdcall EntityBankUpdate_110AF0(void *bankp, float dt)
{
    char *bank = (char *)bankp;
    short active[256];
    int numActive = 0;
    CEntitySlot *s = (CEntitySlot *)(bank + 0x70);
    for (int i = 0; i < BK(int, 0x1CB70); s++, i++) {
        if (s->type != 5)
            InitCrashSlot(s);
    }
    struct SSweep { int xbits; short slot; char isMin; char pad; };       // xbits = the float's bits (the sort key)
#define sweep ((SSweep *)(bank + 0xE5F0))      // w49l: a view of the bank, not a cached local (the game forms the base per use)
    for (int i = 0; i < BK(int, 0x1CB74); i++) {
        SSweep *w = &sweep[i];
        CEntitySlot *s = &BANK_SLOTS[w->slot];
        if (w->isMin)
            w->xbits = *(int *)&s->x0;
        else
            w->xbits = *(int *)&s->x1;
    }
    qsort(sweep, BK(int, 0x1CB74), 8, (int (__cdecl *)(const void *, const void *))CompareFloatsDescending);
    BK(int, 0xE9C90) = 0;
    CSlotContact *contacts = (CSlotContact *)(bank + 0xE6C90);
    for (int e = 0; e < BK(int, 0x1CB74); e++) {
        short *cur = &sweep[e].slot;
        if (sweep[e].isMin) {
            for (int k = 0; k < numActive; k++) {
                short ia = *cur, ib = active[k];
                if (BANK_SLOTS[ia].z1 > BANK_SLOTS[ib].z0 && BANK_SLOTS[ib].z1 > BANK_SLOTS[ia].z0 &&
                    CanSlotsInteract(&BANK_SLOTS[ia], &BANK_SLOTS[ib]) &&
                    BANK_SLOTS[ia].f24 > BANK_SLOTS[ib].f14 && BANK_SLOTS[ib].f24 > BANK_SLOTS[ia].f14) {
                    if (BK(int, 0xE9C90) < 0x100) {
                        contacts[BK(int, 0xE9C90)].b = &BANK_SLOTS[Max(ia, ib)];
                        contacts[BK(int, 0xE9C90)].a = &BANK_SLOTS[Min(ia, ib)];
                        BK(int, 0xE9C90)++;
                    }
                }
            }
            active[numActive] = *cur;
            numActive++;
        } else {
            int k = 0;
            for (; k < numActive; k++)
                if (active[k] == *cur)
                    break;
            for (; k < numActive - 1; k++)
                active[k] = active[k + 1];
            numActive--;
        }
    }
#undef sweep
    for (int i = 0; i < BK(int, 0x1CB70); i++) {
        CEntitySlot *s = &BANK_SLOTS[i];
        char t = s->type;
        if (s->IsCar()) {
            char *obj = (char *)s->obj;
            if ((!obj[0x20E] || t == 7) && !s->dirty)
                ((CBankObject *)obj)->PreStep();
            ((char *)s->obj)[0x211] = 0;
        }
    }
    for (int i = 0; i < BK(int, 0xE9C90); i++)
        contacts[i].Func_111CD0(bank);
    for (int i = 0; i < BK(int, 0xE6C80); i++)
        BK(char, 0x1DED3 + i * 0x4AD0) = 0;
    for (int i = 0; i < BK(int, 0xE6C84); i++)
        BK(char, 0x27473 + i * 0x1580) = 0;
    for (int i = 0; i < BK(int, 0xE6C88); i++)
        BK(char, 0x2DFF3 + i * 0x1560) = 0;
    for (int i = 0; i < BK(int, 0xE6C8C); i++)
        BK(char *, 0xE6B80 + i * 4)[0x1353] = 0;
    BuildNearLists((CProximityTable *)bank);
    Func_10D1C0((CRecordTable *)g_64ACE8, dt);
    for (int i = 0; i < BK(int, 0xE6C80); i++)
        ((CBankObject *)(bank + 0x1CB80 + i * 0x4AD0))->Update(dt);
    for (int i = 0; i < BK(int, 0xE6C84); i++)
        ((CBankObject *)(bank + 0x26120 + i * 0x1580))->Update(dt);
    for (int i = 0; i < BK(int, 0xE6C88); i++)
        ((CBankObject *)(bank + 0x2CCA0 + i * 0x1560))->Update(dt);
    for (int i = 0; i < BK(int, 0xE6C8C); i++)
        BK(CBankObject *, 0xE6B80 + i * 4)->Update(dt);
    unsigned __int64 bit = 1;
    for (int i = 0; i < 32; i++) {
        if (BK(unsigned __int64, 0xE9CA0) & bit)
            ((CBankObject *)(bank + 0xC4380 + i * 0x780))->Update(dt);
        bit <<= 1;
    }
    unsigned __int64 bitB = 1;
    for (int i = 0; i < 64; i++) {
        if (BK(unsigned __int64, 0xE9C98) & bitB)
            ((CBankObject *)(bank + 0xD3380 + i * 0x4E0))->Update(dt);
        bitB <<= 1;
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *car = (char *)((CEntitySlot *)(bank + 0x70))[i].obj;
        if (car[0x212] && *(int *)(car + 0x198) == 1 && car[0x210]) {
            char *racer = *(char **)(car + 0x13F4);
            float spin = *(float *)(car + 0x194);
            int kind = DebrisKind(*(int *)(racer + 0x1920));
            char *fx = *(char **)(car + 0xCC4);
            SpawnDebrisPiece((CCarDamageView *)fx, 0xC, fx + 0x300, (CCarView *)car, *(CCarDef **)(car + 0xCC0),
                             *(CgsID *)(racer + 0x1970), kind, 1,
                             (const CVec4 *)(car + 0x160), (const CVec4 *)(car + 0x170), spin, 0);
            (*(char **)(car + 0xCC4))[0x344] = 1;
        } else {
            (*(char **)(car + 0xCC4))[0x344] = 0;
        }
    }
}
#undef BANK_SLOTS
#undef BK

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_netStampLead8 = -1;                                // 0x003EBDC0
int g_netStampWords[28] = {                              // 0x003EBDCC
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};
float g_carCarRestitution = 0.1f;                        // 0x003EBE3C
float g_carTrafficLift = 0.1f;                           // 0x003EBE40
float g_carTrafficCrashMph = 75.0f;                      // 0x003EBE44
float g_carTrafficCrashMphRep = 20.0f;                   // 0x003EBE48
float g_carCarCrashMph = 150.0f;                         // 0x003EBE4C
float g_crashPairCrashDepth = 5000.0f;                   // 0x003EBE50
float g_crashPairCrashDepthRacer = 2500.0f;              // 0x003EBE54
float g_carCarSwipeMphBase = 30.0f;                      // 0x003EBE5C
float g_carCarRearMphBase = 20.0f;                       // 0x003EBE60
float g_carCarSwipeMphRange = 20.0f;                     // 0x003EBE64
float g_carCarRearMphRange = 50.0f;                      // 0x003EBE68
float g_carTrafficImpulseScale = 100.0f;                 // 0x003EBE6C
float g_carTrafficImpulseCap = 2000.0f;                  // 0x003EBE70
float g_carTrafficDepthScale = 0.1f;                     // 0x003EBE74
float g_crashPairTakedownGap = 1.5f;                     // 0x003EBE7C
float g_carCarLightFraction = 0.3f;                      // 0x003EBE80
float g_blastRangeB = 20.0f;                             // 0x003EBE84
float g_blastRangeA = 30.0f;                             // 0x003EBE88
float g_blastForceB = 2.0f;                              // 0x003EBE8C
float g_blastForceA = 3.0f;                              // 0x003EBE90
int g_blastDirs = 6;                                     // 0x003EBE94
float g_blastDebrisScale = 35.0f;                        // 0x003EBE98
float g_blastSpinScale = 0.35f;                          // 0x003EBE9C
float g_crashPairNormalBlend = -0.9f;                    // 0x0041A4C0
float g_carCarSwipeMph = 35.0f;                          // 0x0041A4C4
float g_carCarSwipeMphLow = 20.0f;                       // 0x0041A4C8
float g_carCarSwipeAngle = 40.0f;                        // 0x0041A4CC
float g_carCarPushScale = 20.0f;                         // 0x0041A4D0
CVehicleTuning g_vehicleTuning[6];                       // 0x00478A50
bool g_netClockFlag;                                     // 0x004A1D8C
float g_crashPairRestitution;                            // 0x004A1D98
int g_netClockTick;                                      // 0x004A1D9C
// ==== end of data ====
