// The entity table: every car, truck and prop near the players has a slot in it, sorted along the axes, from which the
// pairs that touch are found. Resetting the table, adding and removing slots, and the crash slots (0x10F8D0-0x115FC0).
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

const float krNearContactSq = 256.0f;

#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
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
#include "gamemodes/offlinemodes.h"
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

// The file's own constants, in the original's order; keep the names.
extern const bool g_collideTable[7][7] = { { true, true, true, true, true, true, false }, { false, false, false, false, false, false, false }, { true, false, false, true, false, false, false } };   // 0x0039AE50 who can crash with whom, by slot category
extern const int g_collideKind[7][7] = { { 0, 1, 0, 0, 1, 1, 0 }, { 2, 0, 2, 2, 0, 2, 0 }, { 3, 3, 3, 3, 3, 3, 3 }, { 0, 1, 0, 0, 1, 1, 0 }, { 2, 0, 2, 2, 0, 2, 2 }, { 2, 2, 2, 2, 2, 2, 0 } };   // 0x0039AE88
const float krContactSlack = -0.1f;

// A constant the original's file also has; where it is read is not known. This function only keeps it in the file.
inline float UnplacedConstants371(float r) { return r * krContactSlack; }

#include "physics/impactbody.h"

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
void ResetRumbleSlot(CRumbleSlot *s);           // 0x00119F40 (src/vehicle/playercarrumble.cpp)
void ConstructBodyPart(CRumbleSlotB *s);              // 0x001068A0 (src/vehicle/rigidbody.cpp)

// A car record as the group loops touch it: the kind byte at +0x215, the wheel count and its copy at
// +0x1169/+0x116A and the tuning pointer at +0x13F8. The two groups differ only in the record size.
#define BANK_CAR_FIELDS(size)                                               char pad000[0x215];                                                     char m_215;                         /* +0x215 */                        char pad216[0x1169 - 0x216];                                            char m_1169;                        /* +0x1169 */                       char m_116A;                        /* +0x116A */                       char pad116B[0x13F8 - 0x116B];                                          int  m_13F8;                        /* +0x13F8 */                       char pad13FC[(size) - 0x13FC];
struct CBankCarA { BANK_CAR_FIELDS(0x1580) };
struct CBankCarB { BANK_CAR_FIELDS(0x1560) };
struct CBankExtra { char pad000[0x215]; char m_driverKind; char pad216[0x2430 - 0x216]; };     // +0x215 = 4

struct CVehicleBank
{
    char        pad0000[0x1CB70];
    int         m_numSlots;                // +0x1CB70
    int         m_1CB74;                // +0x1CB74
    char        pad1CB78[0x1CB80 - 0x1CB78];
    char        m_primary[2][0x4AD0];   // +0x1CB80 CVehicle records
    CBankCarA   m_groupA[5];            // +0x26120
    CBankCarB   m_groupB[5];            // +0x2CCA0
    CBankExtra  m_extra[0x40];          // +0x33780
    char        m_rumble[0x20][0x780];  // +0xC4380 (ResetRumbleSlot)
    char        m_rumbleB[0x40][0x4E0]; // +0xD3380 (ConstructBodyPart)
    int         m_zero[0x40];           // +0xE6B80
    int         m_numCars[4];             // +0xE6C80
    char        padE6C90[0xE9C90 - 0xE6C90];
    int         m_E9C90;                // +0xE9C90
    char        padE9C94[4];
    int         m_E9C98[4];             // +0xE9C98
    int         m_E9CA8;                // +0xE9CA8 (-1 after ResetEntityTable)
};

static __forceinline float DotXY(const CVec2 &a, const CVec2 &b) { return a.x * b.x + a.y * b.y; }
static __forceinline float LenSq(const CVec2 &a) { return a.x * a.x + a.y * a.y; }

// The dot product in front of SegmentSegmentDistance's early return.
// ONLY-MATCHING: the two unused reads, the comparison and its equal results; the value is simply y + x.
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

// a + b. The volatile read must stay: it makes a.y the first operand of the second sum.
static __forceinline CVec2 SumXY(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = a.x + b.x;
    r.y = *(const float MATCH_VOLATILE *)&a.y + b.y;
    return r;
}

// FUNCTION: 0x0010fce0
// Closest points between segments P-Q and R-S in 2D (clamped projections of each end onto the other
// segment). Returns the distance; outA/outB get the two points, tA/tB their parameters along each segment
// (0 and 1 for end points). Pairs at right angles (|d1.d2| <= 1.5e-5), or of no length, return 1000.
// The locals must be reused for both halves, and 1.0f / len must be written out in both clamps.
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
void __stdcall ResetVehicleBank(CVehicleBank *bank)
{
    for (int i = 0; i < 2; i++)
        ((CVehicle *)bank->m_primary[i])->ResetNetState();
    for (int i = 0; i < 5; i++) {
        CBankCarA *car = &bank->m_groupA[i];
        ConstructVehiclePhysics((CVehicle *)car);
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
        ConstructVehiclePhysics((CVehicle *)car);
        car->m_1169 = 4;
        car->m_116A = 4;
        car->m_13F8 = 0;
        car->m_215 = 3;
    }
    for (int i = 0; i < 0x40; i++) {
        CVehicle *extraCar = (CVehicle *)&bank->m_extra[i];
        ConstructVehiclePhysics(extraCar);
        ((char *)extraCar)[0x215] = 4;
    }
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)bank->m_rumble[i]);
    for (int i = 0; i < 0x40; i++)
        ConstructBodyPart((CRumbleSlotB *)bank->m_rumbleB[i]);
    for (int i = 0; i < 0x40; i++)
        bank->m_zero[i] = 0;
    bank->m_numSlots = 0;
    bank->m_1CB74 = 0;
    bank->m_E9C90 = 0;
    bank->m_numCars[0] = 0;
    bank->m_numCars[1] = 0;
    bank->m_numCars[2] = 0;
    bank->m_numCars[3] = 0;
    bank->m_E9C98[0] = 0;
    bank->m_E9C98[1] = 0;
    bank->m_E9C98[2] = 0;
    bank->m_E9C98[3] = 0;
    CVehicleTuning **slot = g_tuningBank.m_af8;                 // must be declared before `record`
    CVehicleTuning *record = g_tuningBank.m_records;
    for (int left = 6; left; left--) {
        record->SetDefaults();
        slot[-6] = 0;                                           // m_slots
        slot[0] = 0;
        record++;
        slot++;
    }
}
typedef char CheckA[sizeof(CBankCarA) == 0x1580 ? 1 : -1];
typedef char CheckB[sizeof(CBankCarB) == 0x1560 ? 1 : -1];
typedef char CheckX[sizeof(CBankExtra) == 0x2430 ? 1 : -1];
typedef char CheckG[offsetof(CVehicleBank, m_groupA) == 0x26120 ? 1 : -1];
typedef char CheckH[offsetof(CVehicleBank, m_groupB) == 0x2CCA0 ? 1 : -1];
typedef char CheckE[offsetof(CVehicleBank, m_E9C90) == 0xE9C90 ? 1 : -1];
typedef char CheckI[offsetof(CVehicleBank, m_numCars) == 0xE6C80 ? 1 : -1];

// What 0x110420 reaches through the network session and the crash-cue lists (partial layouts).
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
extern int g_netStampWords[28];                 // 0x003EBDCC (image: all -1)
#define NetStamp(i) (g_netStampWords[(i) - 3])  // i counts from 0x003EBDC0
bool PrepareVehiclePhysics(CVehicle *car);                // 0x00122710 (src/traffic/carbody.cpp)

static __forceinline void Clear6(int *p)
{
    memset(p, 0, 6 * sizeof(int));
}

// ONLY-MATCHING: does nothing; gives 0x110420 a 16-byte aligned frame, and must be a helper.
static __forceinline void EntityTableAlign16()
{
    CVec4 align;                        // not used
    (void)align;
}

// The local player's car record 'i', or null when there is none.
static __forceinline CLocalSlot *LocalCarAt(int i)
{
    return i < g_localCountA ? &g_localSlotA + i : 0;
}

