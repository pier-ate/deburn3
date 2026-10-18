// Entity-table queries and crashed-car slots (config/tu_split.csv tu 375, 0x10F8D0-0x115FC0).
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

// (I^-1 (r x n)) x r for one body.
static __forceinline CVec4 ImpactAngular(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 rxn = Vec4Cross(r, n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(b->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(b->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(b->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    return Vec4Cross(w, r);
}

// FUNCTION: 0x0010f8d0 Func_10F8D0 (NONMATCHING convention (ECX/EAX + 6 stack, ret 0x18) and the two-body formula match 0x106720's shape; the schedule differs: the game keeps n in xmm1 throughout, loads every pointer through EDX (ours uses ESI, frame 0x2c vs 0x20) and shares one shuffled-n between both cross products; tried: n copy local, both crosses first, helper args inline)
// Two-body version of 0x106720: the impulse along n between bodies a (ECX) and b (EAX) at the contact
// points pa/pb for the closing velocity vel. Writes n * -|j| to out and returns j.
float __stdcall Func_10F8D0(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out)
{
    CONV_STACK(n);
    float vn = n->Dot(*vel);
    CVec4 ra = Vec4Sub(*pa, a->m_matrix->row[3]);
    CVec4 rb = Vec4Sub(*pb, b->m_matrix->row[3]);
    CVec4 ca = ImpactAngular(a, ra, *n);
    CVec4 cb = ImpactAngular(b, rb, *n);
    CVec4 sum = Vec4Add(ca, cb);
    float denom = 1.0f / b->m_mass + 1.0f / a->m_mass + sum.Dot(*n);
    float num = (e + 1.0f) * vn;
    float j = (0.0f - num) / denom;
    float mag = -Abs(j);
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
};

// FUNCTION: 0x0010fce0 (NONMATCHING same ops, frame (0x3c, EBP, no and esp with ALIGN_PROVIDER in the driver), clamps, compares and tail; the temp/local stack slots and XMM roles differ: the game puts d1.x in XMM2/d1.y in XMM1, d2 in XMM5/XMM3 and uses [ebp-0x38] as the CVec2 return temp with d1 at -0x30, ours puts d1 at -0x18 and loads x into XMM1; tried: dot operand order, compare direction (fixed), CVec2 operator forms; permuter candidate)
// Closest points between segments P-Q and R-S in 2D (clamped projections of each end onto the other
// segment). Returns the distance; outA/outB get the two points, tA/tB their parameters along each segment
// (0 and 1 for end points). Parallel-looking pairs (|d1.d2| <= 1.5e-5) return 1000.
// Registers: R in ECX, S in EDX, outB in ESI, outA in EDI; P, Q, tA, tB on the stack (caller-pop).
float SegmentSegmentDistance(const CVec2 *p, const CVec2 *q, float *tA, float *tB,
                             const CVec2 *r, const CVec2 *s, CVec2 *outA, CVec2 *outB)
{
    CVec2 d1 = *q - *p;
    CVec2 d2 = *s - *r;
    if (1.52587890625e-05f >= Abs(d2.y * d1.y + d1.x * d2.x))
        return 1000.0f;
    float len1 = d1.y * d1.y + d1.x * d1.x;
    CVec2 w = *r - *p;
    float nR = w.y * d1.y + w.x * d1.x;
    CVec2 w2 = *s - *p;
    float inv1 = 1.0f / len1;
    float sR = ClampF(inv1 * nR, 0.0f, 1.0f);
    float sS = ClampF(inv1 * (w2.y * d1.y + w2.x * d1.x), 0.0f, 1.0f);
    CVec2 a1 = d1 * sR + *p;
    CVec2 a2 = d1 * sS + *p;
    CVec2 e1 = *r - a1;
    *outA = a1;
    *outB = *r;
    *tA = sR;
    *tB = 0.0f;
    float best = e1.y * e1.y + e1.x * e1.x;
    CVec2 e2 = *s - a2;
    float sq2 = e2.y * e2.y + e2.x * e2.x;
    if (best > sq2) {
        *outA = a2;
        *outB = *s;
        *tA = sS;
        *tB = 1.0f;
        best = sq2;
    }
    float len2 = d2.y * d2.y + d2.x * d2.x;
    CVec2 w3 = *p - *r;
    float nP = w3.y * d2.y + w3.x * d2.x;
    CVec2 w4 = *q - *r;
    float inv2 = 1.0f / len2;
    float tP = ClampF(inv2 * nP, 0.0f, 1.0f);
    float tQ = ClampF(inv2 * (w4.y * d2.y + w4.x * d2.x), 0.0f, 1.0f);
    CVec2 b1 = *r + d2 * tP;
    CVec2 b2 = *r + d2 * tQ;
    CVec2 e3 = *p - b1;
    float sq3 = e3.y * e3.y + e3.x * e3.x;
    if (best > sq3) {
        *outA = *p;
        *outB = b1;
        *tA = 0.0f;
        *tB = tP;
        best = sq3;
    }
    CVec2 e4 = *q - b2;
    float sq4 = e4.y * e4.y + e4.x * e4.x;
    if (best > sq4) {
        *outA = *q;
        *outB = b2;
        *tA = 1.0f;
        *tB = tQ;
        best = sq4;
    }
    return Sqrt(best);
}

// FUNCTION: 0x00110280
// Resets every car, rumble and tuning record of the bank (the argument is the bank, ret 4).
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
        CVehicle *v = (CVehicle *)&bank->m_extra[i];
        Func_122500(v);
        ((char *)v)[0x215] = 4;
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
    int *cull = &g_cullTotals[1][0];
    CVehicleTuning *tuning = g_vehicleTuning;
    for (int n = 6; n; n--) {
        tuning->SetDefaults();
        cull[-6] = 0;
        cull[0] = 0;
        tuning++;
        cull++;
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
extern int *g_netPlayers[];                     // 0x00572988 (g_netSession.m_players)
extern unsigned char g_cueRows;                 // 0x00737686
extern unsigned char **g_cueCounts;             // 0x00737688
extern SCueRec ***g_cueRecs;                    // 0x0073768C
extern char *g_cueMatrices;                     // 0x00737678 (0x40 bytes per matrix)
struct CStreamIndexView { char pad00[0x3C]; char *m_vectors; };    // +0x3C (0x70 bytes per vector)
struct CSlot5 { char type, dirty, index, pad03; const void *model, *vec; void *obj; char pad10[0x20]; };
#define NetStamp(i) ((&g_netStampLead8)[i])     // the stamp words from 0x003EBDC0
bool Func_122710(CVehicle *car);                // 0x00122710 (car=ESI; src/traffic/C_vt_003B1188.cpp)
extern CRaceState g_raceState;

static __forceinline void Clear6(int *p)
{
    p[0] = 0; p[1] = 0; p[2] = 0; p[3] = 0; p[4] = 0; p[5] = 0;
}

// FUNCTION: 0x00110420 ResetEntityTable (NONMATCHING register allocation of the prologue: the game holds -1 in EAX and 0 in EDX across the 28 net-stamp tests and the 0..5 zero loops use ESI/EDI copies of the pointer (inlined 6-dword clear), ours holds -1 in ESI and 0 in EAX and keeps the loop pointer in ECX; convention (EBX table, and esp,-16 via a dead CVec4) and body shape are otherwise alike; tried: stack-param/ALIGN_PROVIDER, dead CVec4 local, Clear6 forceinline, do-while loops)
// Resets the whole entity table of the world (the argument is the table, in EBX): clears the net stamps,
// the car records and the slot pools, binds every racer's slot and adds the crash-cue slots of the
// sections around the local player.
void ResetEntityTable(CVehicleBank *bank)
{
    char *b = (char *)bank;
    CVec4 align;                        // dead: the game realigns this frame (and esp,-16)
    (void)align;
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
    *(int *)(b + 0xE9CA8) = -1;
    *(int *)(b + 0x1CB70) = 0;
    *(int *)(b + 0x1CB74) = 0;
    *(int *)(b + 0xE9C90) = 0;
    *(int *)(b + 0xE6C80) = 0;
    *(int *)(b + 0xE6C84) = 0;
    *(int *)(b + 0xE6C88) = 0;
    *(int *)(b + 0xE6C8C) = 0;
    memset(b + 0x70, 0, 0x3960 * 4);
    memset(b + 0xE5F0, 0, 0x3960 * 4);
    memset(b + 0xE6C90, 0, 0xC00 * 4);
    for (int i = 0; i < 0x40; i++) {
        char *e = b + 0x33780 + i * 0x2430;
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
    memset(b + 0xE6B80, 0, 0x40 * 4);
    *(int *)(b + 0xE9C98) = 0;
    *(int *)(b + 0xE9C9C) = 0;
    *(int *)(b + 0xE9CA0) = 0;
    *(int *)(b + 0xE9CA4) = 0;
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)(b + 0xC4380 + i * 0x780));
    for (int i = 0; i < 0x40; i++)
        Func_1068A0((CRumbleSlotB *)(b + 0xD3380 + i * 0x4E0));
    for (int i = 0; i < 6; i++) {
        b[0x60 + i] = 0;
        *(int *)(b + i * 0x10) = 0;
        *(short *)(b + i * 0x10 + 4) = 0;
    }
    CEntityTable *table = (CEntityTable *)bank;
    int numLocal = g_raceState.numLocal;
    *(int *)(b + 0xE6C80) = numLocal;
    char *car = b + 0x1CB80;
    for (int i = 0; i < numLocal; i++) {
        table->InitRacerSlot(&g_raceState.racerPool[i], i);
        *(char **)((char *)&g_raceState.racerPool[i] + 0x2440) = car;
        (*(int *)(b + 0x1CB70))++;
        car += 0x4AD0;
        numLocal = *(int *)(b + 0xE6C80);
    }
    int numRemote = g_raceState.numRemote;
    *(int *)(b + 0xE6C84) = numRemote;
    car = b + 0x26120;
    for (int i = 0; i < numRemote; i++) {
        table->InitRacerSlot((CRacer *)&g_raceState.aiDrivers[i], i);
        *(char **)((char *)&g_raceState.aiDrivers[i] + 0x2440) = car;
        (*(int *)(b + 0x1CB70))++;
        car += 0x1580;
        numRemote = *(int *)(b + 0xE6C84);
    }
    int numNet = *(int *)((char *)&g_raceState + 0x44);
    *(int *)(b + 0xE6C88) = numNet;
    car = b + 0x2CCA0;
    for (int i = 0; i < numNet; i++) {
        char *netCar = (char *)&g_raceState.aiDrivers[5] + i * 0x1AB0;
        table->InitRacerSlot((CRacer *)netCar, i);
        g_netPlayers[(signed char)netCar[0x19BC]][0x6F4 / 4] = (int)car;
        (*(int *)(b + 0x1CB70))++;
        car += 0x1560;
        numNet = *(int *)(b + 0xE6C88);
    }
    if (!((CSessionView *)g_session)->m_peer->Active()) {
        CPeerView *peer = g_session ? ((CSessionView *)g_session)->m_peer : 0;
        int start, n;
        if (peer && (peer->Mode() == 6 || peer->SubMode() == 3 || peer->SubMode() == 4
                     || peer->SubMode() == 5)) {
            CLocalSlot *local = g_localCountA <= 0 ? 0 : &g_localSlotA;
            int id = ((char *)local)[0x216];
            CWorldStream *stream = &g_worldStreams[0];
            SStreamBlock *blk = id >= 0 ? stream->ReadyB(id) : 0;
            n = 19;
            if (blk && blk->section > 0)
                start = blk->section - 1;
            else
                start = g_streamIndex->m_numSections - 1;
        } else {
            n = g_streamIndex->m_numSections;
            start = 0;
        }
        for (; n > 0; n--) {
            for (int i = 0; i < g_cueRows; i++) {
                for (int j = 0; j < g_cueCounts[start][i]; j++) {
                    SCueRec *rec = &g_cueRecs[start][i][j];
                    CSlot5 *slot = (CSlot5 *)&table->slots[*(int *)(b + 0x1CB70)];
                    slot->obj = rec;
                    slot->type = 5;
                    slot->model = g_cueMatrices + (rec->m_id << 6);
                    slot->dirty = 0;
                    slot->vec = ((CStreamIndexView *)g_streamIndex)->m_vectors + rec->m_vec * 0x70;
                    slot->index = 0;
                    InitCrashSlot((CEntitySlot *)slot);
                    (*(int *)(b + 0x1CB70))++;
                }
            }
            start = (start + 1) % g_streamIndex->m_numSections;
        }
    }
    for (int i = 0; i < *(int *)(b + 0x1CB70); i++)
        LinkSlot(table, i);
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
// The cue table 0x737680 as one object: the count, then the handles from +0x10 (surfaces.h declares them separately).
struct SCueTable { int count; char pad04[12]; unsigned cues[16]; };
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

// FUNCTION: 0x00111850 RetireFinishedSlots (NONMATCHING only the two spill slots are swapped: the game keeps i at [esp+0x10] and the strided slot pointer at [esp+0x14], ours the reverse; every instruction otherwise identical; tried: do-while, for, slot pointer declared outside/walking, pointer-walk loop; esc50_slots: instruction stream, reference counts and first references are identical in both, so the swap comes from the spill colouring of the webs; esc83: no `s` variable at all (`#define s (&t->slots[i])`): far worse (49 operand, 15 moved), so the strided pointer is a named variable; sv47_04: pointer-walk while loops 36, unsigned i / s outside / int n=slotCount 8, all arm locals hoisted to function scope in 5 orders 8, s declared inside the dirty arm 25, continue form 27, guarded do 18, i--/i++ form 38, separate tail pointer 33, permuter 1740 variants 8; best score 8)
// Retires every slot flagged dirty: releases its object, removes it from the tracking lists, unlinks it
// and moves the last slot down over it (table=ESI).
void RetireFinishedSlots(CRetireView *t)
{
    for (int i = 0; i < t->slotCount;) {
        SRetSlot *s = &t->slots[i];
        if (s->dirty == 1) {
            t->slotCount--;
            if (s->type == 4) {
                if (g_fe_5A3759)
                    g_trafficDrivers[*((unsigned char *)s->obj + 0x2429)].m_16c = 0;
                ((CCarObject *)s->obj)->Reset();
                int n;
                for (n = 0; n < t->objectCount; n++) {
                    if (t->objects[n] == (CCarObject *)s->obj)
                        break;
                }
                int last = t->objectCount - 1;
                t->objectCount = last;
                t->objects[n] = t->objects[last];
            } else if (s->type == 6) {
                CCrashObj *o = (CCrashObj *)s->obj;
                SCueTable *ct = (SCueTable *)&g_crashCueCount;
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
                SRetSlot *last = &t->slots[t->slotCount];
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
void LinkSlot(CEntityTable *table, int index)
{
    CAxisTableView *t = (CAxisTableView *)table;
    float xLo = table->slots[index].x0, xHi = table->slots[index].x1;
    SAxisEnd *e = &t->axis[0][t->linkCount];
    e->id = (unsigned short)index;
    e->value = xLo;
    e->isMin = 1;
    e = &t->axis[0][t->linkCount + 1];
    e->id = (unsigned short)index;
    e->value = xHi;
    e->isMin = 0;
    float yLo = table->slots[index].f14, yHi = table->slots[index].f24;
    e = &t->axis[1][t->linkCount];
    e->id = (unsigned short)index;
    e->value = yLo;
    e->isMin = 1;
    e = &t->axis[1][t->linkCount + 1];
    e->id = (unsigned short)index;
    e->value = yHi;
    e->isMin = 0;
    float zLo = table->slots[index].z0, zHi = table->slots[index].z1;
    e = &t->axis[2][t->linkCount];
    e->id = (unsigned short)index;
    e->value = zLo;
    e->isMin = 1;
    e = &t->axis[2][t->linkCount + 1];
    e->id = (unsigned short)index;
    e->value = zHi;
    e->isMin = 0;
    t->linkCount += 2;
}

// FUNCTION: 0x00111bd0 (NONMATCHING index lands in ESI and the scan counter in EDI, the game has them swapped and keeps a second spilled strided pointer [esp+0xc]; the rest of the body is identical; tried: nested g[3][0x990], flat base index, flat second phase, pointer walk, separate walk pointer, short index copy). Disabled outside B3_MVP so RestartDriver's harness stand-in (EDX=table, EDI=index) keeps matching; the MVP link compiles it (round 46: it was a trap hit in the race).
#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)   // round 46 draft; esc65: final link too. esc76: promotion tried and reverted: with this body compiled, RestartDriver 0x111680 MATCH -> differs because UnlinkSlot's entry registers follow its own allocation (R3c): ours holds index in ESI (base counter EDI), so RestartDriver passes index in ESI and keeps table in EDI; the game's body holds a second scan pointer spilled at [esp+0xc] (two induction pointers, ebx and the spill), which takes the extra register and puts index in EDI. Fix the body's scan pointers first; tried in esc76: a separate `for (SLinkEntry *p = &t->link[base]; ...)` first scan (same code).
// Removes the two link entries of slot 'index' from each group, then renames the last slot's entries to 'index'.
void UnlinkSlot(CEntityTable *table, int index)
{
    CLinkTableView *t = (CLinkTableView *)table;
    for (int base = 0; base < 3 * 0x990; base += 0x990) {
        int k = 0;
        while (t->link[base + k].id != index)
            k++;
        if (t->link[base + k + 1].id != index) {
            do {
                t->link[base + k] = t->link[base + k + 1];
                k++;
            } while (t->link[base + k + 1].id != index);
        }
        for (; k < t->linkCount - 2; k++)
            t->link[base + k] = t->link[base + k + 2];
    }
    t->linkCount -= 2;
    for (int base = 0; base < 3 * 0x990; base += 0x990) {
        for (int k = 0; k < t->linkCount; k++) {
            if (t->link[base + k].id == t->slotCount)
                t->link[base + k].id = (short)index;
        }
    }
}
#endif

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
    char          m_kind;               // +0x2BA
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

// FUNCTION: 0x00111340 CarMgrFind (NONMATCHING only register allocation: the game keeps the mask halves in ESI/EDI (lo first), mgr in EBP and pushes all four callee-saved at entry; ours holds hi in EBP, mgr in EDX/stack and pushes EDI lazily (idx init from the mgr stack slot, unrolled loops, switch, slot update and call shapes all match); tried: 64-bit mask local copy (spills), lo/hi 32-bit split with a rebuilt 64-bit mask)
// Binds a free object of the table to 'car' (the first clear bit of the in-use mask), or when all 64 are taken
// takes over the one with the highest score; returns the object (0 if none), with its entity slot (kind 7) set up.
CCarView *__stdcall CarMgrFind(CCarMgr *mgr, CCarView *car, int part, int kind)
{
    CMgrView *m = (CMgrView *)mgr;
    CMgrObj *c = (CMgrObj *)car;
    CMgrObj *obj;
    if (m->used == ~0ULL) {
        float best = -1.0f;
        int idx;
        for (int i = 0; i < 64; i++) {
            if (best < m->objs[i].m_score) {
                best = m->objs[i].m_score;
                idx = i;
            }
        }
        obj = &m->objs[idx];
        switch (obj->m_kind) {
        case 0:
            ((char *)obj->m_target->partState)[obj->m_part + 0x4AC] = 4;
            break;
        case 1:
            obj->m_target->partState->state[obj->m_part] = 4;
            break;
        }
        BindMgrObj((CCarObject *)car, part, (char)kind, obj);
        if (c->m_210)
            obj->Release(c->m_218, 0);
        for (int i = 0; i < m->slotCount; i++) {
            SRetSlot *s = &m->slots[i];
            if (s->type == 7 && s->index == idx) {
                s->model = (void *)obj->m_204;
                s->vec = &obj->m_1D0;
                s->dirty = 0;
                InitCrashSlot((CEntitySlot *)s);
                return (CCarView *)obj;
            }
        }
    } else {
        unsigned __int64 bit = 1;
        int i;
        for (i = 0; i < 64; i++) {
            if ((m->used & bit) == 0)
                break;
            bit <<= 1;
        }
        if (i == 64)
            return 0;
        m->used |= bit;
        obj = &m->objs[i];
        BindMgrObj((CCarObject *)car, part, (char)kind, obj);
        if (c->m_210)
            obj->Release(c->m_218, 0);
        SRetSlot *s = &m->slots[m->slotCount];
        s->type = 7;
        s->obj = obj;
        s->model = (void *)obj->m_204;
        s->vec = &obj->m_1D0;
        s->dirty = 0;
        s->index = (unsigned char)i;
        InitCrashSlot((CEntitySlot *)s);
        LinkSlot((CEntityTable *)m, m->slotCount);
        m->slotCount++;
    }
    return (CCarView *)obj;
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

// FUNCTION: 0x00111230 (NONMATCHING only scheduling: the game pushes the NormaliseLook arg after the third movaps store of m_70, ours before the first; everything else identical; tried: CONV_STACK on both args (needed), local CMatrix assignment, s->obj reload after the call, store orders of model/hull/dirty/index, named look pointer; sv45_10: chained `m_70 = *m_matrix = **pose` 50, src pointer 50, CMatrix copy-ctor 53, look pointer before copy 13, block-scoped pose ties 2 lines, reload m_70 from *m_matrix 49; sv82_01: four __m128 row locals 29, `NormaliseLook(&(m_70 = pose))` 8, `(char *)obj + 0x70` arg 8, NormaliseLook stand-in as an asm-style leaf reading *m 8; suspect: pure scheduler choice, maybe the CMatrix::operator= shape (matrix.h:209) or the NormaliseLook stand-in; best score 8)
// Binds the racer's pool object (kind 0: pool at +0x1CB80, 1: +0x26120, 2: +0x2CCA0) to its entity slot.
void CEntityTable::InitRacerSlot(CRacer *racer, int index)
{
    CONV_STACK(racer);
    CONV_STACK(index);
    CRacerPoseView *r = (CRacerPoseView *)racer;
    CVtCar *obj;
    switch (r->m_kind) {
    case 0:
        obj = (CVtCar *)((char *)this + 0x1CB80 + index * 0x4AD0);
        break;
    case 1:
        obj = (CVtCar *)((char *)this + 0x26120 + index * 0x1580);
        break;
    case 2:
        obj = (CVtCar *)((char *)this + 0x2CCA0 + index * 0x1560);
        break;
    }
    ((CPlayerCar *)obj)->SetInput((CPlayerInput *)racer);
    CEntitySlot *s = &slots[r->m_slot];
    switch (r->m_kind) {
    case 0:
        s->type = 2;
        break;
    case 1:
        s->type = 0;
        break;
    case 2:
        s->type = 1;
        break;
    }
    s->obj = (CCarObject *)obj;
    CMatrix pose;
    pose = **r->m_pose;
    *obj->m_matrix = pose;
    obj->m_70 = pose;
    NormaliseLook(&obj->m_70);
    ((CPlayerCar *)obj)->Func_11F890(0, 0);
    s->model = ((CVtCar *)s->obj)->m_matrix;
    *(char **)((char *)s + 8) = (char *)s->obj + 0x1D0;
    s->dirty = 0;
    ((char *)s)[2] = (char)index;
    InitCrashSlot(s);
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

// FUNCTION: 0x00111750 (NONMATCHING body shape and the 114910 call identical but LTCG passes mgr on the stack here (ret 0xc, mgr reloaded into EBP) while the game has mgr=ESI direct (ret 8); the loop count/row land in ESI instead of EDI; tried: CanCollide call (convention right, but not inlined), CanCollide marked inline, explicit g_collideTable[Category][Category], row/col locals, non-constant mgr in the driver)
CSlotCar *__stdcall Func_111750(CRacer *racer, CCarMgr *mgr, CRacer *other, int zero)
{
    CEntityTable *table = (CEntityTable *)mgr;
    CSlotRacer *r = (CSlotRacer *)racer;
    CEntitySlot *found = 0;
    if (r->m_218 == -1)
        r->m_218 = 0;
    CEntitySlot *otherSlot = ((CSlotRacer *)other)->m_slot;
    for (int i = 0; i < table->Count(); i++) {
        if (table->slots[i].IsPlainCar() && (void *)table->slots[i].obj == (void *)racer) {
            found = &table->slots[i];
            break;
        }
    }
    if (!otherSlot->CanCollide(found))
        return 0;
    table->Func_114910(otherSlot, g_raceState.racerPool[0].progress.slot, r->m_218, 0, 1, 1);
    char *obj = (char *)otherSlot->obj;
    if ((char)zero) {
        int n = *(int *)((char *)table + 0xE6C8C);
        int idx = *(int *)(obj + 0x2424) ? n - 2 : n - 1;
        g_slotPairs[idx].m_6 = 0;
        CPairFlowCar *c = (CPairFlowCar *)g_flowCars[idx];
        if (!c->m_2428) {
            c->m_116B = 1;
            g_slotPairs[idx].m_5 = 0;
            g_slotPairs[idx].m_racer = racer;
        }
    }
    return (CSlotCar *)obj;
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

// 0x0010ABC0 GenerateContacts (vehicle_004.cpp; pair in EAX): its parameter type is named CCollisionPair there, which is
// the slot pair here, so it is reached through the linker alias below.
bool GenerateContactsFor(CHullPairBlock *block);
#pragma comment(linker, "/alternatename:?GenerateContactsFor@@YA_NPAUCHullPairBlock@@@Z=?GenerateContacts@@YA_NPAUCCollisionPair@@@Z")
// 0x0010A490 (carB=EDI, carA=ESI, five stack arguments, ret 0x14): the impulse response; returns the strength and
// writes the force to apply to the first car.
float __stdcall Func_10A490(CHitCar *carB, CHitCar *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force);
extern int g_netClockTick;              // 0x004A1D9C

// FUNCTION: 0x001135e0 HandleCarContact (NONMATCHING pushes of EDI/ESI are placed at entry here vs after the first matrix copies in the game (lazy saves), the game reads the VelocityAt result straight through EAX (movaps xmm1,[eax]) before the scale load while ours reloads it from the slot, and the game moves slotB->obj into EDI (mov edi,ecx) before the 0x10A490 call; the frame size, block layout, matrix copies, hull switch, contact call and force branch match; tried: scope-shared v/force slots, one shared force/velocity local, intrinsic vs Vec4Sub drift, assign-form VelocityAt)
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
    res->hit = GenerateContactsFor(&c);
    if (!res->hit)
        return;
    carA->m_211 = 1;
    if (carA->m_210) {
        ((CEntityTable *)world)->Func_114910(slotB, g_raceState.racerPool[0].progress.slot, carA->m_218, 1, 1, 1);
        ((CHitCar *)slotB->obj)->m_211 = 1;
        Func_113960(world, pair);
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
    CVec4 force = ((CPlayerCar *)carA)->VelocityAt(&res->point);      // the velocity first, then the force out
    CHitCar *carB = (CHitCar *)slotB->obj;
    float scale = carB->m_C4;
    CVec4 vel;
    vel.v = _mm_sub_ps(_mm_mul_ps(slotB->model->row[2].v, _mm_load1_ps(&scale)), force.v);
    float strength = Func_10A490(carB, carA, &res->point, &vel, &res->normal, g_netClockTick, &force);
    if (strength > 0.0f) {
        ((CCarEntity *)carA)->ApplyForce(force, res->point);
        res->depth = strength;
    } else {
        res->depth = 0.0f;
    }
}

// operator* is called out of line in the game.
#pragma inline_depth(0)
// FUNCTION: 0x00113890 (NONMATCHING frame and copy shape: game frame 0x84, ours 0x94; game keeps objA in a stack slot [esp+8] before the matrix call and reads it after (ours keeps it in a register); game copies tmp to prod with inline movaps rows, ours too but at other offsets; tried: hull locals before/after the matrix, hulls inline in the call, objA after the matrix, prod = tmp (operator=, 96), CMatrix prod(tmp) and copy-ctor prod = tmp (84), block-scoped tmp (84), prod from the call directly (102); suspect: a missing local/slot that holds objA across the call; best score 84)
void __stdcall HandleCrashedPair(void *world, CSlotContact *pair)
{
    CCarObject *objA = pair->a->obj;
    int hullA = *(int *)((char *)pair->a + 8);
    void *hullB = *(void **)((char *)pair->b + 8);
    {
        CMatrix tmp = pair->b->model->operator*(*(const CMatrix *)((char *)objA + 0x70));
        CMatrix prod = tmp;
        if (Func_1084E0(&prod, hullB, hullA, 0, 0, 0)) {
            char type = pair->a->type;
            if (type == 2 || type == 0 || type == 1)
                ScoreTakedownEvent(&objA->racer->progress);
            if (Func_114730(world, pair->b)) {
                if (pair->a->type < 8)
                    Func_113960(world, pair);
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

// FUNCTION: 0x00112e70 ?Func_112E70@@ (NONMATCHING draft from the disassembly (mvploop63), harness-visible since p565)
// A racer's car (slot a, kinds 0/1/2/4) against a traffic car (slot b, kind 3). Contacts from the hull pair as for
// HandleCarContact; a crash is allowed when g_collideTable says so and the traffic car is not flagged (+0x174 & 8).
// A car not already crashed (+0x210) is first tested in 2D: the segment along its length against the traffic car's
// (SegmentSegmentDistance); if they overlap the contact normal is that separation, and a hit slower than
// car+0x1534 x 75 mph is a bounce (positional push-out at +0x130, a capped impulse, rules slot 21); otherwise the
// crash path: start the car's crash (0x10DCA0 for a racer, 0x10E580 for another car), log the pair (0x114910),
// mark the traffic car hit and run the crashed-pair response 0x113960.
void __stdcall Func_112E70(void *world, CSlotContact *pair)
{
    CTrafficHitRules *rules = *(CTrafficHitRules **)((char *)g_session + 0x1B8);
    CEntitySlot *slotA = pair->a;
    char *car = (char *)slotA->obj;
    CEntitySlot *slotB = pair->b;
    char *objB = (char *)slotB->obj;
    bool plain = false;
    char ta = slotA->type;
    if ((ta == 2 || ta == 0 || ta == 1) && (TrafAt<unsigned char>(car, 0x1353) & 2))
        return;
    if (!TrafAt<char>(car, 0x210)) {
        plain = true;
        if (Abs(slotA->model->row[3].y - slotB->model->row[3].y) > 2.0f)
            return;
    }
    CHitResult *res = (CHitResult *)pair;
    res->depth = 0.0f;
    CHullPairBlock c;
    c.hullA = (CDebugShape *)(car + 0x220);
    c.matrixA = *TrafAt<CMatrix *>(car, 0x204);
    c.prevMatrixA = TrafAt<CMatrix>(car, 0x70);
    c.matrixB = *slotB->model;
    c.prevMatrixB = *slotB->model;
    NormaliseLook(&c.prevMatrixB);
    c.hullB = pair->b->GetShape();
    c.flag = 1;
    bool canCrash = false;
    if (GenerateContactsFor(&c) && g_collideTable[slotB->Category()][slotA->Category()])
        canCrash = true;
    if (pair->b->type == 3 && (TrafAt<unsigned char>(pair->b->obj, 0x174) & 8))
        canCrash = false;
    if (plain) {
        const CMatrix *m = TrafAt<CMatrix *>(car, 0x204);
        float f = TrafAt<float>(car, 0x1E8) + TrafAt<float>(car, 0x1D0);
        CVec2 pa, pb, qa, qb, outA, outB;
        pa.x = f * m->row[2].x + m->row[3].x;
        pa.y = m->row[2].z * f + m->row[3].z;
        float g = TrafAt<float>(car, 0x1D8) - TrafAt<float>(car, 0x1D0);
        pb.x = g * m->row[2].x + m->row[3].x;
        pb.y = m->row[2].z * g + m->row[3].z;
        const CMatrix *mb = slotB->model;
        const float *box = *(const float **)((char *)slotB + 8);
        float h = box[6] + box[0];
        qa.x = h * mb->row[2].x + mb->row[3].x;
        qa.y = h * mb->row[2].z + mb->row[3].z;
        float k = box[2] - box[0];
        qb.x = k * mb->row[2].x + mb->row[3].x;
        qb.y = k * mb->row[2].z + mb->row[3].z;
        float tA, tB;
        float sep = SegmentSegmentDistance(&pa, &pb, &tA, &tB, &qa, &qb, &outA, &outB)
                  - (box[0] + TrafAt<float>(car, 0x1D0));
        if (sep > 0.0f)
            return;
        float nx = outA.x - outB.x;
        float nz = outA.y - outB.y;
        float inv = 1.0f / Sqrt(nz * nz + nx * nx);
        nx *= inv;
        nz *= inv;
        CVec4 n;
        n.x = nx;
        n.y = 0.0f;
        n.z = nz;
        n.w = 0.0f;
        res->hit = true;
        res->normal = n;
        if (canCrash && !(TrafAt<unsigned char>(car, 0x1353) & 0x10) && 0.0f > TrafAt<float>(car, 0x152C)) {
            CVec4 vA = TrafAt<CMatrix *>(car, 0x204)->row[2] * TrafAt<float>(car, 0xBC);
            CVec4 vB = TrafAt<CVec4>(objB, 0x90) * TrafAt<float>(objB, 0xC4);
            CVec4 rel(_mm_sub_ps(vB.v, vA.v));
            float mph = Abs(rel.Dot(res->normal) * 2.2369363f);
            res->depth = TrafAt<float>(car, 0x1F0) * 2.0f * mph * g_carTrafficDepthScale * 0.5f;
            float speed, limit;
            if (g_game.IsShowingReplay()) {
                speed = rel.Length() * 2.2369363f;
                limit = TrafAt<float>(car, 0x1534) * g_carTrafficCrashMphRep;
            } else {
                limit = TrafAt<float>(car, 0x1534) * g_carTrafficCrashMph;
                speed = mph;
            }
            if (speed > limit)
                plain = false;
        }
        if (!TrafAt<char>(car, 0x212) || TrafAt<char>(car, 0x215) == 3) {
            if (plain) {
                sep = 0.0f - sep;
                TrafAt<CVec4>(car, 0x130).v = _mm_add_ps(TrafAt<CVec4>(car, 0x130).v, _mm_mul_ps(n.v, _mm_set1_ps(sep)));
                CVec4 pos;
                pos.x = outA.x - TrafAt<float>(car, 0x1D0) * nx;
                pos.y = TrafAt<CMatrix *>(car, 0x204)->row[3].y + g_carTrafficLift;
                pos.z = outA.y - TrafAt<float>(car, 0x1D0) * nz;
                pos.w = 0.0f;
                float mass = TrafAt<float>(car, 0x1F0);
                if (mass > g_carTrafficImpulseCap)
                    mass = g_carTrafficImpulseCap;
                n *= mass * g_carTrafficImpulseScale;
                ((CCarEntity *)car)->ApplyImpulseCapped(n, pos);
                rules->CarHitTraffic(car, objB);
                res->point = pos;
                return;
            }
            if (!canCrash)
                return;
        }
    } else if (!canCrash) {
        return;
    }
    // Crash path.
    res->hit = true;
    TrafAt<char>(car, 0x211) = 1;
    int playerSlot = g_raceState.racerPool[0].progress.slot;
    char t = pair->a->type;
    if (t == 2 || t == 0 || t == 1) {
        struct { char kind; char one; char pad[6]; void *other; int zero; } info;
        info.kind = 0;
        info.one = 1;
        info.other = objB;
        info.zero = 0;
        Func_10DCA0(g_64ACE8, (CSlotCar *)car, *(signed char *)(TrafAt<char *>(car, 0x13F4) + 0x19BC),
                    (int)pair, (int)&info);
    } else {
        Func_10E580(TrafAt<signed char>(car, 0x218), (ICrashSlotOwner *)car, (CRecordTable *)g_64ACE8);
    }
    ((CEntityTable *)world)->Func_114910(slotB, playerSlot, TrafAt<signed char>(car, 0x218), 1, 1, 1);
    TrafAt<char>(slotB->obj, 0x211) = 1;
    Func_113960(world, pair);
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
extern float g_carCarSwipeSpeedGap;     // 0x00754B88 function-local static (17.8816 m/s = 40 mph, guard bit 1)
extern unsigned int g_carCarSwipeGuard; // 0x00754B8C

// Where `p` lies along the car's length, 0 (rear, +0x1E8) to 1 (front, +0x1D8).
static inline float CarLengthParam(char *car, const CVec4 &p)
{
    const CMatrix *m = TrafAt<CMatrix *>(car, 0x204);
    CVec4 start(_mm_add_ps(m->row[3].v, _mm_mul_ps(m->row[2].v, _mm_set1_ps(TrafAt<float>(car, 0x1E8)))));
    CVec4 dir(_mm_mul_ps(m->row[2].v, _mm_set1_ps(TrafAt<float>(car, 0x1D8) - TrafAt<float>(car, 0x1E8))));
    CVec4 d(_mm_sub_ps(p.v, start.v));
    float t = d.Dot(dir) / dir.Dot(dir);
    if (t < 0.0f)
        t = 0.0f;
    if (t > 1.0f)
        t = 1.0f;
    return t;
}

// Tells the mode of a contact by `x` on `y` and, if it takes it, marks the side each car was hit on.
static bool CarContactTell(CTrafficHitRules *rules, CSlotContact *pair, int kind, char *x, char *y, char *carA,
                           float s, float side, bool light, char hitKind)
{
    if (!rules->CarContact(kind, x, y, s))
        return false;
    pair->pad2D[0] = hitKind;
    bool v = (x == carA) ? (0.0f > side) : (side > 0.0f);
    TrafAt<bool>(y, 0x153C) = v;
    if (light)
        TrafAt<bool>(x, 0x153C) = v != true;
    return true;
}

// FUNCTION: 0x001121f0 ?Func_1121F0@@YGXPAUCSlotContact@@@Z (NONMATCHING MVP draft from the disassembly (mvploop66); not tried for a match)
// Plain car-vs-car contact (neither car crashed). Hull pair contacts (SetupPair); the cars are pushed apart in
// the ground plane by mass; the two-body impulse (0x10F8D0) and a side push scaled by each car's spin (+0x1408)
// are applied. Above 150 mph closing speed the collide table may start a crash of either car (0x10DCA0; the
// second car gets the reversed contact). Then the contact is classified for the mode (slot 25): nose on tail is
// a rear shunt (4 light / 6 hard, the hard one with a sound cue), otherwise a side swipe (3 light / 5 hard)
// when fast enough for the heading difference; the attacker is the car behind unless the other is 40 mph faster.
void __stdcall Func_1121F0(CSlotContact *pair)
{
    char *carB = (char *)pair->b->obj;
    char *carA = (char *)pair->a->obj;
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
        float r = TrafAt<float>(carA, 0x1F0) / (TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0));
        dA.y = 0.0f;
        dB.y = 0.0f;
        CVec4 d(_mm_sub_ps(dA.v, dB.v));
        if (TrafAt<char>(carB, 0x212)) {
            TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, d.v);
        } else {
            CVec4 dPartB;
            if (TrafAt<char>(carA, 0x212)) {
                dPartB = -d;
            } else {
                TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, _mm_mul_ps(d.v, _mm_set1_ps(1.0f - r)));
                dPartB.v = _mm_mul_ps(d.v, _mm_set1_ps(0.0f - r));
            }
            TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, dPartB.v);
        }
    }
    pair->point = work.contactPoint;
    pair->point.y = TrafAt<CMatrix *>(carA, 0x204)->row[3].y * 2.0f * 0.5f + g_carTrafficLift;
    pair->normal = work.contactNormal;
    pair->normal.y = 0.0f;
    TrafAt<CVec4>(carA, 0x150) = pair->point;
    TrafAt<CVec4>(carB, 0x150) = pair->point;
    float tA = CarLengthParam(carA, pair->point);
    float tB = CarLengthParam(carB, pair->point);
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
        TrafAt<CVec4>(carB, 0x110).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x110).v, imp.v);
        float spinB = Abs(TrafAt<float>(carB, 0x1408));
        float mB = TrafAt<float>(carB, 0x1F0);
        if (mB > g_carTrafficImpulseCap)
            mB = g_carTrafficImpulseCap;
        CVec4 push(_mm_mul_ps(_mm_mul_ps(_mm_mul_ps(pair->normal.v, _mm_set1_ps(mB)), _mm_set1_ps(0.0f - g_carCarPushScale)),
                              _mm_set1_ps(spinB + 1.0f)));
        TrafAt<CVec4>(carA, 0xF0).v = _mm_add_ps(TrafAt<CVec4>(carA, 0xF0).v, push.v);
        ((CCarEntity *)carA)->ApplyImpulseCapped(push, pair->point);
        float spinA = Abs(TrafAt<float>(carA, 0x1408));
        float mA = TrafAt<float>(carA, 0x1F0);
        if (mA > g_carTrafficImpulseCap)
            mA = g_carTrafficImpulseCap;
        push.v = _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(pair->normal.v, _mm_set1_ps(mA)), _mm_set1_ps(g_carCarPushScale)),
                            _mm_set1_ps(spinA + 1.0f));
        TrafAt<CVec4>(carB, 0xF0).v = _mm_add_ps(TrafAt<CVec4>(carB, 0xF0).v, push.v);
        ((CCarEntity *)carB)->ApplyImpulseCapped(push, pair->point);
    }
    pair->depth = (TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0)) * mph * g_carTrafficDepthScale * 0.5f;
    if (mph <= g_carCarCrashMph) {
        rules->CarContact(1, carA, carB, 1.0f);
    } else {
        int slot;
        if (g_collideTable[pair->a->Category()][pair->b->Category()]) {
            Func_10DCA0(g_64ACE8, (CSlotCar *)carA, *(signed char *)(TrafAt<char *>(carA, 0x13F4) + 0x19BC), (int)pair, 0);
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
            rev.depth = j > 0.0f ? j : 0.0f;
            Func_10DCA0(g_64ACE8, (CSlotCar *)carB, slot, (int)&rev, 0);
        }
    }
    const CMatrix *mxA = TrafAt<CMatrix *>(carA, 0x204);
    const CMatrix *mxB = TrafAt<CMatrix *>(carB, 0x204);
    CVec4 off(_mm_sub_ps(mxB->row[3].v, mxA->row[3].v));
    float side = mxB->row[0].Dot(off);
    float spdA = TrafAt<float>(carA, 0xBC);
    float spdB = TrafAt<float>(carB, 0xBC);
    const float eps = 1.5258789e-05f;
    bool aOnB = Abs(1.0f - tA) <= eps && Abs(0.0f - tB) <= eps;
    bool bOnA = !aOnB && Abs(1.0f - tB) <= eps && Abs(0.0f - tA) <= eps;
    if (aOnB || bOnA) {
        // Rear shunt: one car's nose on the other's tail.
        if (mph <= g_carCarRearMphBase)
            return;
        if (aOnB ? spdA <= spdB : spdB <= spdA)
            return;
        char *x = aOnB ? carA : carB;
        char *y = aOnB ? carB : carA;
        float s = (mph - g_carCarRearMphBase) / g_carCarRearMphRange;
        bool light = false;
        if (s > 1.0f)
            s = 1.0f;
        if (s <= g_carCarLightFraction) {
            light = true;
            if (s > 0.0f)
                s /= g_carCarLightFraction;
            if (!rules->CarContact(4, x, y, s))
                return;
        } else {
            bool took = rules->CarContact(6, x, y, s);
            g_sfx.Func_141700((CCarEntity *)carB, (CCarEntity *)carA);
            if (!took)
                return;
        }
        pair->pad2D[0] = 2;
        bool v = aOnB ? (0.0f > side) : (side > 0.0f);
        TrafAt<bool>(y, 0x153C) = v;
        if (light)
            TrafAt<bool>(x, 0x153C) = v != true;
        return;
    }
    // Side swipe.
    CVec4 fA = mxA->row[2];
    fA.y = 0.0f;
    CVec4 fB = mxB->row[2];
    fB.y = 0.0f;
    float ang = AngleBetween(&fA, &fB);
    bool big = mph > g_carCarSwipeMph;
    if (mph > g_carCarSwipeMphLow && Abs(ang) > g_carCarSwipeAngle)
        big = true;
    if (!(mph > (g_carCarSwipeMph - g_carCarSwipeMphLow) / g_carCarSwipeAngle * ang + g_carCarSwipeMphLow) && !big)
        return;
    if (!(g_carCarSwipeGuard & 1)) {
        g_carCarSwipeGuard |= 1;
        g_carCarSwipeSpeedGap = 17.8816f;
    }
    bool light = false;
    float s = (mph - g_carCarSwipeMphBase) / g_carCarSwipeMphRange;
    if (s > 1.0f)
        s = 1.0f;
    if (s <= g_carCarLightFraction) {
        light = true;
        if (s > 0.0f)
            s /= g_carCarLightFraction;
    }
    bool aAttacks;
    if (tA > tB)
        aAttacks = !(spdB - spdA > g_carCarSwipeSpeedGap);
    else
        aAttacks = spdA - spdB > g_carCarSwipeSpeedGap;
    if (aAttacks)
        CarContactTell(rules, pair, light ? 3 : 5, carA, carB, carA, s, side, light, 1);
    else
        CarContactTell(rules, pair, light ? 3 : 5, carB, carA, carA, s, side, light, 1);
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

// FUNCTION: 0x00113960 ?Func_113960@@ (NONMATCHING p567 harness build (was an MVP draft from the disassembly, mvploop66); not tried for a match)
// Contact response for a pair with at least one crashed car (and for car pairs that are not two plain racers).
// Contacts come from the box-box test 0x108EF0 when both are type-1 objects (+0x20C) and g_carBoxContacts is
// set, else from the hull pair (SetupPair). The cars are pushed apart by mass (a car of collide kind 2 does not
// move; a towing car moves with its tow), the normal is bent towards the closing velocity, and the two-body
// impulse (0x10F8D0) is applied as a force. A racer still driving whose impulse exceeds 5000 (2500 against a
// racer's wreck) is crashed too (0x10DCA0) unless the collide table, a flagged traffic car or the 1.5 s
// takedown gap forbid it. Type-6 objects are told when a wreck hits them.
void __stdcall Func_113960(void *world, CSlotContact *pair)
{
    char *carA = (char *)pair->a->obj;
    char *carB = (char *)pair->b->obj;
    int kA = CollideKind(pair->a, pair->b);
    int kB = CollideKind(pair->b, pair->a);
    pair->hit = false;
    if (kA == 2 && kB == 2)
        return;
    if (pair->a->type == 4 && pair->b->type == 4 && TrafAt<char *>(carA, 0x2424) == carB)
        return;
    CCollisionPair work;
    if (g_carBoxContacts && TrafAt<char>(carA, 0x20C) == 1 && TrafAt<char>(carB, 0x20C) == 1) {
        CVec4 boxA[2], boxB[2], pt, dir;
        float depth;
        boxA[0] = TrafAt<CVec4>(carA, 0x1D0);
        boxA[1] = TrafAt<CVec4>(carA, 0x1E0);
        boxB[0] = TrafAt<CVec4>(carB, 0x1D0);
        boxB[1] = TrafAt<CVec4>(carB, 0x1E0);
        pair->hit = Func_108EF0((const CMatrix *)(carB + 0x70), &pt, &dir, boxA, TrafAt<CMatrix *>(carA, 0x204),
                                (int)boxB, TrafAt<CMatrix *>(carB, 0x204), &depth);
        if (pair->hit) {
            CVec4 half(_mm_mul_ps(_mm_mul_ps(dir.v, _mm_set1_ps(depth)), _mm_set1_ps(0.5f)));
            work.f1E4 = 1;
            work.matrixA.row[3].v = _mm_add_ps(TrafAt<CMatrix *>(carA, 0x204)->row[3].v, half.v);
            work.matrixB.row[3].v = _mm_sub_ps(TrafAt<CMatrix *>(carB, 0x204)->row[3].v, half.v);
            work.contactPoint = pt;
            work.contactNormal = -dir;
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
        CVec4 dA(_mm_sub_ps(work.matrixA.row[3].v, TrafAt<CMatrix *>(carA, 0x204)->row[3].v));
        CVec4 dB(_mm_sub_ps(work.matrixB.row[3].v, TrafAt<CMatrix *>(carB, 0x204)->row[3].v));
        if (kA == 2) {
            TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, _mm_sub_ps(dB.v, dA.v));
        } else if (kB == 2) {
            TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, _mm_sub_ps(dA.v, dB.v));
        } else {
            pair->Func_114F30(&dA, &dB);
            char *towA = pair->a->type == 4 ? TrafAt<char *>(carA, 0x2424) : 0;
            char *towB = (!towA && pair->b->type == 4) ? TrafAt<char *>(carB, 0x2424) : 0;
            float r;
            if (towA)
                r = (TrafAt<float>(towA, 0x1F0) + TrafAt<float>(carA, 0x1F0))
                  / (TrafAt<float>(carB, 0x1F0) + (TrafAt<float>(towA, 0x1F0) + TrafAt<float>(carA, 0x1F0)));
            else if (towB)
                r = TrafAt<float>(carA, 0x1F0)
                  / (TrafAt<float>(towB, 0x1F0) + TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0));
            else
                r = TrafAt<float>(carA, 0x1F0) / (TrafAt<float>(carB, 0x1F0) + TrafAt<float>(carA, 0x1F0));
            dA.v = _mm_sub_ps(dA.v, dB.v);
            __m128 moveA = _mm_mul_ps(dA.v, _mm_set1_ps(1.0f - r));
            __m128 moveB = _mm_mul_ps(dA.v, _mm_set1_ps(0.0f - r));
            TrafAt<CVec4>(carA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carA, 0x130).v, moveA);
            if (towA)
                TrafAt<CVec4>(towA, 0x130).v = _mm_add_ps(TrafAt<CVec4>(towA, 0x130).v, moveA);
            TrafAt<CVec4>(carB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(carB, 0x130).v, moveB);
            if (towB)
                TrafAt<CVec4>(towB, 0x130).v = _mm_add_ps(TrafAt<CVec4>(towB, 0x130).v, moveB);
        }
    }
    CVec4 ptA = work.contactPoint;
    CVec4 ptB = work.contactPoint;
    CVec4 n = work.contactNormal;
    CVec4 vA;
    vA = ((CPlayerCar *)carA)->VelocityAt(&ptA);
    CVec4 rel(_mm_sub_ps(((CPlayerCar *)carB)->VelocityAt(&ptB).v, vA.v));
    if (!IsNearZero(rel)) {
        CVec4 t = rel;
        t.Normalise();
        n.v = _mm_add_ps(n.v, _mm_mul_ps(t.v, _mm_set1_ps(g_crashPairNormalBlend)));
        n.Normalise();
    }
    CVec4 imp;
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
            imp = -imp;
            ((CCarEntity *)carB)->ApplyForce(imp, ptB);
        }
        pair->depth = j;
    } else {
        pair->depth = 0.0f;
    }
    CEntitySlot *sa = pair->a;
    char *objA = (char *)sa->obj;
    bool aDriving = (sa->type == 2 || sa->type == 0 || sa->type == 1) && !TrafAt<char>(objA, 0x210);
    if (aDriving) {
        float thr = g_crashPairCrashDepth;
        if (sa->type != 2 && CrashKindIsLow((const unsigned char *)pair->b) && TrafAt<char>(pair->b->obj, 0x210)
            && pair->b->type == 2)
            thr = g_crashPairCrashDepthRacer;
        if (pair->depth > thr && sa->CanCollide(pair->b)) {
            struct { char kind; char one; char pad[6]; void *p8; void *pC; } info;
            void *infoPtr = 0;
            info.kind = 0;
            info.one = 0;
            info.p8 = 0;
            info.pC = 0;
            bool crash = true;
            if (CrashKindIsLow((const unsigned char *)pair->b)) {
                char *racerB = TrafAt<char *>(carB, 0x13F4);
                char *racerA = TrafAt<char *>(carA, 0x13F4);
                info.pC = racerB;
                infoPtr = &info;
                if (sa->type == 2 || pair->b->type != 2) {
                    float since = 1000.0f;
                    if (TrafAt<char>(racerB, 0x15D6) && TrafAt<char *>(racerB, 0x15DC) == racerA) {
                        since = TrafAt<float>(racerA, 0x10DC) - TrafAt<float>(racerB, 0x140C);
                    } else {
                        float when = TrafAt<float>(racerA, 0x15A8 + 4 * TrafAt<signed char>(racerB, 0x19BC));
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
            if (!(sb->type == 4 && (TrafAt<unsigned char>(objA, 0x1353) & 0x10)) && crash)
                Func_10DCA0(g_64ACE8, (CSlotCar *)objA, TrafAt<signed char>(sb->obj, 0x218), (int)pair, (int)infoPtr);
        }
    }
    if (pair->a->type == 6 && !TrafAt<char>(pair->a->obj, 0x210) && TrafAt<char>(pair->b->obj, 0x210))
        ((CCrashPairType6 *)pair->a->obj)->HitByWreck(TrafAt<signed char>(pair->b->obj, 0x218), 0);
    if (pair->b->type == 6 && !TrafAt<char>(pair->b->obj, 0x210) && TrafAt<char>(pair->a->obj, 0x210))
        ((CCrashPairType6 *)pair->b->obj)->HitByWreck(TrafAt<signed char>(pair->a->obj, 0x218), 0);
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

// HAND-ASM: componentwise min/max like collisionhull.h's Vec4Min/Vec4Max (that header used to clash with surfaces.h on CCollisionPair
// here): the operand addresses are spilled and reloaded into ESI/EDI, the result goes through a stack slot.
static inline CVec4 SlotMin(const CVec4 &a, const CVec4 &b)
{
#if defined(_M_IX86)
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_min_ps(a.v, b.v);
    return r;
#endif
}

static inline CVec4 SlotMax(const CVec4 &a, const CVec4 &b)
{
#if defined(_M_IX86)
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_max_ps(a.v, b.v);
    return r;
#endif
}

// What 0x114270 reads of a slot: the model matrix (+4) and the local bounding box (+8: min, max).
struct CSlotBoundsView
{
    char           pad00[4];
    const CMatrix *m_model;             // +0x04
    const CVec4   *m_box;               // +0x08 [0] = min, [1] = max
};

// FUNCTION: 0x00114270 InitCrashSlot (NONMATCHING only some product temporaries' stack slots (game xlo 0x40, xhi 0x50, ylo 0x70, yhi 0x30, zlo 0x60, zhi 0x20); fixed: sums written x+y+z, hi product before lo, products/results declared up front; tried: 24 declaration orders of the products (build/agent_sv72_06/v2.txt; this one and zhi_xlo_zlo_yhi_xhi_ylo best), interleaved per-axis, reused mn/mx results; suspect: declaration order of the result locals or cx/cy/cz vs products; best score ~9)
// Fits the slot's x/z rectangle (+0x10/+0x20) around its local box transformed by its matrix, then moves
// both corners to the matrix position (the standard "transform an AABB" sum of the per-axis min/max).
void InitCrashSlot(CEntitySlot *slot)
{
    const CMatrix *m = ((CSlotBoundsView *)slot)->m_model;
    const CVec4 *box = ((CSlotBoundsView *)slot)->m_box;
    CVec4 xlo, xhi, ylo, zlo, yhi, zhi;
    CVec4 minX, maxX, minY, maxY, minZ, maxZ;
    __m128 lo = box[0].v;
    __m128 hi = box[1].v;
    CVec4 cx, cy, cz;                   // the matrix columns
    cx.x = m->row[0].x;
    cx.y = m->row[1].x;
    cx.z = m->row[2].x;
    cy.x = m->row[0].y;
    cy.y = m->row[1].y;
    cy.z = m->row[2].y;
    cz.x = m->row[0].z;
    cz.y = m->row[1].z;
    cz.z = m->row[2].z;
    xhi.v = _mm_mul_ps(cx.v, hi);
    xlo.v = _mm_mul_ps(cx.v, lo);
    yhi.v = _mm_mul_ps(cy.v, hi);
    ylo.v = _mm_mul_ps(cy.v, lo);
    zhi.v = _mm_mul_ps(cz.v, hi);
    zlo.v = _mm_mul_ps(cz.v, lo);
    minX = SlotMin(xhi, xlo);
    maxX = SlotMax(xhi, xlo);
    minY = SlotMin(yhi, ylo);
    maxY = SlotMax(yhi, ylo);
    minZ = SlotMin(zhi, zlo);
    maxZ = SlotMax(zhi, zlo);
    slot->x0 = minX.x + minX.y + minX.z;
    slot->x1 = maxX.x + maxX.y + maxX.z;
    slot->f14 = minY.x + minY.y + minY.z;
    slot->f24 = maxY.x + maxY.y + maxY.z;
    slot->z0 = minZ.x + minZ.y + minZ.z;
    slot->z1 = maxZ.x + maxZ.y + maxZ.z;
    CVec4 *lowCorner = (CVec4 *)&slot->x0;
    CVec4 *highCorner = (CVec4 *)&slot->x1;
    lowCorner->v = _mm_add_ps(lowCorner->v, m->row[3].v);
    highCorner->v = _mm_add_ps(highCorner->v, m->row[3].v);
}

// FUNCTION: 0x00114610
// Whether two entity slots may interact: false for two crashed cars or two kind-5 slots, for two cars with
// +0x20E set, when either plain car has bit 2 of +0x1353, for a 5/3 pair, or when a car has no section.
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b)
{
    if (a->type == 3 && b->type == a->type)
        return false;
    if (a->type == 5 && b->type == a->type)
        return false;
    if (a->IsCar() && ((CSlotCarFlags *)a->obj)->m_20E == 1 && b->IsCar() && ((CSlotCarFlags *)b->obj)->m_20E == 1)
        return false;
    if (a->IsPlainCar() && (((CSlotCarFlags *)a->obj)->m_1353 & 4))
        return false;
    if (b->IsPlainCar() && (((CSlotCarFlags *)b->obj)->m_1353 & 4))
        return false;
    if (a->type == 5 && b->type == 3)
        return false;
    if (b->type == 5 && a->type == 3)
        return false;
    if (a->IsCar() && ((CSlotCarFlags *)a->obj)->m_216 == -1)
        return false;
    if (b->IsCar() && ((CSlotCarFlags *)b->obj)->m_216 == -1)
        return false;
    return true;
}

// FUNCTION: 0x00114730 (NONMATCHING convention: the game has world=EAX, slot=ESI, ours puts world in EDX and slot on the stack; the 64-bit mask loop and the rest of the body are shaped alike (0x1DD vs 0x1D5 bytes); tried: 64-bit mask vs two 32-bit halves, rolled do-while for the pick loop (the for loop unrolls), stand-in for 0x11A020 with EDI/EBX args (EBX re-homed on the stack by the aligned stand-in))
// Gives the slot a crash-effect object: the first free one of the 16 (marked in the 64-bit mask), else the
// oldest stealable one, whose slot is freed (kind 8) and whose cue handle is reused.
bool Func_114730(void *world, CEntitySlot *slot)
{
    CCrashSlot6 *s = (CCrashSlot6 *)slot;
    unsigned *handle = (unsigned *)s->obj;
    unsigned __int64 *mask = (unsigned __int64 *)((char *)world + 0xE9CA0);
    CCrashObj *objs = (CCrashObj *)((char *)world + 0xC4380);
    unsigned __int64 bit = 1;
    int i = 0;
    do {
        if ((*mask & bit) == 0)
            break;
        bit <<= 1;
        i++;
    } while (i < 16);
    if (i != 16) {
        s->index = (char)i;
        s->type = 6;
        *mask |= bit;
        g_crashCues[g_crashCueCount] = *handle;
        unsigned *cue = &g_crashCues[g_crashCueCount];
        g_crashCueCount++;
        ((char *)handle)[3] = 2;
        ((char *)cue)[3] = 1;
        objs[i].Init(s->model, s->vec, cue);
        s->obj = &objs[i];
        return true;
    }
    float best = 999999.0f;
    int pick = 0;
    s->type = 6;
    int k = 0;
    do {
        if (objs[k].m_220 && !objs[k].m_210 && objs[k].m_224 < best) {
            best = objs[k].m_224;
            pick = k;
        }
        k++;
    } while (k < 16);
    CEntityTable *tab = (CEntityTable *)world;
    for (k = 0; k < tab->Count(); k++) {
        if (tab->slots[k].type == 6 && tab->slots[k].obj == (CCarObject *)&objs[pick]) {
            tab->slots[k].dirty = 1;
            tab->slots[k].type = 8;
            tab->slots[k].obj = 0;
            break;
        }
    }
    int c = 0;
    for (; c < g_crashCueCount; c++) {
        if (objs[pick].m_220 == &g_crashCues[c])
            break;
    }
    CCrashObj *o = &objs[pick];
    o->Release();
    g_crashCues[c] = *handle;
    ((char *)handle)[3] = 2;
    ((char *)&g_crashCues[c])[3] = 1;
    o->Init(s->model, s->vec, &g_crashCues[c]);
    s->obj = o;
    s->index = (char)pick;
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
// Replacement for CTrafficCar::Reset (0x1A0940) expanded here (the same stores as trafficmodels.cpp's ResetCarFields).
static __forceinline void ResetRouteFields(CTrafficCar *c)
{
    c->m_47 = 0xFF;
    c->path = 0xFF;
    c->behind = 0xFF;
    c->ahead = 0xFF;
    c->m_4A = 0xFF;
    c->m_owner = 0xFF;
    c->m_42 = 0xFF;
    c->m_43 = 0xFF;
    c->m_0C = -5.0f;
    c->m_flags &= 0xE2;
    c->mode = 0;
    c->m_38 = 0;
    c->m_2C = 0.0f;
    c->m_00 = 0.0f;
    c->m_04 = 0.0f;
    c->pathParam = 0.0f;
    c->m_34 = 0.0f;
    c->m_20 = 0.0f;
    c->m_1C = 0.0f;
    c->m_08 = 5.0f;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->m_14 = 5.0f;
    c->m_4D = 0;
    c->m_18 = 0.0f;
    c->m_24 = 0.0f;
    c->m_4C = 0;
    c->m_48 = 0;
    c->m_3C = 0xFFFF;
    c->m_3E = 0xFFFF;
}
// 0x120BA0 (car=EAX, old car and racer slot on the stack, ret 8; src/traffic/traffic_001.cpp): sets a crash record up from the car it replaces.
void __stdcall InitCrashRecord(CPoolCar *car, void *old, int racerPoolSlot);

struct CTrafficAudioCar;
struct CTrafficAudioParams;
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params);    // 0x00134ED0
extern char g_vehicleStatsBytes[];      // 0x00479560 g_vehicleStats (0xB0-byte records)

// FUNCTION: 0x00120ba0 (NONMATCHING draft from the disassembly (mvploop63), harness-visible p552; car=EAX, old and slot on the stack, ret 8)
// Turns a free pool car into the crashed copy of `old` (a traffic car hit by a racer): copies its snapshot
// (0x120EC0 into +0x1360), the definition's part matrices (def +0xD00 -> +0x1560, def +0xB80 -> +0x13E0, with the
// part masses at +0x18B0), binds it (0x122830 sets +0x204 to the snapshot's matrix), copies the matrix to the world
// and previous-frame matrices, the audio record, the inertia box (0x109BB0), and the speed/velocity along +Z.
void __stdcall InitCrashRecord(CPoolCar *carp, void *oldp, int racerPoolSlot)
{
    char *car = (char *)carp;
    char *old = (char *)oldp;
    memset(car + 0x13E0, 0, 0x410 * 4);
    CopySnapshot((const CCarSnapshot *)(old + 0x70), (CCarSnapshot *)(car + 0x1360));
    for (int i = 0; i < *(signed char *)(*(char **)(car + 0x13A0) + 0xC); i++)
        *(CMatrix *)(car + 0x1560 + i * 0x40) = *(CMatrix *)(*(char **)(car + 0x13A0) + 0xD00 + i * 0x40);
    for (int j = 0; j < *(signed char *)(*(char **)(car + 0x13A0) + 0xD); j++) {
        char *def = *(char **)(car + 0x13A0);
        *(CMatrix *)(car + 0x13E0 + j * 0x40) = *(CMatrix *)(def + 0xB80 + j * 0x40);
        def = *(char **)(car + 0x13A0);
        ((float *)(car + 0x18B0))[j] = *(float *)(def + 0x1C + j * 4) * *(float *)(def + 0x18);
    }
    *(float *)(car + 0x13A4) = 0.0f;
    *(float *)(car + 0x13A8) = 1.0f;
    *(float *)(car + 0x13AC) = 0.0f;
    *(float *)(car + 0x13B0) = 1.0f;
    *(int *)(car + 0x2420) = *(signed char *)(old + 0x173);
    car[0x242A] = old[0x176];
    ((CVehicle *)car)->Func_122830(car + 0x1360, car + 0x13E0);
    CMatrix *snap = (CMatrix *)(car + 0x1360);
    **(CMatrix **)(car + 0x204) = *snap;
    *(CMatrix *)(car + 0x70) = *snap;
    NormaliseLook((CMatrix *)(car + 0x70));
    SetTrafficAudioParams((CTrafficAudioCar *)car,
                          (const CTrafficAudioParams *)(g_vehicleStatsBytes + (unsigned char)old[0x176] * 0xB0));
    ((CVehicle *)car)->Func_109BB0();
    *(float *)(car + 0x1F4) = (*(float *)(car + 0x1D4) - *(float *)(car + 0x1E4)) * 0.3f;
    car[0x13B8] = old[0xC8];
    *(float *)(car + 0xBC) = *(float *)(old + 0xC4);
    CVec4 fwd = (*(CMatrix **)(car + 0x204))->row[2];
    *(CVec4 *)(car + 0xC0) = fwd;
    CVec4 vel(_mm_mul_ps(fwd.v, _mm_set1_ps(*(float *)(car + 0xBC))));
    *(float *)(car + 0xB0) = vel.x;
    *(float *)(car + 0xB4) = vel.y;
    *(float *)(car + 0xB8) = vel.z;
    car[0x242B] = (char)racerPoolSlot;
    car[0x2429] = old[0x177];
    *(int *)(car + 0x2424) = 0;
    car[0x2428] = 0;
    car[0x2403] = 0;
    char *def = *(char **)(car + 0x13A0);
    if (*(signed char *)(def + 0x16C8) > 0)
        *(char **)(car + 0x2404) = *(char **)(def + 0x16C0) + (unsigned char)old[0x171] * 12;
    else
        *(int *)(car + 0x2404) = 0;
    car[0x242C] = 1;
}

// FUNCTION: 0x00114910 ?Func_114910@CEntityTable@@QAEXPAUCEntitySlot@@HHHHH@Z (NONMATCHING block layout, the 4x unrolled free-record scan and all callee calls match; differs: callee-saved homes (game this=EBP, other=EDI, old car=EBX, ours this=EDI, other=EBX, old=EBP), the game pushes `a` raw to BreakerAddTracked (ours setne from the bool conversion; the game's `a` is probably a bool param) and loads other->obj once less; tried: one build only (budget))
void CEntityTable::Func_114910(CEntitySlot *other, int racerPoolSlot, int racerSlot, int a, int b, int c)
{
    CCarPoolView *t = (CCarPoolView *)this;
    COldCarView *old = (COldCarView *)other->obj;
    other->type = 4;
    int i = 0;
    for (; i < 0x40; i++) {
        if (!t->m_pool[i].m_210)
            break;
    }
    t->m_cars[t->m_numCars] = &t->m_pool[i];
    other->obj = (CCarObject *)t->m_cars[t->m_numCars];
    InitCrashRecord(t->m_cars[t->m_numCars], old, racerPoolSlot);
    Func_10E580(racerSlot, (ICrashSlotOwner *)t->m_cars[t->m_numCars], (CRecordTable *)g_64ACE8);
    other->model = ((CSlotCarState *)t->m_cars[t->m_numCars])->m_matrix;
    ((CSlotBoundsView *)other)->m_box = (CVec4 *)((char *)t->m_cars[t->m_numCars] + 0x1D0);
    t->m_numCars++;
    if (g_session) {
        CRaceHost *host = ((CSessionHostView *)g_session)->m_host;
        if (host && (host->Mode() == 6 || host->Kind() == 3 || host->Kind() == 4 || host->Kind() == 5))
            BreakerAddTracked(&g_breakerState, (char *)other->obj, (char *)old, (bool)a);
    }
    if ((char)c && old->m_110) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == 3 && slots[j].obj == old->m_110)
                break;
        }
        CEntitySlot *partner = &slots[j];
        Func_114910(partner, racerPoolSlot, racerSlot, a, 0, 1);
        CPoolCar *p = (CPoolCar *)partner->obj;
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
        CEntitySlot *partner = &slots[j];
        Func_114910(partner, racerPoolSlot, racerSlot, a, 1, 0);
        CPoolCar *p = (CPoolCar *)partner->obj;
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
    CTrafficCar *route = old->m_114;
    if (route) {
        route->Unlink();
        ((CTrafficRoute *)route)->Clear();
        route = old->m_114;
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
            ((CB3TrafficVehicle *)old)->Remove();
    } else if (old->m_110 && !(old->m_174 & 2)) {
        ((CB3TrafficVehicle *)old)->Remove();
    }
    g_trafficSystem.ReleaseCar((CB3TrafficVehicle *)old, true);
    old->m_174 = 0;
}

// FUNCTION: 0x00114d10
// esc124: matched by the driver's SetCarMatrix stand-in taking car=EDX (car dead after the sink, as in
// vehicle_001.standins.cpp); the old stand-in used car after g_clob and so took it in ESI.
// Releases every car of racer `index` from the session host, then (when the host is still active for it)
// resets that racer's cars in the entity table: the crash kinds are reset and flagged dirty, a plain car
// is moved far off the track, anything else is just reset; finally the host re-attaches the released cars.
void __stdcall Func_114D10(CEntityTable *mgr, int index)
{
    CRaceHost *host = ((CSessionHostView *)g_session)->m_host;
    bool released[kMaxRacers];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CCarObject *car = mgr->slots[i].obj;
        released[i] = false;
        if (((CSlotCarState *)car)->m_racerIndex == index) {
            host->Detach(car);
            released[i] = true;
        }
    }
    if (host->Active(index)) {
        for (int j = 0; j < mgr->Count(); j++) {
            CEntitySlot *slot = &mgr->slots[j];
            if (mgr->slots[j].IsCar()) {
                CCarObject *car = slot->obj;
                if (((CSlotCarState *)car)->m_racerIndex == index) {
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
            host->Attach(mgr->slots[i].obj);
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
// FUNCTION: 0x00114F30 (NONMATCHING every stack slot now equals the game (esc50_slots: helper-local blocks); left: the out-of-line CVec4::operator- call (0x11570) has the game's convention (this pushed, return slot in EAX) only in the core harness: here LTCG builds it as thiscall (this ECX, slot pushed), which also shifts the lea registers of block 2; tried: extra operator- callers in the driver, -inlT56 link flags)
void CSlotContact::Func_114F30(CVec4 *va, CVec4 *vb)
{
    CONV_STACK(va);
    CONV_STACK(vb);
    float dot, len;
    CCarView *carA = (CCarView *)a->obj;
    CCarView *carB = (CCarView *)b->obj;
    if (carA->m_212 && !IsNearZero(*va)) {
        CVec4 d;
        d.v = va->v;
        CVec4 n;
        n.v = carA->m_170.v;
        {
            __m128 sq = _mm_mul_ps(d.v, n.v);
            __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
            __m128 sum = _mm_add_ss(sq, yzwx);
            __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
            sum = _mm_add_ss(sum, zwxy);
            float r;
            _mm_store_ss(&r, sum);
            dot = r;
        }
        if (dot < -0.1f) {
            len = d.Length();
            {
                float t = dot;
                d.v = _mm_sub_ps(d.v, _mm_mul_ps(n.v, _mm_load1_ps(&t)));
            }
            if (!IsNearZero(d))
                d.Normalise();
            else
                d.v = (-carA->m_vel).v;
            d *= len;
            va->v = d.v;
        }
    }
    if (carB->m_212 && !IsNearZero(*vb)) {
        CVec4 d;
        d.v = vb->v;
        CVec4 n;
        n.v = carB->m_170.v;
        {
            __m128 sq = _mm_mul_ps(d.v, n.v);
            __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
            __m128 sum = _mm_add_ss(sq, yzwx);
            __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
            sum = _mm_add_ss(sum, zwxy);
            float r;
            _mm_store_ss(&r, sum);
            dot = r;
        }
        if (dot < -0.1f) {
            len = d.Length();
            {
                float t = dot;
                d.v = _mm_sub_ps(d.v, _mm_mul_ps(n.v, _mm_load1_ps(&t)));
            }
            if (!IsNearZero(d))
                d.Normalise();
            else
                d.v = (-carB->m_vel).v;
            d *= len;
            vb->v = d.v;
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
extern CgsID g_trafficCarIds[];         // 0x00647B70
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
static __forceinline void BlastObject(SBlastObj *o, const CVec4 &myPos, float range)
{
    CVec4 pos = o->m_matrix->row[3];
    CVec4 d;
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
        float f = o->m_1F0 * fall * g_blastDebrisScale;
        d *= f;
        CRandom *rng = (CRandom *)g_64ACE8;
        CVec4 rv;
        rv.x = (float)(unsigned)rng->Int() * g_breakerRandScale - 0.5f;
        rv.y = (float)(unsigned)rng->Int() * g_breakerRandScale * 0.5f;
        rv.z = (float)(unsigned)rng->Int() * g_breakerRandScale - 0.5f;
        rv.Normalise();
        float t = (float)(unsigned)rng->Int() * g_breakerRandScale * g_blastSpinScale * o->m_1CC;
        rv *= t;
        CVec4 at = o->m_matrix->row[3];
        at.v = _mm_add_ps(at.v, rv.v);
        ((CCarEntity *)o)->ApplyForce(d, at);
        o->m_20E = false;
    }
}

// FUNCTION: 0x00115130 CarMgrCall (NONMATCHING frame 0x144 vs the game's 0x114 (about three extra CVec4 slots from the BlastObject helper's pos/at/rv copies), so every [esp+N] differs; the prologue, id scan, range/force selection, SSE maths and the call set-ups follow the game; the driver loop is a pointer walk with a down-counter in ours (the game compares edi to the array end); tried: CONV_STACK on both flags (needed, else wide arrives in AL), volatile flags (game rereads them), BlastObject as a forceinline helper shared by both pools)
// The shock wave of a crash: pushes nearby traffic, racers' cars, manager objects and crash-pool objects.
void __stdcall CarMgrCall(CCarMgr *mgrIn, CCarView *carIn, MATCH_VOLATILE bool wide, MATCH_VOLATILE bool narrow)   // MATCH_VOLATILE: plain scores 917 -> 949
{
    CONV_STACK(wide);
    CONV_STACK(narrow);
    SMgrBlast *mgr = (SMgrBlast *)mgrIn;
    SBlastCar *car = (SBlastCar *)carIn;
    CVec4 myPos = car->m_matrix->row[3];
    int nearCount = 0;
    if (car->m_215 == 4) {
        int i = 0;
        do {
            unsigned char id = mgr->m_ids[i];
            if (id == 0xFF) {
                mgr->m_ids[i] = car->m_2429;
                break;
            }
            if (id == car->m_2429)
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
        CgsID id = car->m_racer->m_id;
        int idx = FindCarIndex(id);
        range = 0.0f;
        if (idx != -1)
            range = g_blastTable[idx].range;
        idx = FindCarIndex(id);
        force = 0.0f;
        if (idx != -1)
            force = g_blastTable[idx].force;
    }
    float limit = range;
    if (wide)
        ((CCarView *)car)->Func_127180();
    for (CB3TrafficVehicle *drv = g_trafficDrivers; drv < g_trafficDrivers + 254; drv++) {
        if ((drv->m_174 & 1) && !(drv->m_174 & 2)) {
            CVec4 dd;
            dd.v = _mm_sub_ps(drv->m_matrix.row[3].v, myPos.v);
            float dist = dd.Length();
            if (range > dist)
                Func_111750((CRacer *)car, mgrIn, (CRacer *)drv, 1);
        }
    }
    float nd[5];
    SBlastCar *nc[5];
    for (int i = 0; i < mgr->m_carCount; i++) {
        SBlastCar *c = mgr->m_cars[i];
        CVec4 pos = c->m_matrix->row[3];
        CVec4 d;
        d.v = _mm_sub_ps(pos.v, myPos.v);
        nd[0] = d.Length();
        if (range > nd[0]) {
            if (IsNearZero(d)) {
                d.x = 0.0f;
                d.z = 0.0f;
            } else
                d.Normalise();
            d.y = 0.7f;
            d.Normalise();
            float fall = ClampF((1.0f - nd[0] / range) * 2.0f, 0.0f, 1.0f);
            float f = fall / c->m_1F0 * force * 1600.0f;
            ((CSlotCar *)c)->Func_125100(0x10, f, &d);
            switch (i % g_blastDirs) {
            case 0: {
                CVec4 v = g_40ADF0;
                ((CSlotCar *)c)->Func_125100(1, f, &v);
                break;
            }
            case 1: {
                CVec4 v = g_40ADF0;
                ((CSlotCar *)c)->Func_125100(8, f, &v);
                break;
            }
            case 2: {
                CVec4 v = g_40ADE0;
                ((CSlotCar *)c)->Func_125100(0x20, f, &v);
                break;
            }
            case 3: {
                CVec4 v = g_40ADE0;
                ((CSlotCar *)c)->Func_125100(0x40, f, &v);
                break;
            }
            case 4: {
                CVec4 v = g_40ADF0;
                ((CSlotCar *)c)->Func_125100(4, f, &v);
                break;
            }
            case 5: {
                CVec4 v = g_40ADE0;
                ((CSlotCar *)c)->Func_125100(0x40, f, &v);
                break;
            }
            default: {
                CVec4 v = g_40ADF0;
                ((CSlotCar *)c)->Func_125100(2, f, &v);
                break;
            }
            }
            c->m_damage->m_mode = 2;
            c->m_damage->m_flags |= 1;
            ((CCarView *)c)->Func_1253C0(true);
            if (g_trafficCarIds[c->m_242A] == 0x77042838671E0800ULL && range * 0.5f > nd[0]) {
                SetPartTarget((const CPartVec3 *)&c->m_matrix->row[3], (CVehicle *)c);
                ((CCarView *)c)->Func_127180();
            } else if (((1 << c->m_215) & 2) && limit > nd[0]) {
                int n = nearCount;
                if (n < 4)
                    nearCount = ++n;
                int k = n;
                while (k - 1 > 0 && nd[0] < nd[k]) {
                    nc[k] = nc[k - 1];
                    nd[k] = nd[k - 1];
                    k--;
                }
                nc[k] = c;
                nd[k] = nd[0];
                if (n == 4)
                    limit = nd[4];
            }
        }
    }
    for (int i = 0; i < 64; i++) {
        SBlastObjA *o = &mgr->m_objs[i];
        if (((1ULL << i) & mgr->m_used) != 0 && o)
            BlastObject(o, myPos, range);
    }
    for (int i = 0; i < 32; i++) {
        SBlastObjB *o = &mgr->m_crash[i];
        if (((1ULL << i) & mgr->m_usedCrash) != 0 && o)
            BlastObject(o, myPos, range);
    }
    SetPartTarget((const CPartVec3 *)&car->m_matrix->row[3], (CVehicle *)car);
    int n = nearCount;
    if (n != 0) {
        do {
            SBlastCar *c = nc[n];
            n--;
            c->m_damage->m_dirty |= 0xF0;
            c->m_damage->m_flags |= 0x10;
            c->m_damage->m_target = *(const CPartVec3 *)&c->m_matrix->row[3];
            c->m_damage->m_targetTime = g_worldTime;
        } while (n != 0);
    }
}

// Entity-slot kinds, written out because the game inlines these tests here (0x10FB20 / 0x10FB50 are called
// out of line elsewhere in the same function).
#define SLOT_KIND_CAR(t)   ((t) == 2 || (t) == 0 || (t) == 1 || (t) == 4 || (t) == 6 || (t) == 7)
#define SLOT_KIND_PLAIN(t) ((t) == 2 || (t) == 0 || (t) == 1 || (t) == 4)

// 0x0012FA40 (physics_002.cpp; damage=EAX, c=ECX, the rest on the stack, ret 0x2C): spawns one piece.
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, int one2);
extern CgsID g_trafficCarIds[];         // 0x00647B70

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

// esc72: Normalise and the negation are called from these wrappers (inlined at depth 1, so the calls inside them are at
// depth 2 and stay out of line) rather than through member pointers: a member pointer takes the function's address,
// and an address-taken function keeps plain thiscall (this=ECX) for every caller, while the game's copies take
// this in EAX (0x11640, 0x11570: 10 matched callers differed at their call in the final link).
static __forceinline void SlotNormalise(CVec4 *d)
{
    d->Normalise();
}

static __forceinline CVec4 SlotNegate(const CVec4 *d)
{
    return -*d;
}

#pragma inline_depth(1)
// FUNCTION: 0x00111CD0 Func_111CD0 (NONMATCHING re-enabled esc44; the shape, this=EAX->ESI copy and tail calls follow the game; differs: the game keeps the sa/sb type bytes in DL/CL and the slots in EDI/EBX, ours caches a type byte in BL and spills sa, so the register homes and frame offsets shift; tried (p406): ta/tb locals vs direct reads)
void CSlotContact::Func_111CD0(void *world)
{
    CONV_STACK(world);
    point.v = _mm_setzero_ps();
    normal.v = _mm_setzero_ps();
    hit = false;
    depth = 0.0f;
    pad2D[0] = 0;
    CEntitySlot *sa = a;
    if (sa->type == 8)
        return;
    CEntitySlot *sb = b;
    if (sb->type == 8)
        return;
    if ((SLOT_KIND_CAR(sa->type) && sb->type == 3) || (SLOT_KIND_CAR(sb->type) && sa->type == 3)) {
        if (sa->type == 3) {
            a = sb;
            b = sa;
        }
        if (SLOT_KIND_PLAIN(a->type))
            Func_112E70(world, this);
        else
            HandleCarContact(world, this);
    } else if ((sa->type == 2 || sa->type == 0 || sa->type == 1) && (sb->type == 2 || sb->type == 0 || sb->type == 1)) {
        CCarView *objA = (CCarView *)sa->obj;
        if (!*((char *)objA + 0x210) && !*((char *)sb->obj + 0x210)) {
            Func_1121F0(this);
        } else {
            if (!*((char *)sb->obj + 0x210)) {
                a = sb;
                b = sa;
            }
            Func_113960(world, this);
        }
    } else if ((sa->IsCar() && sb->type == 5) || (sb->IsCar() && sa->type == 5)) {
        if (sa->type == 5) {
            a = sb;
            b = sa;
        }
        HandleCrashedPair(world, this);
    } else if (sa->IsCar() && sb->IsCar()) {
        if (CrashKindIsLow((const unsigned char *)sb)) {
            a = sb;
            b = sa;
        }
        Func_113960(world, this);
    }
    if (!hit)
        return;
    CEntitySlot *slotA = a;
    if (!SLOT_KIND_PLAIN(slotA->type))
        return;
    CEntitySlot *slotB = b;
    if (!slotB->IsPlainCar())
        return;
    CCarView *carA = (CCarView *)slotA->obj;
    if (!*((char *)carA + 0x210))
        return;
    CCarView *carB = (CCarView *)slotB->obj;
    if (!*((char *)carB + 0x210))
        return;
    bool replay = g_game.IsShowingReplay();
    bool scoreHeat = replay ? ((CSessionRulesOwner *)g_session)->m_rules->IsNetworkReplay() : false;
    CVec4 dir;
    dir.v = _mm_sub_ps(a->model->row[3].v, b->model->row[3].v);
    SlotNormalise(&dir);
    float heat, fA, fB;
    int cval;
    CgsID owner;

    // First car.
    CCarDef *defA = carA->m_def;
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
    SpawnDebrisPiece(dmgA, cval, (char *)dmgA + 0x300, carA, defA, owner, a->type, 0, &point, &dir, depth, 0);
    if (scoreHeat) {
        fA = *(float *)((char *)dmgA + 0x370) - heat;
        if (fA < 0.0f)
            fA = 0.0f;
    }

    // Second car, with the direction reversed.
    CCarDamageView *dmgB = carB->m_damage;
    CCarDef *defB = carB->m_def;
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
    SpawnDebrisPiece(dmgB, cval, (char *)dmgB + 0x300, carB, defB, owner, b->type, 0, &point, &SlotNegate(&dir), depth, 0);
    if (scoreHeat) {
        fB = *(float *)((char *)dmgB + 0x370) - heat;
        if (fB < 0.0f)
            fB = 0.0f;
    }
    g_breakerState.Func_17DD20((char *)carA, fA, fB, (char *)carB);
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
                                float dist, int one2);     // 0x12FA40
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

// FUNCTION: 0x00110AF0 ?EntityBankUpdate_110AF0@@YGXPAXM@Z (NONMATCHING ~450 diff lines; ours has push ebp/and esp,-8 frame and bank loaded from [ebp+8], game is frameless sub esp,0x224; tried: PIN_FUNC in driver, count reloads in the first loops)
// Promoted from the MVP draft (behaviour unchanged). Suspect: the ALIGN_NEED stand-in of SpawnDebrisPiece makes this an aligned provider.
void __stdcall EntityBankUpdate_110AF0(void *bankp, float dt)
{
    char *bank = (char *)bankp;
    CEntitySlot *slots = (CEntitySlot *)(bank + 0x70);
    for (int i = 0; i < BK(int, 0x1CB70); i++) {
        if (slots[i].type != 5)
            InitCrashSlot(&slots[i]);
    }
    // the sweep list: per slot two 8-byte entries {x, slot, isMin}
    struct SSweep { float x; short slot; char isMin; char pad; };
    SSweep *sweep = (SSweep *)(bank + 0xE5F0);
    for (int i = 0; i < BK(int, 0x1CB74); i++) {
        CEntitySlot *s = &slots[sweep[i].slot];
        sweep[i].x = sweep[i].isMin ? s->x0 : s->x1;
    }
    int numSweep = BK(int, 0x1CB74);
    qsort(sweep, numSweep, 8, (int (__cdecl *)(const void *, const void *))CompareFloatsDescending);
    BK(int, 0xE9C90) = 0;
    short active[256];
    int numActive = 0, last = -1;
    CSlotContact *contacts = (CSlotContact *)(bank + 0xE6C90);
    for (int e = 0; e < numSweep; e++) {
        short cur = sweep[e].slot;
        if (!sweep[e].isMin) {
            int k = 0;
            for (; k < numActive; k++)
                if (active[k] == cur)
                    break;
            for (; k < last; k++)
                active[k] = active[k + 1];
            numActive--;
            last--;
        } else {
            for (int k = 0; k < numActive; k++) {
                int ia = cur, ib = active[k];
                char *a = bank + ia * 0x30, *b = bank + ib * 0x30;
                if (*(float *)(a + 0x98) > *(float *)(b + 0x88) && *(float *)(b + 0x98) > *(float *)(a + 0x88) &&
                    CanSlotsInteract(&slots[ia], &slots[ib]) &&
                    *(float *)(a + 0x94) > *(float *)(b + 0x84) && *(float *)(b + 0x94) > *(float *)(a + 0x84) &&
                    BK(int, 0xE9C90) < 0x100) {
                    int n = BK(int, 0xE9C90);
                    contacts[n].b = &slots[ia > ib ? ia : ib];
                    contacts[n].a = &slots[ia < ib ? ia : ib];
                    BK(int, 0xE9C90) = n + 1;
                }
            }
            active[numActive++] = cur;
            last++;
        }
    }
    for (int i = 0; i < BK(int, 0x1CB70); i++) {
        CEntitySlot *s = &slots[i];
        char t = s->type;
        if (t == 2 || t == 0 || t == 1 || t == 4 || t == 6 || t == 7) {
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
    unsigned __int64 mask = BK(unsigned __int64, 0xE9CA0);
    for (int i = 0; i < 32; i++)
        if (mask & ((unsigned __int64)1 << i))
            ((CBankObject *)(bank + 0xC4380 + i * 0x780))->Update(dt);
    mask = BK(unsigned __int64, 0xE9C98);
    for (int i = 0; i < 64; i++)
        if (mask & ((unsigned __int64)1 << i))
            ((CBankObject *)(bank + 0xD3380 + i * 0x4E0))->Update(dt);
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *car = (char *)slots[i].obj;
        char *fx = *(char **)(car + 0xCC4);
        if (car[0x212] && *(int *)(car + 0x198) == 1 && car[0x210]) {
            char *racer = *(char **)(car + 0x13F4);
            int kind;
            switch (*(int *)(racer + 0x1920)) {
            case 0: kind = 2; break;
            case 2: kind = 1; break;
            default: kind = 0; break;
            }
            SpawnDebrisPiece((CCarDamageView *)fx, 0xC, fx + 0x300, (CCarView *)car, *(CCarDef **)(car + 0xCC0),
                             *(CgsID *)(racer + 0x1970), kind, 1, (const CVec4 *)(car + 0x160),
                             (const CVec4 *)(car + 0x170), *(float *)(car + 0x194), 0);
            (*(char **)(car + 0xCC4))[0x344] = 1;
        } else {
            fx[0x344] = 0;
        }
    }
}
#undef BK