// The cue rows, counts, records and matrices read here are fields of g_crashPropTable 0x737674 (debug/entitymgr.h).
// FUNCTION: 0x00110420 ResetEntityTable
// Resets the whole entity table of the world: clears the net stamps, the car records and the slot pools, binds
// every racer's slot and adds the crash-cue slots: in some modes those of the 19 sections from just behind the local
// player on, else those of all sections.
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
    bank->m_numSlots = 0;
    bank->m_1CB74 = 0;
    bank->m_E9C90 = 0;
    bank->m_numCars[0] = 0;
    bank->m_numCars[1] = 0;
    bank->m_numCars[2] = 0;
    bank->m_numCars[3] = 0;
    memset(b + 0x70, 0, 0x3960 * 4);
    memset(b + 0xE5F0, 0, 0x3960 * 4);
    memset(b + 0xE6C90, 0, 0xC00 * 4);
    for (int i = 0; i < 0x40; i++) {
        char *e = (char *)&bank->m_extra[i];
        PrepareVehiclePhysics((CVehicle *)e);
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
        ConstructBodyPart((CRumbleSlotB *)bank->m_rumbleB[i]);
    for (int i = 0; i < 6; i++) {
        b[0x60 + i] = 0;
        memset(b + i * 0x10, 0, 6);
    }
    CEntityTable *table = (CEntityTable *)bank;
    bank->m_numCars[0] = g_raceState.numLocal;
    for (int i = 0; i < bank->m_numCars[0]; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        table->InitRacerSlot(racer, i);
        *(char **)((char *)racer + 0x2440) = bank->m_primary[i];
        bank->m_numSlots++;
    }
    bank->m_numCars[1] = g_raceState.numRemote;
    for (int i = 0; i < bank->m_numCars[1]; i++) {
        CAIDriverSlot *drv = &g_raceState.aiDrivers[i];
        table->InitRacerSlot((CRacer *)drv, i);
        *(CBankCarA **)((char *)drv + 0x2440) = &bank->m_groupA[i];
        bank->m_numSlots++;
    }
    bank->m_numCars[2] = *(int *)((char *)&g_raceState + 0x44);
    for (int i = 0; i < bank->m_numCars[2]; i++) {
        CNetRacerSlot *net = &NetRacerSlots()[i];
        table->InitRacerSlot((CRacer *)net, i);
        *(CBankCarB **)((char *)g_netPlayers[net->m_player] + 0x6F4) = &bank->m_groupB[i];
        bank->m_numSlots++;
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
                // The volatile read of sec must stay: sec and the row must be loaded again at every test
                // (0x1105E4, 0x110662).
                for (int j = 0; j < g_cueCounts[*(MATCH_VOLATILE int *)&sec][i]; j++) {
                    SCueRec *rec = &g_cueRecs[sec][i][j];
                    CSlot5 *slot = (CSlot5 *)&table->slots[bank->m_numSlots];
                    slot->obj = rec;
                    slot->type = 5;
                    slot->model = g_cueMatrices + (rec->m_id << 6);
                    slot->vec = ((CStreamIndexView *)g_streamIndex)->m_vectors + rec->m_vec * 0x70;
                    slot->dirty = 0;
                    slot->index = 0;
                    InitCrashSlot((CEntitySlot *)slot);
                    bank->m_numSlots++;
                }
            }
            sec = (sec + 1) % g_streamIndex->m_numSections;     // must be read again (0x110A7E)
        }
    }
    for (int i = 0; i < bank->m_numSlots; i++)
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
// Retires every slot flagged dirty: releases its object, removes it from the tracking lists, unlinks it
// and moves the last slot down over it.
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
                if (g_onlineStage)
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
                unsigned *cue = o->m_cueFlags;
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
                } else if (g_onlineStage && s->type == 4) {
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
    float xMin = table->slots[slotIndex].minX, xMax = table->slots[slotIndex].maxX;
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
    float zMin = table->slots[slotIndex].minZ, zMax = table->slots[slotIndex].maxZ;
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
    const CMatrix *m_matrix;               // +0x204 the model the slot copies
    char          pad208[0x210 - 0x208];
    char          m_crashed;                // +0x210 nonzero = tells the object to release
    char          pad211[0x218 - 0x211];
    signed char   m_racerIndex;                // +0x218
    char          pad219[0x2B0 - 0x219];
    CCarObject   *m_target;             // +0x2B0
    float         m_score;              // +0x2B4
    short         m_part;               // +0x2B8
    unsigned char m_kind;               // +0x2BA (unsigned, 0x111340)
    char          pad2BB[0x4E0 - 0x2BB];
};
// 0x001069C0 (rigidbody.cpp): binds the object to a car; returns true (the callers do not use it).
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

// FUNCTION: 0x00111340 AddBodyPart
// Binds a free object of the table to 'car' (the first clear bit of the in-use mask), or when all 64 are taken
// takes over the one with the highest score; returns the object (0 if none), with its entity slot (kind 7) set up.
CCarView *__stdcall AddBodyPart(CCarMgr *mgr, CCarView *car, int part, int kind)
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
        // Kind and part must be read through m->objs[idx], the target through obj.
        switch (m->objs[idx].m_kind) {
        case 0 :
            ((char *) obj->m_target->partState)[m->objs[idx].m_part + 0x4AC] = 4;
            break;
        case 1 :
            obj->m_target->partState->state[m->objs[idx].m_part] = 4;
            break;
        }
        BindMgrObj((CCarObject *) car, part, (char) kind, obj);
        if (c->m_crashed) {
            obj->Release(c->m_racerIndex, 0);
        }
        {
            int i = 0;
            while (i < m->slotCount) {
                SRetSlot *s = &m->slots[i];
                if (s->type == 7) {
                    if (s->index == idx) {
                        s->model = (void *) obj->m_matrix;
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
        if (c->m_crashed) {
            obj->Release(c->m_racerIndex, 0);
        }
        SRetSlot *s = &m->slots[m->slotCount];
        s->type = 7;
        s->obj = obj;
        s->model = (void *) obj->m_matrix;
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
// Appends a slot of kind 3 for the car and links it.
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
// The look matrix must be copied row by row through a pointer local.
void CEntityTable::InitRacerSlot(CRacer *racer, int index)
{
    CONV_STACK(racer);
    CONV_STACK(index);
    CRacerPoseView *r = (CRacerPoseView *)racer;
    CB3CollidingBody *vehicle;
    switch (r->m_kind) {
    case 0:
        vehicle = (CB3CollidingBody *)((char *)this + 0x1CB80 + index * 0x4AD0);
        break;
    case 1:
        vehicle = (CB3CollidingBody *)((char *)this + 0x26120 + index * 0x1580);
        break;
    case 2:
        vehicle = (CB3CollidingBody *)((char *)this + 0x2CCA0 + index * 0x1560);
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
    CMatrix *look = &vehicle->m_invMatrix;
    look->row[0] = pose.row[0];
    look->row[1] = pose.row[1];
    look->row[2] = pose.row[2];
    look->row[3] = pose.row[3];
    NormaliseLook(look);
    ((CPlayerCar *)vehicle)->ResetOnTrack(0, 0);
    slot->model = ((CB3CollidingBody *)slot->obj)->m_matrix;
    *(char **)((char *)slot + 8) = (char *)slot->obj + 0x1D0;
    slot->dirty = 0;
    ((char *)slot)[2] = (char)index;
    InitCrashSlot(slot);
}

// FUNCTION: 0x0010fbc0 ?Category@CEntitySlot@@QBEHXZ
// The row of the slot in the collide tables: 0 a player's or AI car, 1 a net racer's car, 2 a crashed traffic car,
// 3 / 5 a pool car of the local player / of another one, 6 the rest.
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
// The g_collideKind entry of a pair; a pool car (category 5) that belongs to the net racer it meets counts as category 4.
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

// FUNCTION: 0x00112170 ?ClearTowing@CCarView@@QAEX_NPAUCCarDamageView@@PAD@Z
void CCarView::ClearTowing(bool hit, CCarDamageView *damage, char *player)
{
    CONV_STACK(player);
    if (hit)
        BreakerHit(player, (char *)this, &g_breakerState);
    *((char *)this + 0x13B8) = 0;
    if (m_242C && !damage->m_1023 && damage->m_1024)
        ReleasePayload();
    CCarView *towed = m_towed;
    if (towed) {
        *((char *)towed + 0x13B8) = 0;
        if (towed->m_242C && !towed->m_damage->m_1023 && towed->m_damage->m_1024)
            towed->ReleasePayload();
    }
}

// FUNCTION: 0x00111680
// Frees the entity slot of a traffic car: the last slot is moved into the hole and its owner re-pointed.
void RemoveTrafficVehicle(void *mgr, CB3TrafficVehicle *car)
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
        *(CVec4 *)&dst->minX = *(CVec4 *)&src->minX;
        *(CVec4 *)&dst->maxX = *(CVec4 *)&src->maxX;
        if (dst->type == 3) {
            ((CCrashCar *)table->slots[index].obj)->m_slot = dst;
        } else if (g_onlineStage && dst->type == 4) {
            g_trafficDrivers[*((unsigned char *)table->slots[index].obj + 0x2429)].m_16c = (int)dst;
        }
    }
}

// Marks pool car idx's pair record with the racer that hit it, unless the car is taken already.
static __forceinline void MarkSlotPair(int idx, CRacer *racer)
{
    // ONLY-MATCHING: volatile keeps the car load behind the m_6 store. In the original both arrays are members of
    // one object (the entity manager, 0x60EA00); here they are two globals.
    *(MATCH_VOLATILE char *) &g_slotPairs[idx].m_6 = 0;
    CPairFlowCar *c = (CPairFlowCar *) *(CFlowCar *MATCH_VOLATILE *) &g_flowCars[idx];
    if (!c->m_isTrailer) {
        c->m_116B = 1;
        g_slotPairs[idx].m_5 = 0;
        g_slotPairs[idx].m_racer = racer;
    }
}

// FUNCTION: 0x00111750
// `racer` hits the pool car of `other`: when the collide table allows it the car is crashed (0x114910), with `zero` set
// its pair record also gets the racer. Returns the car, or 0. MarkSlotPair must be written out in both arms.
CSlotCar *__stdcall InduceTrafficVehicleCrash(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero)
{
    CEntityTable *table = (CEntityTable *) mgr;
    CSlotRacer *r = (CSlotRacer *) racer;
    CEntitySlot *found = 0;
    if (r->m_racerIndex == -1) {
        r->m_racerIndex = 0;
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
    table->CrashTrafficBody(otherSlot, g_raceState.racerPool[0].progress.slot, r->m_racerIndex, 0, 1, 1);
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

// ---- 0x1135E0: contact response of two cars ----
// What the response reads of a car (the entity slot's object): the previous-frame matrix copy, the velocity
// bookkeeping at +0x130, the world matrix (+0x204), the collision shape (+0x208) and a few state bytes.
struct CHitCar
{
    char          pad000[0x70];
    CMatrix       m_invMatrix;                 // +0x70
    char          padB0[0xC4 - 0xB0];
    float         m_directionY;                 // +0xC4
    char          padC8[0x130 - 0xC8];
    CVec4         m_pushOut;                // +0x130 (accumulates the positional drift since the last response)
    char          pad140[0x204 - 0x140];
    CMatrix      *m_matrix;             // +0x204
    CDebugShape  *m_shape;              // +0x208
    char          pad20C[0x210 - 0x20C];
    char          m_crashed;                // +0x210
    char          m_211;                // +0x211
    char          pad212[0x218 - 0x212];
    signed char   m_racerIndex;                // +0x218
};

// The block 0x10ABC0 takes (the head of collisionhull.h's CCollisionPair): both bodies' hull, matrices and the
// previous-frame matrices; the contact point and normal come back at +0x200/+0x1F0.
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

// 0x0010ABC0 GenerateContacts (hullcollision.cpp), called with this file's view of its pair.
struct CCollisionPair;
bool GenerateContacts(CCollisionPair *pair);
static __forceinline bool GenerateContactsCall(CHullPairBlock *block)
{
    return GenerateContacts((CCollisionPair *)block);
}
// 0x0010A490: the impulse response; returns the strength and writes the force to apply to the first car.
float __stdcall ContactImpulseBox(CHitCar *carB, CHitCar *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force);
extern int g_netClockTick;              // 0x004A1D9C

// FUNCTION: 0x001135e0 HandleCarContact
// A car (slot a) against slot b: finds the contact of the two hulls; an already crashed car crashes the other one too
// (0x114910, 0x113960), else the first car gets the impulse 0x10A490 computes.
void __stdcall HandleCarContact(void *world, CSlotContact *pair)
{
    CHitCar *carA = (CHitCar *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    CHullPairBlock c;
    c.matrixA = *carA->m_matrix;
    c.prevMatrixA = carA->m_invMatrix;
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
    if (carA->m_crashed) {
        ((CEntityTable *)world)->CrashTrafficBody(slotB, g_raceState.racerPool[0].progress.slot, carA->m_racerIndex, 1, 1, 1);
        ((CHitCar *)slotB->obj)->m_211 = 1;
        SContactWorld w = { world };
        BodyBodyResponse(w, pair);
        return;
    }
    res->point = c.point;
    res->normal = c.normal;
    if (c.hasDrift) {
        CVec4 dB, dA;
        dB.v = _mm_sub_ps(c.matrixB.row[3].v, slotB->model->row[3].v);
        dA.v = _mm_sub_ps(c.matrixA.row[3].v, carA->m_matrix->row[3].v);
        carA->m_pushOut = Vec4Add(carA->m_pushOut, Vec4Sub(dA, dB));
    }
    CVec4 vel;
    vel = ((CPlayerCar *)carA)->VelocityAt(&res->point);
    CHitCar *carB = (CHitCar *)slotB->obj;
    float scale = carB->m_directionY;
    vel.v = _mm_sub_ps(_mm_mul_ps(slotB->model->row[2].v, _mm_load1_ps(&scale)), vel.v);
    CVec4 force;
    float strength = ContactImpulseBox(carB, carA, &res->point, &vel, &res->normal, g_netClockTick, &force);
    if (strength > 0.0f) {
        ((CCarEntity *)carA)->ApplyForce(force, res->point);
        res->depth = strength;
    } else {
        res->depth = 0.0f;
    }
}

// The hull test of a crashed pair (0x1084E0). The call and the matrices must stay in these two helpers; operator* must
// stay a call (inline_depth(1) below).
static __forceinline bool CrashedHullTest(const CMatrix *m, void *hullB, int hullA)
{
    return BoxVsBox(hullB, hullA, m, 0, 0, 0);
}

static __forceinline bool CrashedPairHulls(const CEntitySlot *b, const CCarObject *objA, void *hullB, int hullA)
{
    CMatrix tmp = b->model->operator*(*(const CMatrix *)((char *)objA + 0x70));
    CMatrix m;
    for (unsigned i = 0; i < 4; ++i)
        *(__m128 *)&m.row[i] = *(__m128 *)&tmp.row[i];
    return CrashedHullTest(&m, hullB, hullA);
}

// A racer's slot (kinds 0 to 2). Must take the slot, not the type.
static __forceinline bool SlotIsRacer(const CEntitySlot *s)
{
    return s->type == 2 || s->type == 0 || s->type == 1;
}

// operator* is called out of line in the game.
#pragma inline_depth(1)
// FUNCTION: 0x00113890
// A car touches a crash prop (slot b): when their boxes meet, a racer gets it scored, and if 0x114730 takes the hit the
// contact response 0x113960 runs.
void __stdcall CarPropResponse(void *world, CSlotContact *pair)
{
    CONV_STACK(pair);
    CCarObject *objA = pair->a->obj;
    CEntitySlot *const *slots = &pair->a;       // the pair's two slots as an array: a, b; must stay
    int hullA = *(int *)((char *)slots[0] + 8);
    void *hullB = *(void **)((char *)slots[1] + 8);
    if (CrashedPairHulls(slots[1], objA, hullB, hullA)) {
        if (SlotIsRacer(pair->a))
            HandlePropHit(&objA->racer->progress);
        if (DynamisePropBody(world, pair->b)) {
            if (pair->a->type < 8) {
                SContactWorld w = { world };
                BodyBodyResponse(w, pair);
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
    // slot 25 (CB3StageLogic::OnRaceCarCollision): a car-vs-car contact of kind 1 (plain bump), 3/5 (light/hard side
    // swipe), 4/6 (light/hard rear shunt) by `attacker` on `victim`; returns whether the mode took it (0x1121F0).
    virtual bool CarContact(int kind, void *attacker, void *victim, float strength);
};
#undef TRAF_DUMMY_VSLOT

#define g_currentTask IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370

// The ends of a traffic car's core segment along its length: its box pulled in by the radius (box[0]). They must be
// called again for each component (0x1130FC, 0x113115).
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

// FUNCTION: 0x00112e70 ?VehicleTrafficResponse@@
// A racer's car (slot a, kinds 0/1/2/4) against a traffic car (slot b, kind 3). Contacts from the hull pair as for
// HandleCarContact; a crash is allowed when g_collideTable says so and the traffic car is not flagged (+0x174 & 8).
// A car not already crashed (+0x210) is first tested in 2D: the segment along its length against the traffic car's
// (SegmentSegmentDistance); if they overlap the contact normal is that separation, and a hit slower than
// car+0x1534 x 75 mph is a bounce (positional push-out at +0x130, a capped impulse, rules slot 21); otherwise the
// crash path: start the car's crash (0x10DCA0 for a racer, 0x10E580 for another car), log the pair (0x114910),
// mark the traffic car hit and run the crashed-pair response 0x113960.
void __stdcall VehicleTrafficResponse(void *world, CSlotContact *pair)
{
    CTrafficHitRules *rules = *(CTrafficHitRules **)((char *)g_currentTask + 0x1B8);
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
        const CMatrix *mb = slotB->model;       // must be read here (0x11309E)
        pb.y = f * m->row[2].z;
        pb.y += m->row[3].z;
        CVec2 *end = &qa;
        end->x = BoxRear(slotB) * mb->row[2].x + mb->row[3].x;
        end->y = BoxRear(slotB) * mb->row[2].z + mb->row[3].z;
        end = &qb;
        end->x = BoxFront(slotB) * mb->row[2].x + mb->row[3].x;
        const CMatrix *&modelB = slotB->model;  // must be read again, through a reference (0x113153)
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
            if (g_game.IsCrashMode()) {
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
                float overlap = 0.0f - sep;     // must be a local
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
            goto check;     // the two arms must share this test (0x11350D)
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
        CrashStartCall(g_crashActionDirector, (CSlotCar *)car, *(signed char *)(TrafAt<char *>(car, 0x13F4) + 0x19BC),
                    (int)*(CSlotContact *MATCH_VOLATILE *)&pair, (int)&info);
    } else {
        StartTrafficCrashing((CRecordTable *)g_crashActionDirector, (ICrashSlotOwner *)car, TrafAt<signed char>(car, 0x218));
    }
    ((CEntityTable *)world)->CrashTrafficBody(slotB, playerSlot, TrafAt<signed char>(car, 0x218), 1, 1, 1);
    TrafAt<char>((char *)objRef, 0x211) = 1;
    SContactWorld w = { world };
    // ONLY-MATCHING: `pair` is read as volatile here and in the CrashStartCall, to load the parameter again
    // (0x113553, 0x1135BA).
    BodyBodyResponse(w, *(CSlotContact *MATCH_VOLATILE *)&pair);
}

#include "vehicle/collisionhull.h"
#include "audio/sfxplayer.h"
// Tuning floats 0x1121F0 reads.
extern float g_carCarRestitution;       // 0x003EBE3C 0.1: e of the two-body impulse
extern float g_carCarCrashMph;          // 0x003EBE4C 150: closing mph above which the collide table may crash a car
extern float g_carCarSwipeMphBase;      // 0x003EBE5C 30
extern float g_carCarRearMphBase;       // 0x003EBE60 20
extern float g_carCarSwipeMphRange;     // 0x003EBE64 20
extern float g_carCarRearMphRange;      // 0x003EBE68 50
extern float g_carCarLightFraction;     // 0x003EBE80 0.3: strengths up to this are the light kinds (3/4)
extern const float g_k3B1B68;           // 0x003B1B68 17.8816f (40 mph in m/s)

// Where `p` lies along each car's length, 0 (rear, +0x1E8) to 1 (front, +0x1D8).
// Both cars must be worked out together, step by step, in this order.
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
    float lenA = dirA.Dot(dirA);            // the length must come first
    float numA = dA.Dot(dirA);
    float lenB = dirB.Dot(dirB);
    float numB = dB.Dot(dirB);
    tA = ClampF(numA / lenA, 0.0f, 1.0f);
    tB = ClampF(numB / lenB, 0.0f, 1.0f);
}

// Tells the mode of a contact by `x` on `y` and, if it takes it, marks the side each car was hit on.
// aOnB: x is car A. The flag must be a constant at the calls, the kinds must be two calls, and the side an int.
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

// The rear shunt of RaceCarRaceCarResponse (`aOnB` = car A's nose on car B's tail, else B on A).
// `took` is the caller's flag for the mode's answer; it must be the caller's variable.
static __forceinline void RearShunt(CTrafficHitRules *rules, CSlotContact *pair, char *carA, char *carB, bool aOnB, float mph,
                                    float side, float spdA, float spdB, bool &took)
{
    if (!(mph > g_carCarRearMphBase))       // must stay !(a > b), as in the next test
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
        g_sfx.PlayShuntAtCar((CCarEntity *)carB, (CCarEntity *)carA);
    }
    if (!took)
        return;
    pair->pad2D[0] = 2;
    int v = aOnB ? (0.0f > side) : (side > 0.0f);
    TrafAt<char>(y, 0x153C) = (char)v;
    if (light)
        TrafAt<bool>(x, 0x153C) = (char)v != 1;
}

// FUNCTION: 0x001121f0 ?RaceCarRaceCarResponse@@YGXPAUCSlotContact@@@Z
// Plain car-vs-car contact (neither car crashed). Hull pair contacts (SetupPair); the cars are pushed apart in
// the ground plane by mass; the two-body impulse (0x10F8D0) and a side push scaled by each car's spin (+0x1408)
// are applied. Above 150 mph closing speed the collide table may start a crash of either car (0x10DCA0; the
// second car gets the reversed contact). Then the contact is classified for the mode (slot 25): nose on tail is
// a rear shunt (4 light / 6 hard, the hard one with a sound cue), otherwise a side swipe (3 light / 5 hard)
// when fast enough for the heading difference; the attacker is the car behind unless the other is 40 mph faster.
void __stdcall RaceCarRaceCarResponse(CSlotContact *pair)
{
    char *carA = (char *)pair->a->obj;
    char *carB = (char *)pair->b->obj;
    // Tuning values of this function alone; keep their order.
    static float g_carCarPushScale = 20.0f;     // 0x0041A4D0
    static float g_carCarSwipeAngle = 40.0f;    // 0x0041A4CC heading difference (degrees) for the low threshold
    static float g_carCarSwipeMphLow = 20.0f;   // 0x0041A4C8
    static float g_carCarSwipeMph = 35.0f;      // 0x0041A4C4 any side contact faster than this counts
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
        dA = Vec4Sub(dA, dB);               // from here on the total push; must reuse dA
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
    float j = ContactImpulse2((CImpactBody *)carA, (CImpactBody *)carB, &pair->point, &pair->point, &rel, &pair->normal,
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
            CrashStartCall(g_crashActionDirector, (CSlotCar *)carA, *(signed char *)(TrafAt<char *>(carA, 0x13F4) + 0x19BC), (int)pair, 0);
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
            CrashStartCall(g_crashActionDirector, (CSlotCar *)carB, slot, (int)&rev, 0);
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
    // A's nose on B's tail, B's nose on A's tail, or else a side swipe.
    if (Abs(1.0f - tA) <= eps && Abs(0.0f - tB) <= eps) {
        RearShunt(rules, pair, carA, carB, true, mph, side, spdA, spdB, hit);
        return;
    }
    if (Abs(1.0f - tB) <= eps && Abs(0.0f - tA) <= eps) {
        RearShunt(rules, pair, carA, carB, false, mph, side, spdA, spdB, hit);
        return;
    }
    CVec4 fA(TrafAt<CMatrix *>(carA, 0x204)->row[2].v);     // fA and fB must be copied through `.v`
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
    static float s_swipeSpeedGap = g_k3B1B68;   // 0x754B88 (its guard: 0x754B8C), 17.8816 m/s = 40 mph
    float s = (mph - g_carCarSwipeMphBase) / g_carCarSwipeMphRange;
    if (s > 1.0f)
        s = 1.0f;
    if (s <= g_carCarLightFraction) {
        light = true;
        if (s > 0.0f)
            s /= g_carCarLightFraction;
    }
    // aAhead: the contact lies further forward on A than on B, so A is the car behind. Both flags, and the last arm
    // that is never reached, must stay.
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

#include "vehicle/collisionhull.h"
#include "audio/sfxplayer.h"
#include "app/appstate.h"                // g_app.debug.b13 (0x4A52B3, set at boot by 0x116080): the box-box test for two type-1 cars
#include "vehicle/debugdisplay.h"
extern float g_crashPairRestitution;    // 0x004A1D98 (0.0): e of the crashed-pair impulse
extern float g_crashPairCrashDepth;     // 0x003EBE50 5000: impulse above which a racer hitting a wreck crashes too
extern float g_crashPairCrashDepthRacer; // 0x003EBE54 2500: the same against a racer's wreck
extern float g_crashPairTakedownGap;    // 0x003EBE7C 1.5 s since the last takedown/slam of that pair

// The type-6 car object (vtable slot 2: told which racer's wreck hit it).
struct CCrashPairType6
{
    virtual void s0();
    virtual void s1();
    virtual void HitByWreck(int racerSlot, int zero);  // slot 2
};

// 0x113960 and 0x111CD0 must call Normalise (0x11640), the negation (0x11570), operator= (0x116A0), operator-=,
// operator*=(float), IsNearZero and CanCollide (0x10FC30) instead of expanding them; these wrappers see to that (plain
// inline, not __forceinline).
static inline void SlotNormalise(CVec4 *d)
{
    d->Normalise();
}

// d = s with operator= as a call; for `d = -s` 0x113960 must write the negation itself, at the call.
#pragma inline_depth(0)
static __forceinline void SlotAssign(CVec4 &d, const CVec4 &s)
{
    d = s;
}
#pragma inline_depth()

// The kind test of CrashKindIsLow (0x10C550: kinds 0, 1 and 2), as 0x113960 expands it. Must take a pointer.
static inline bool SlotKindIsLow(const unsigned char *kind)
{
    return *kind == 2 || *kind == 0 || *kind == 1;
}

// FUNCTION: 0x00113960 ?BodyBodyResponse@@
// Contact response for a pair with at least one crashed car (and for car pairs that are not two plain racers).
// Contacts come from the box-box test 0x108EF0 when both are type-1 objects (+0x20C) and g_app.debug.b13 is
// set, else from the hull pair (SetupPair). The cars are pushed apart by mass (a car of collide kind 2 does not
// move; a towing car moves with its tow), the normal is bent towards the closing velocity, and the two-body
// impulse (0x10F8D0) is applied as a force. A racer still driving whose impulse exceeds 5000 (2500 against a
// racer's wreck) is crashed too (0x10DCA0) unless the collide table, a flagged traffic car or the 1.5 s
// takedown gap forbid it. Type-6 objects are told when a wreck hits them.
void __stdcall BodyBodyResponse(SContactWorld world, CSlotContact *pair)
{
    static float g_crashPairNormalBlend = -0.9f;    // 0x0041A4C0: the normal is bent towards the closing velocity by this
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
    if (g_app.debug.b13 && TrafAt<char>(carA, 0x20C) == 1 && TrafAt<char>(carB, 0x20C) == 1) {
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
            pair->hit = BodiesTouch(boxA, matA, (int)boxB, matB, (const CMatrix *)(carB + 0x70), &depth, &pt, &dir);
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
            float r;                    // car A's share of the mass (one variable for the three arms)
            pair->RemoveSurfacePart(&dA, &dB);
            // The tow pointers must be read again after the stores to +0x130, hence _mm_store_ps.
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
        float j = ContactImpulse2((CImpactBody *)carA, (CImpactBody *)carB, &ptA, &ptB, &rel, &n, g_crashPairRestitution, &imp);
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
            CrashStartCall(g_crashActionDirector, (CSlotCar *)pair->a->obj, TrafAt<signed char>(sb->obj, 0x218), (int)pair, (int)infoPtr);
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
// flag byte at +0x1353 (bit 2 is probably set while the car is wrecked or being towed).
struct CSlotCarFlags
{
    char        pad000[0x20E];
    char        m_atRest;                  // +0x20E
    char        pad20F[0x216 - 0x20F];
    signed char m_streamSection;                  // +0x216 -1 = none
    char        pad217[0x1353 - 0x217];
    char        m_1353;                 // +0x1353
};

// What 0x114270 reads of a slot: the model matrix (+4) and the local bounding box (+8: two opposite corners).
struct CSlotBoundsView
{
    char           pad00[4];
    const CMatrix *m_model;             // +0x04
    const CVec4   *m_box;               // +0x08 (for cars [0] is the maximum, [1] the minimum, see BoxRear)
};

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
    // The six column products: (min*, za) = column * lo, (max*, zb) = column * hi. Do not rename them: their names
    // decide their places on the stack.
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
    slot->minX = minX.x + minX.y + minX.z;
    slot->maxX = maxX.x + maxX.y + maxX.z;
    slot->f14 = minY.x + minY.y + minY.z;
    slot->f24 = maxY.x + maxY.y + maxY.z;
    slot->minZ = minZ.x + minZ.y + minZ.z;
    slot->maxZ = maxZ.x + maxZ.y + maxZ.z;
    CVec4 *lowCorner = (CVec4 *) & slot->minX;
    CVec4 *highCorner = (CVec4 *) & slot->maxX;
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
    if (slotA->IsCar() && ((CSlotCarFlags *)slotA->obj)->m_atRest == 1 && slotB->IsCar() && ((CSlotCarFlags *)slotB->obj)->m_atRest == 1)
        return false;
    if (slotA->IsPlainCar() && (((CSlotCarFlags *)slotA->obj)->m_1353 & 4))
        return false;
    if (slotB->IsPlainCar() && (((CSlotCarFlags *)slotB->obj)->m_1353 & 4))
        return false;
    if (slotA->type == 5 && slotB->type == 3)
        return false;
    if (slotB->type == 5 && slotA->type == 3)
        return false;
    if (slotA->IsCar() && ((CSlotCarFlags *)slotA->obj)->m_streamSection == -1)
        return false;
    if (slotB->IsCar() && ((CSlotCarFlags *)slotB->obj)->m_streamSection == -1)
        return false;
    return true;
}

// FUNCTION: 0x00114730
// Gives the slot a crash-effect object: the first free one of the 16 (marked in the 64-bit mask), else the
// oldest stealable one, whose slot is freed (kind 8) and whose cue handle (in the SCueTable 0x737680) is reused.
bool DynamisePropBody(void *world, CEntitySlot *slot)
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
            if (p->m_cueFlags && !p->m_crashed && p->m_endTime < best) {
                best = p->m_endTime;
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
        unsigned *owned = ((CCrashObj *)((char *)world + 0xC4380))[pick].m_cueFlags;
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
    char     m_crashed;                     // +0x210 in use
    char     pad211[0x2424 - 0x211];
    CPoolCar *m_towPartner;                   // +0x2424 partner car (a pair of linked crash records)
    char     m_isTrailer;                    // +0x2428 1 = trailing partner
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
    void         *m_leader;                // +0x10C linked crash record (towed)
    void         *m_trailer;                // +0x110 linked crash record (towing)
    CTrafficCar  *m_route;                // +0x114 traffic route
    int           m_link;                // +0x118
    float         m_linkDist;                // +0x11C
    char          pad120[0x174 - 0x120];
    unsigned char m_flags;                // +0x174
    char          pad175[0x17A - 0x175];
    unsigned char m_17A;                // +0x17A
};
// CTrafficCar::Reset (0x1A0940) expanded here, the same as trafficmodels.cpp's ResetCarFields.
static __forceinline void ResetRouteFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->gapTable = 0;
    c->gapTableSlot = 0xFF;
    c->path = 0xFF;
    c->behind = 0xFF;
    c->ahead = 0xFF;
    c->speedMps = 0.0f;
    c->laneSpeed = 0.0f;
    c->gapAhead = 0.0f;
    c->pathParam = 0.0f;
    c->laneOffset = 0.0f;
    c->stepLength = 0.0f;
    c->panicSpeedChange = 0.0f;
    c->frontZ = 5.0f;
    c->rearZ = -5.0f;
    c->m_flags = flags;
    c->driverIndex = 0xFF;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->followDistance = 5.0f;
    c->type = 0;
    c->speedChange = 0.0f;
    c->m_owner = 0xFF;
    c->m_24 = 0.0f;
    c->exitSide = 0;
    c->m_48 = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}
struct CTrafficAudioCar;
struct CTrafficAudioParams;
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params);    // 0x00134ED0
CVehicleStats g_vehicleStats[12];                        // 0x00479560
#define g_vehicleStatsBytes IN_OBJECT(g_vehicleStats, 0, char (*)[])  // 0x00479560 g_vehicleStats (0xB0-byte records)

// FUNCTION: 0x00120ba0
// Turns a free pool car into the crashed copy of `old` (a traffic car hit by a racer): copies its snapshot
// (0x120EC0 into +0x1360), the definition's part matrices (def +0xD00 -> +0x1560, def +0xB80 -> +0x13E0, with the
// part masses at +0x18B0), binds it (0x122830 sets +0x204 to the snapshot's matrix), copies the matrix to the world
// and previous-frame matrices, the audio record, the inertia box (0x109BB0), and the speed/velocity along +Z.
bool __stdcall InitCrashRecord(CPoolCar *carp, void *oldp, int racerPoolSlot)
{
    // The parameter must be cast at each use (CAR), not copied; `i` must be declared after CopySnapshot.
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
    ((CVehicle *)CAR)->BindModel(CAR + 0x1360, CAR + 0x13E0);
    CMatrix *snap = (CMatrix *)(CAR + 0x1360);
    **(CMatrix **)(CAR + 0x204) = *snap;
    *(CMatrix *)(CAR + 0x70) = *snap;
    NormaliseLook((CMatrix *)(CAR + 0x70));
    SetTrafficAudioParams((CTrafficAudioCar *)CAR,
                          (const CTrafficAudioParams *)(g_vehicleStatsBytes + (unsigned char)old[0x176] * 0xB0));
    ((CVehicle *)CAR)->SetRealisticMomentsOfInertia();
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

// CrashTrafficBody must call ReleaseCar (0x1A3970) through this helper, or that function and RemoveTrafficVehicle (0x111680) change.
static __forceinline void SlotReleaseCar(COldCarView *old) { g_trafficSystem.ReleaseCar((CB3TrafficVehicle *)old, true); }

// FUNCTION: 0x00114910 ?CrashTrafficBody@CEntityTable@@QAEXPAUCEntitySlot@@HHHHH@Z
// Turns the traffic car of slot `other` into a crashed one: a free pool car becomes its copy (0x120BA0) and takes the
// slot (kind 4), started as racer `racerSlot`'s crash (0x10E580). `b` and `c`: do the same to the car it tows / is towed
// by, and link the two copies. Then the traffic car leaves its route and is given back to the traffic system.
void CEntityTable::CrashTrafficBody(CEntitySlot *other, int racerPoolSlot, int racerSlot, int a, int b, int c)
{
    COldCarView *old = (COldCarView *)other->obj;
    CCarPoolView *t = (CCarPoolView *)this;
    other->type = 4;
    int i = 0;
    for (; i < 0x40; i++) {
        if (!t->m_pool[i].m_crashed)
            break;
    }
    t->m_cars[t->m_numCars] = &t->m_pool[i];
    other->obj = (CCarObject *)t->m_cars[t->m_numCars];
    InitCrashRecord(t->m_cars[t->m_numCars], old, racerPoolSlot);
    StartTrafficCrashing((CRecordTable *)g_crashActionDirector, (ICrashSlotOwner *)t->m_cars[t->m_numCars], racerSlot);
    other->model = ((CSlotCarState *)t->m_cars[t->m_numCars])->m_matrix;
    ((CSlotBoundsView *)other)->m_box = (CVec4 *)((char *)t->m_cars[t->m_numCars] + 0x1D0);
    t->m_numCars++;
    if (g_session) {
        CRaceHost *host = ((CSessionHostView *)g_session)->m_host;
        if (host && (host->Mode() == 6 || host->Kind() == 3 || host->Kind() == 4 || host->Kind() == 5))
            BreakerAddTracked(&g_breakerState, (char *)other->obj, (char *)old, *(bool *)&a);
    }
    if ((char)c && old->m_trailer) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == 3 && slots[j].obj == old->m_trailer)
                break;
        }
        CrashTrafficBody(&slots[j], racerPoolSlot, racerSlot, a, 0, 1);
        CPoolCar *p = (CPoolCar *)slots[j].obj;
        CPoolCar *mine = (CPoolCar *)other->obj;
        p->m_isTrailer = 1;
        p->m_towPartner = mine;
        mine->m_isTrailer = 0;
        mine->m_towPartner = p;
    }
    if ((char)b && old->m_leader) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == 3 && slots[j].obj == old->m_leader)
                break;
        }
        CrashTrafficBody(&slots[j], racerPoolSlot, racerSlot, a, 1, 0);
        CPoolCar *p = (CPoolCar *)slots[j].obj;
        CPoolCar *mine = (CPoolCar *)other->obj;
        mine->m_isTrailer = 1;
        mine->m_towPartner = p;
        p->m_isTrailer = 0;
        p->m_towPartner = mine;
    }
    old->m_flags |= 2;
    if (g_trafficFrozen)
        return;
    old->m_17A |= 1;
    if (old->m_route) {
        old->m_route->Unlink();
        ((CTrafficRoute *)old->m_route)->Clear();
        CTrafficCar *route = old->m_route;
        ResetRouteFields(route);
        route->behind = g_trafficSystem.m_routeCursor->index;
        g_trafficSystem.m_routeCursor = route;
        ClearSlotBit(g_trafficSystem.m_freeRoutes, route->index);
        route->m_flags &= ~CARFLAG_FREE;
        old->m_route = 0;
    }
    if (old->m_link) {
        old->m_link = 0;
        old->m_linkDist = -1.0f;
    }
    if (g_trafficFrozen) {
        if (old->m_trailer)
            ((CB3TrafficVehicle *)old->m_trailer)->Remove();
    } else if (old->m_trailer && !(old->m_flags & 2)) {
        ((CB3TrafficVehicle *)old->m_trailer)->Remove();
    }
    SlotReleaseCar(old);
    old->m_flags = 0;
}

// FUNCTION: 0x00114d10
// Releases every car of racer `racerIndex` from the session host, then (when the host is still active for that
// racer) resets the racer's cars in the entity table: the crash kinds are reset and flagged dirty, a plain car is
// moved far off the track, anything else is just reset; finally the host re-attaches the released cars.
void __stdcall ClearCrashingBodies(CEntityTable *table, int racerIndex)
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
                        SetCarMatrix((CB3CollidingBody *)car, ((CSlotCarState *)car)->m_matrix);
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
// Lists for every racer the tracked objects within 16 m, at most 16 of them.
void BuildNearLists(CProximityTable *table)
{
    int racers = g_raceState.numRacers;
    for (int i = 0; i < racers; i++) {
        table->count[i] = 0;
        for (int j = 0; j < table->objectCount; j++) {
            CVec4 diff = Vec4Sub(table->slots[i].model->row[3], table->objects[j]->model->row[3]);
            float d = LengthSq(diff);
            if (d < krNearContactSq && table->count[i] < 16) {
                ((unsigned char *)table->list)[i * 16 + table->count[i]] = (unsigned char)j;
                table->count[i]++;
            }
        }
    }
}

// Length, Normalise, operator-, operator*= and IsNearZero must stay calls here (hence inline_depth(0)), so the dot
// product and the scaled subtraction are written out, each in its own block.
#pragma inline_depth(0)
// FUNCTION: 0x00114F30
// For each car in the contact whose surface flag is set, removes the part of its vector that points into the surface
// normal (+0x170, dot < -0.1), keeping the vector's length; if nothing is left, uses the car's reversed velocity.
void CSlotContact::RemoveSurfacePart(CVec4 *vecA, CVec4 *vecB)
{
    float dot, length;
    CCarView *carA = (CCarView *)a->obj;
    CCarView *carB = (CCarView *)b->obj;
    if (carA->m_touching && !IsNearZero(*vecA)) {
        CVec4 dir;
        dir.v = vecA->v;
        CVec4 normal;
        normal.v = carA->m_contactNormal.v;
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
    if (carB->m_touching && !IsNearZero(*vecB)) {
        CVec4 dir;
        dir.v = vecB->v;
        CVec4 normal;
        normal.v = carB->m_contactNormal.v;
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

// ---- 0x00115130 DoCrashBreakerBlast: the shock wave of a crashing car --------------------------------------------------
#include "core/random.h"
#include "audio/sound3d.h"
#include "camera/cartables.h"
#include "debug/entitymgr.h"
// This function's own partial layouts of the car, the entity table and its pools.
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
struct SBlastRacerId { char pad000[0x1970]; CgsID m_id; };                  // +0x1970
// A body the wave pushes: crash-effect pool objects (0x780 bytes) and manager objects (0x4E0 bytes).
struct SBlastObj
{
    char    pad000[0x1CC];
    float   m_boundRadius;                      // +0x1CC spin scale
    char    pad1D0[0x1F0 - 0x1D0];
    float   m_mass;                      // +0x1F0 mass
    char    pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x20E - 0x208];
    bool    m_atRest;                      // +0x20E
};
struct SBlastObjA : SBlastObj { char tail[0x4E0 - sizeof(SBlastObj)]; };
struct SBlastObjB : SBlastObj { char tail[0x780 - sizeof(SBlastObj)]; };
typedef char CheckSize_SBlastObjA[sizeof(SBlastObjA) == 0x4E0 ? 1 : -1];
typedef char CheckSize_SBlastObjB[sizeof(SBlastObjB) == 0x780 ? 1 : -1];
struct SBlastCar
{
    char           pad000[0x1F0];
    float          m_mass;               // +0x1F0 mass
    char           pad1F4[0x204 - 0x1F4];
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0x215 - 0x208];
    unsigned char  m_driverKind;               // +0x215 kind
    char           pad216[0xCC4 - 0x216];
    CPartState    *m_damage;            // +0xCC4
    char           padCC8[0x13F4 - 0xCC8];
    SBlastRacerId *m_racer;             // +0x13F4
    char           pad13F8[0x2429 - 0x13F8];
    unsigned char  m_2429;
    unsigned char  m_trafficIndex;

    const CMatrix &Matrix() const { return *m_matrix; }     // must be used in 0x115130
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
#define g_blastMgr (*(SMgrBlast *)&g_carMgr)    // the manager object 0x0064B310 under this file's view
struct SBlastTune { float force; float range; };
extern SBlastTune g_blastTable[];       // 0x005A8D18 per car index: force, range
extern float g_blastRangeB;             // 0x003EBE84 20
extern float g_blastRangeA;             // 0x003EBE88 30
extern float g_blastForceB;             // 0x003EBE8C 2
extern float g_blastForceA;             // 0x003EBE90 3
extern int   g_blastDirs;               // 0x003EBE94 6
#include "core/vec4init.h"
extern const CVec4F kPartAxisX;  // 0x0040ADE0 (1,0,0,0)
extern float g_blastDebrisScale;        // 0x003EBE98 35
extern float g_blastSpinScale;          // 0x003EBE9C 0.35
struct CSlotCar;

// One manager or crash-pool object inside the radius: a random push, applied with ApplyForce.
// d (the push direction) and rv (the random offset) must be DoCrashBreakerBlast's own locals.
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
        float f = o->m_mass * fall;
        f *= g_blastDebrisScale;
        d *= f;
        CRandom *rng = (CRandom *)g_crashActionDirector;
        float rx = (float)(unsigned)rng->Int() * g_breakerRandScale;
        rx -= 0.5f;
        rv.x = rx;
        rv.y = 0.5f * ((float)(unsigned)rng->Int() * g_breakerRandScale);
        rv.z = (float)(unsigned)rng->Int() * g_breakerRandScale - 0.5f;
        rv.Normalise();
        float t = (float)(unsigned)rng->Int() * g_breakerRandScale;
        float spin = o->m_boundRadius;              // must be a local
        t = t * g_blastSpinScale * spin;
        rv *= t;
        CVec4 at =o->m_matrix->row[3];
        CVec4 p;
        p.v = _mm_add_ps(at.v, rv.v);
        ((CCarEntity *)o)->ApplyForce(d, p);
        o->m_atRest = false;
    }
}

// DoCrashBreakerBlast must call 0x111750 through this helper.
inline void BlastHitCar(SBlastCar *car, CCarMgr *mgr, CB3TrafficVehicle *drv)
{
    InduceTrafficVehicleCrash(mgr, (CRacer *)drv, (CRacer *)car, 1);
}

// A car's shock-wave radius and force from the table. Each must look the car up itself.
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

// FUNCTION: 0x00115130 DoCrashBreakerBlast
// The shock wave of a crash: crashes nearby traffic and pushes the crashed cars, manager objects and crash-pool objects
// around the car; the four nearest racers' wrecks also get a part target. Every local here must stay as it is (also
// `dist` in the traffic loop): any edit above the two pool loops can change their code.
void __stdcall DoCrashBreakerBlast(CCarMgr *mgrIn, CCarView *carIn, bool wide, bool narrow)
{
    SMgrBlast *mgr = (SMgrBlast *)mgrIn;
    CVec4 myPos = ((SBlastCar *)carIn)->Matrix().row[3];
    CVec4 d, rv;                           // push direction (cars and pools) and random offset (pools), see BlastObject
    int nearCount = 0;
    if (((SBlastCar *)carIn)->m_driverKind == 4) {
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
        carIn->HitAllSides();
    for (int ti = 0; ti < 254; ti++) {
        CB3TrafficVehicle *drv = &g_trafficDrivers[ti];
        if (1 & drv->m_flags) {
            if (!(drv->m_flags & 2)) {
                CVec4 dt;
                dt.v = _mm_sub_ps(drv->m_matrix.row[3].v, myPos.v);
                {
                    float dist = dt.Length();
                    if (range > dist)
                        BlastHitCar((SBlastCar *)carIn, mgrIn, drv);
                }
            }
        }
    }
    float nd[4];
    SBlastCar *nc[4];
    for (int i = 0; i < mgr->m_carCount; i++) {
        SBlastCar *c = mgr->m_cars[i];
        CVec4 pos = c->Matrix().row[3];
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
            float f = 1600.0f * (force * (fall / c->m_mass));
            ((CSlotCar *)c)->FireAirRamWithDirection(0x10, f, &d);
            int dir = i % g_blastDirs;
            switch (dir) {
            case 0: {
                CVec4 v; v.v = kPartAxisY.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(1, f, &v);
                break;
            }
            case 1: {
                CVec4 kickB; kickB.v = kPartAxisY.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(8, f, &kickB);
                break;
            }
            case 2: {
                CVec4 v; v.v = kPartAxisX.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(0x20, f, &v);
                break;
            }
            case 3: {
                CVec4 v; v.v = kPartAxisX.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(0x40, f, &v);
                break;
            }
            case 4: {
                CVec4 kickE; kickE.v = kPartAxisY.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(4, f, &kickE);
                break;
            }
            case 5: {
                CVec4 v; v.v = kPartAxisX.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(0x40, f, &v);
                break;
            }
            default: {
                CVec4 kickD; kickD.v = kPartAxisY.v;
                ((CSlotCar *)c)->FireAirRamWithDirection(2, f, &kickD);
                break;
            }
            }
            CPartState *parts = c->m_damage;
            parts->m_mode = 2;
            parts->m_flags |= 1;
            ((CCarView *)c)->DetachAll(true);
            if (g_trafficCarIds[c->m_trafficIndex] == 0x77042838671E0800ULL && range * 0.5f > dist) {
                SetPartTarget((const CPartVec3 *)&c->Matrix().row[3], (CVehicle *)c);
                ((CCarView *)c)->HitAllSides();
            } else if ((1 << c->m_driverKind) & 2) {
                if (limit > dist) {
                    int n = nearCount;
                    if (n < 4)
                        nearCount = ++n;
                    // The original's own bug, kept: it compares with entry k itself (0x1156B0), not with the one
                    // before it. While the list grows, that entry is the new slot, so what it holds there decides
                    // how far the car moves up.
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
    // The pool loops must name the manager object itself, not the parameter.
    for (int i = 0; i < 64; i++) {
        SBlastObjA *o = &g_blastMgr.m_objs[i];
        if (((1ULL << i) & g_blastMgr.m_used) != 0 && o)
            BlastObject(o, myPos, range, d, rv);
    }
    for (int i = 0; i < 32; i++) {
        SBlastObjB *o = &g_blastMgr.m_crash[i];
        if (((1ULL << i) & g_blastMgr.m_usedCrash) != 0 && o)
            BlastObject(o, myPos, range, d, rv);
    }
    SetPartTarget((const CPartVec3 *)&((SBlastCar *)carIn)->Matrix().row[3], (CVehicle *)carIn);
    while (nearCount) {
        SBlastCar *c = nc[--nearCount];
        c->m_damage->m_dirty |= 0xF0;
        c->m_damage->m_flags |= 0x10;
        const CPartVec3 *src = (const CPartVec3 *)&c->Matrix().row[3];
        CPartVec3 *dst = &c->m_damage->m_target;
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        c->m_damage->m_targetTime = g_worldTime;
    }
}

// IsCar and IsPlainCar (0x10FB20 / 0x10FB50) for the places in 0x111CD0 where they are expanded. They must take the slot,
// not its type.
static __forceinline bool SlotIsCar(const CEntitySlot *s)
{
    return s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4 || s->type == 6 || s->type == 7;
}
static __forceinline bool SlotIsPlain(const CEntitySlot *s)
{
    return s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4;
}
// IsCar where it must be a call (0x10FB20).
#pragma inline_depth(0)
static __forceinline bool SlotIsCarCall(const CEntitySlot *s) { return s->IsCar(); }
#pragma inline_depth()
static __forceinline void SwapSlots(CSlotContact *c)
{
    CEntitySlot *t = c->a;
    c->a = c->b;
    c->b = t;
}

// 0x0012FA40 (partdamage.cpp): applies one hit to a car's parts.
void __stdcall ImpactVehicleDeform(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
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

// 0x111CD0 must call these two functions through wrappers.
static __forceinline void CallClearTowing(CCarView *car, bool replay, CCarDamageView *dmg, char *player)
{
    car->ClearTowing(replay, dmg, player);
}

static __forceinline void CrashedPairCall(void *world, CSlotContact *pair)
{
    CarPropResponse(world, pair);
}

#pragma inline_depth(1)
// FUNCTION: 0x00111CD0 CollideAndRespond
// Classifies a contact between two entity slots (cars, crashed traffic, props), runs the handler for that pair and, for
// two crashed cars, applies the hit to the parts of both and tells the breaker scorer (in a network replay only).
// The slots, their types and the cars must be read again at every use, not kept in locals.
void CSlotContact::CollideAndRespond(void *world)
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
            VehicleTrafficResponse(world, this);
        else
            HandleCarContact(world, this);
    } else if (SlotIsRacer(a) && SlotIsRacer(b)) {
        if (!*((char *)a->obj + 0x210) && !*((char *)b->obj + 0x210)) {
            RaceCarRaceCarResponse(this);
        } else {
            if (!*((char *)b->obj + 0x210))
                SwapSlots(this);
            SContactWorld w = { world };
            BodyBodyResponse(w, this);
        }
    } else if ((SlotIsCarCall(a) && b->type == 5) || (SlotIsCarCall(b) && a->type == 5)) {
        if (a->type == 5)
            SwapSlots(this);
        CrashedPairCall(world, this);
    } else if (SlotIsCarCall(a) && SlotIsCarCall(b)) {
        if (CrashKindIsLow((const unsigned char *)b))
            SwapSlots(this);
        SContactWorld w = { world };
        BodyBodyResponse(w, this);
    }
    if (!hit)
        return;
    if (!SlotIsPlain(a) || !b->IsPlainCar())
        return;
    if (!*((char *)a->obj + 0x210) || !*((char *)b->obj + 0x210))
        return;
    bool replay = g_game.IsCrashMode();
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
            CallClearTowing(carA, replay, dmgA, (char *)b->obj);
        else
            CallClearTowing(carA, replay, dmgA, 0);
    } else {
        owner = *(CgsID *)(*(char **)((char *)carA + 0x13F4) + 0x1970);
        cval = 1;
    }
    if (scoreHeat)
        heat = *(float *)((char *)dmgA + 0x370);
    ImpactVehicleDeform(dmgA, cval, (char *)dmgA + 0x300, carA, def, owner, a->type, 0, &point, &dir, depth, 0);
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
            CallClearTowing(carB, replay, dmgB, (char *)a->obj);
        else
            CallClearTowing(carB, replay, dmgB, 0);
    } else {
        owner = *(CgsID *)(*(char **)((char *)carB + 0x13F4) + 0x1970);
        cval = 1;
    }
    if (scoreHeat)
        heat = *(float *)((char *)dmgB + 0x370);
    ImpactVehicleDeform(dmgB, cval, (char *)dmgB + 0x300, carB, def, owner, b->type, 0, &point, &-dir, depth, 0);
    if (scoreHeat) {
        fB = *(float *)((char *)dmgB + 0x370) - heat;
        if (fB < 0.0f)
            fB = 0.0f;
        g_breakerState.ShareContact((char *)carA, fA, fB, (char *)carB);
    }
    HandleCrashingVehicleVehicleCollision((CRandom *)g_crashActionDirector, (SCrashHit *)this);
}
#pragma inline_depth()

// ---- 0x110AF0: the entity bank's per-frame update ----------------------------------------------------------
// Called by CB3World's update (0x1AA85A) with g_world+0x3C910.
// Refits the slot rectangles, sweeps the sorted x extents for overlapping slot pairs (at most 0x100 contacts at
// +0xE6C90), runs the cars' pre-step (vtable +0x10), the contact handlers, the near lists
// and crash-prop timers, then every pool object's update (vtable slot 0) and the debris of the crashed racers.
#include <stdlib.h>
#include "core/maths.h"
struct CCarDamageView;
struct CCarView;
struct CCarDef;
void __stdcall ImpactVehicleDeform(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);     // 0x12FA40
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b);     // 0x114610
void InitCrashSlot(CEntitySlot *slot);                                  // 0x114270

// The pool objects' per-frame update (vtable slot 0) and the cars' pre-step (slot 4).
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
    case 3: return 0;       // must be one arm for both
    default: return 0;
    }
}

// FUNCTION: 0x00110AF0 ?UpdateEntityPhysics@@YGXPAXM@Z
// The update described above.
void __stdcall UpdateEntityPhysics(void *bankp, float dt)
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
#define sweep ((SSweep *)(bank + 0xE5F0))      // must not be a local
    for (int i = 0; i < BK(int, 0x1CB74); i++) {
        SSweep *w = &sweep[i];
        CEntitySlot *s = &BANK_SLOTS[w->slot];
        if (w->isMin)
            w->xbits = *(int *)&s->minX;
        else
            w->xbits = *(int *)&s->maxX;
    }
    qsort(sweep, BK(int, 0x1CB74), 8, (int (__cdecl *)(const void *, const void *))CompareFloatsDescending);
    BK(int, 0xE9C90) = 0;
    CSlotContact *contacts = (CSlotContact *)(bank + 0xE6C90);
    for (int e = 0; e < BK(int, 0x1CB74); e++) {
        short *cur = &sweep[e].slot;
        if (sweep[e].isMin) {
            for (int k = 0; k < numActive; k++) {
                short ia = *cur, ib = active[k];
                if (BANK_SLOTS[ia].maxZ > BANK_SLOTS[ib].minZ && BANK_SLOTS[ib].maxZ > BANK_SLOTS[ia].minZ &&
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
        contacts[i].CollideAndRespond(bank);
    for (int i = 0; i < BK(int, 0xE6C80); i++)
        BK(char, 0x1DED3 + i * 0x4AD0) = 0;
    for (int i = 0; i < BK(int, 0xE6C84); i++)
        BK(char, 0x27473 + i * 0x1580) = 0;
    for (int i = 0; i < BK(int, 0xE6C88); i++)
        BK(char, 0x2DFF3 + i * 0x1560) = 0;
    for (int i = 0; i < BK(int, 0xE6C8C); i++)
        BK(char *, 0xE6B80 + i * 4)[0x1353] = 0;
    BuildNearLists((CProximityTable *)bank);
    UpdateCrashDirector((CRecordTable *)g_crashActionDirector, dt);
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
            ImpactVehicleDeform((CCarDamageView *)fx, 0xC, fx + 0x300, (CCarView *)car, *(CCarDef **)(car + 0xCC0),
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

// ==== data this file owns, in the original's order ====
int g_netStampLead8 = -1;                                // 0x003EBDC0
int g_3EBDC4 = 1;                                        // 0x003EBDC4 (nothing reads it)
extern const char *g_cadCfgPath;
const char *g_cadCfgPath = "../Export/ValueDB/Physics/cad.cfg"; // 0x003EBDC8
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
float g_3EBE58 = 800.0f;                                 // 0x003EBE58 (nothing reads it)
float g_carCarSwipeMphBase = 30.0f;                      // 0x003EBE5C
float g_carCarRearMphBase = 20.0f;                       // 0x003EBE60
float g_carCarSwipeMphRange = 20.0f;                     // 0x003EBE64
float g_carCarRearMphRange = 50.0f;                      // 0x003EBE68
float g_carTrafficImpulseScale = 100.0f;                 // 0x003EBE6C
float g_carTrafficImpulseCap = 2000.0f;                  // 0x003EBE70
float g_carTrafficDepthScale = 0.1f;                     // 0x003EBE74
float g_3EBE78 = -0.2f;                                  // 0x003EBE78 (nothing reads it)
float g_crashPairTakedownGap = 1.5f;                     // 0x003EBE7C
float g_carCarLightFraction = 0.3f;                      // 0x003EBE80
float g_blastRangeB = 20.0f;                             // 0x003EBE84
float g_blastRangeA = 30.0f;                             // 0x003EBE88
float g_blastForceB = 2.0f;                              // 0x003EBE8C
float g_blastForceA = 3.0f;                              // 0x003EBE90
int g_blastDirs = 6;                                     // 0x003EBE94
float g_blastDebrisScale = 35.0f;                        // 0x003EBE98
float g_blastSpinScale = 0.35f;                          // 0x003EBE9C
// Names for the debug menu, which the retail game does not have: nothing reads them. The surface names are the collision
// surfaces in the order of their numbers.
const char *g_surfaceNames[39] = {                       // 0x003EBEA0
    "eCS_None = 0", "eCS_RoadTarmac", "eCS_RoadConcrete", "eCS_RoadChevrons", "eCS_RoadDirt", "eCS_RoadGravel", "eCS_RoadCobbles",
    "eCS_RoadSnowyCobbles", "eCS_RoadPaving", "eCS_RoadRumbleStrip", "eCS_RoadMetalGrille", "eCS_RoadSnow", "eCS_OfflineTarmac",
    "eCS_OfflineConcrete", "eCS_OfflineDirt", "eCS_OfflineGrass", "eCS_OfflineGravel", "eCS_OfflinePavement", "eCS_OfflineSand",
    "eCS_OfflineSnow", "eCS_OfflineRumbleStrip", "eCS_WallDirtBank", "eCS_WallRailings", "eCS_WallArmco", "eCS_WallStone", "eCS_WallHedge",
    "eCS_WallWoodFence", "eCS_WallChainFence", "eCS_WallCorrMetal", "eCS_WallBillBoards", "eCS_WallBarriers", "eCS_WallTrees",
    "eCS_GameChevrons", "eCS_Invisible", "eCS_CameraCollisionOnly", "eCS_Shadow", "eCS_DriveCollideOnly", "eCS_Foliage", "eCS_CrashRamp",
};
const char *g_crashKindNames[4] = { "Head-On", "T-Bone", "Rear-Ender", "Crane-Drop" }; // 0x003EBF3C
const char *g_collisionFilterNames[4] = {                // 0x003EBF4C
    "All Collision", "Driving Collision Only", "Crashing Collision Only", "Camera Collision Only",
};
CTuningBank g_tuningBank;                                // 0x00478A50
// The three `= 0` must be written out: it decides where the globals are placed.
bool g_netClockFlag = false;                             // 0x004A1D8C
float g_crashPairRestitution = 0.0f;                     // 0x004A1D98
int g_netClockTick = 0;                                  // 0x004A1D9C
// ==== end of data ====
