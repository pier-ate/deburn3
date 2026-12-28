// The entity table: every car, truck, prop and loose car part has a slot in it (CEntitySlot::type says which), from which
// the pairs that touch are found once a frame (UpdateEntityPhysics). Also what a contact does to the two objects, one
// function per pairing (CollideAndRespond chooses), and the blast of a crashbreaker (0x10F8D0-0x115FC0).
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
#include "vehicle/poolcar.h"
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

// The file's own constants, in the original's order; keep the names. Both tables go by CEntitySlot::Category. The first:
// whether a car of the row's category crashes when it hits one of the column's. The second is explained at CollideKind.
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

// ---- 0x110280: reset of the entity table with its pools of cars, loose props and loose car parts ----
struct CRumbleSlot;
struct CRumbleSlotB;
void ResetRumbleSlot(CRumbleSlot *s);           // 0x00119F40 (src/vehicle/propphysics.cpp)
void ConstructBodyPart(CRumbleSlotB *s);              // 0x001068A0 (src/vehicle/rigidbody.cpp)

// The cars of the AI racers and of the players over the network: a CVehicle up to +0x1550. The two differ in what follows.
struct CBankCarA { char m_car[0x1580]; };
struct CBankCarB { char m_car[0x1560]; };

// One end of a slot's extent along x, as UpdateEntityPhysics sorts them.
struct SSweepEnd
{
    int   xbits;                        // +0x00 the float's bits (the sort key)
    short slot;                         // +0x04
    char  isMin;                        // +0x06
    char  pad07;
};

// The whole of the entity bank at 0x64B310 (g_world+0x3C910); the other views of it in this file name the same members.
struct CVehicleBank
{
    unsigned char m_near[6][0x10];      // +0x00 per racer: the crashed cars near it (BuildNearLists)
    unsigned char m_numNear[0x10];      // +0x60
    CEntitySlot m_slots[0x4C8];         // +0x70
    SSweepEnd   m_sweep[0x1CB0];        // +0xE5F0 three lists of 0x990: x, y, z (only x is used)
    int         m_numSlots;             // +0x1CB70
    int         m_numSweep;             // +0x1CB74
    char        pad1CB78[0x1CB80 - 0x1CB78];
    char        m_primary[2][0x4AD0];   // +0x1CB80 the local players' cars
    CBankCarA   m_groupA[5];            // +0x26120 the AI racers' cars
    CBankCarB   m_groupB[5];            // +0x2CCA0 the network players' cars
    CPoolCar    m_extra[0x40];          // +0x33780 crashed traffic cars
    char        m_rumble[0x20][0x780];  // +0xC4380 props knocked loose (ResetRumbleSlot)
    char        m_rumbleB[0x40][0x4E0]; // +0xD3380 loose car parts (ConstructBodyPart)
    CPoolCar   *m_crashed[0x40];        // +0xE6B80 the cars of m_extra in use
    int         m_numCars[4];           // +0xE6C80 used records of m_primary, m_groupA, m_groupB; [3]: of m_crashed
    CSlotContact m_contacts[0x100];     // +0xE6C90
    int         m_numContacts;          // +0xE9C90
    char        padE9C94[4];
    union {
        struct {
            unsigned __int64 m_usedB;   // +0xE9C98 a bit per record of m_rumbleB in use
            unsigned __int64 m_usedA;   // +0xE9CA0 the same for m_rumble
        };
        int     m_usedBits[4];
    };
    int         m_blastIds;                // +0xE9CA8 four byte ids: the traffic cars that already exploded (0xFF = free)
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
// Puts the entity table into its first state when it is built: every car (with who drives it), loose prop and loose part of
// the pools, the counts, and the six records of car tuning.
void __stdcall ResetVehicleBank(CVehicleBank *bank)
{
    for (int i = 0; i < 2; i++)
        ((CVehicle *)bank->m_primary[i])->ResetNetState();
    for (int i = 0; i < 5; i++) {
        CVehicle *car = (CVehicle *)&bank->m_groupA[i];
        ConstructVehiclePhysics(car);
        car->m_numWheels = 4;
        car->m_116A = 4;
        car->m_tuning = 0;
        car->m_driverKind = 2;
        if (g_aiPhysicsMonitorId == -1)
            g_aiPhysicsMonitorId = 0;
        if (!g_aiPhysicsRegistered)
            g_aiPhysicsRegistered = true;
    }
    for (int i = 0; i < 5; i++) {
        CVehicle *car = (CVehicle *)&bank->m_groupB[i];
        ConstructVehiclePhysics(car);
        car->m_numWheels = 4;
        car->m_116A = 4;
        car->m_tuning = 0;
        car->m_driverKind = 3;
    }
    for (int i = 0; i < 0x40; i++) {
        CVehicle *extraCar = (CVehicle *)&bank->m_extra[i];
        ConstructVehiclePhysics(extraCar);
        extraCar->m_driverKind = 4;
    }
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)bank->m_rumble[i]);
    for (int i = 0; i < 0x40; i++)
        ConstructBodyPart((CRumbleSlotB *)bank->m_rumbleB[i]);
    for (int i = 0; i < 0x40; i++)
        bank->m_crashed[i] = 0;
    bank->m_numSlots = 0;
    bank->m_numSweep = 0;
    bank->m_numContacts = 0;
    bank->m_numCars[0] = 0;
    bank->m_numCars[1] = 0;
    bank->m_numCars[2] = 0;
    bank->m_numCars[3] = 0;
    bank->m_usedBits[0] = 0;
    bank->m_usedBits[1] = 0;
    bank->m_usedBits[2] = 0;
    bank->m_usedBits[3] = 0;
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
typedef char CheckS[offsetof(CVehicleBank, m_numSlots) == 0x1CB70 ? 1 : -1];
typedef char CheckC[offsetof(CVehicleBank, m_contacts) == 0xE6C90 ? 1 : -1];
typedef char CheckG[offsetof(CVehicleBank, m_groupA) == 0x26120 ? 1 : -1];
typedef char CheckH[offsetof(CVehicleBank, m_groupB) == 0x2CCA0 ? 1 : -1];
typedef char CheckE[offsetof(CVehicleBank, m_numContacts) == 0xE9C90 ? 1 : -1];
typedef char CheckI[offsetof(CVehicleBank, m_numCars) == 0xE6C80 ? 1 : -1];

// What ResetEntityTable (0x110420) reads of the network session, the game mode (CPeerView) and the lists of roadside props
// (g_cue..., SCueRec); partial layouts.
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
extern int g_physicsMonitorIds[28];                 // 0x003EBDCC (image: all -1)
#define PhysicsMonitor(i) (g_physicsMonitorIds[(i) - 3])  // i counts from 0x003EBDC0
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
// Resets the whole entity table of the world: clears the net stamps, the car records and the slot pools, binds every racer's
// car to a slot and gives each prop at the roadside one (type 5; the g_cue... tables are those of the crash props): in the
// crash modes the props of the 19 sections from just behind the player on, in Road Rage none (Active() is slot 44 of the game
// mode, IsRoadRage), else those of all sections.
bool ResetEntityTable(CVehicleBank *bank)
{
    EntityTableAlign16();
    // Net stamps that are still -1 become 0.
    if (PhysicsMonitor(3) == -1)
        PhysicsMonitor(3) = 0;
    if (PhysicsMonitor(5) == -1)
        PhysicsMonitor(5) = 0;
    if (PhysicsMonitor(4) == -1)
        PhysicsMonitor(4) = 0;
    if (PhysicsMonitor(6) == -1)
        PhysicsMonitor(6) = 0;
    if (PhysicsMonitor(7) == -1)
        PhysicsMonitor(7) = 0;
    if (PhysicsMonitor(30) == -1)
        PhysicsMonitor(30) = 0;
    if (PhysicsMonitor(18) == -1)
        PhysicsMonitor(18) = 0;
    if (PhysicsMonitor(20) == -1)
        PhysicsMonitor(20) = 0;
    if (PhysicsMonitor(8) == -1)
        PhysicsMonitor(8) = 0;
    if (PhysicsMonitor(19) == -1)
        PhysicsMonitor(19) = 0;
    if (PhysicsMonitor(21) == -1)
        PhysicsMonitor(21) = 0;
    if (PhysicsMonitor(9) == -1)
        PhysicsMonitor(9) = 0;
    if (PhysicsMonitor(13) == -1)
        PhysicsMonitor(13) = 0;
    if (PhysicsMonitor(14) == -1)
        PhysicsMonitor(14) = 0;
    if (PhysicsMonitor(15) == -1)
        PhysicsMonitor(15) = 0;
    if (PhysicsMonitor(17) == -1)
        PhysicsMonitor(17) = 0;
    if (PhysicsMonitor(16) == -1)
        PhysicsMonitor(16) = 0;
    if (PhysicsMonitor(10) == -1)
        PhysicsMonitor(10) = 0;
    if (PhysicsMonitor(11) == -1)
        PhysicsMonitor(11) = 0;
    if (PhysicsMonitor(12) == -1)
        PhysicsMonitor(12) = 0;
    if (PhysicsMonitor(25) == -1)
        PhysicsMonitor(25) = 0;
    if (PhysicsMonitor(22) == -1)
        PhysicsMonitor(22) = 0;
    if (PhysicsMonitor(23) == -1)
        PhysicsMonitor(23) = 0;
    if (PhysicsMonitor(24) == -1)
        PhysicsMonitor(24) = 0;
    if (PhysicsMonitor(26) == -1)
        PhysicsMonitor(26) = 0;
    if (PhysicsMonitor(29) == -1)
        PhysicsMonitor(29) = 0;
    if (PhysicsMonitor(27) == -1)
        PhysicsMonitor(27) = 0;
    if (PhysicsMonitor(28) == -1)
        PhysicsMonitor(28) = 0;
    {
        int *p = (int *)((CVehicle *)bank->m_primary)->m_wheelMounts;
        int n = 2;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(bank->m_primary[0]));
        } while (--n);
    }
    {
        int *p = (int *)((CVehicle *)bank->m_groupA)->m_wheelMounts;
        int n = 5;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(CBankCarA));
        } while (--n);
    }
    {
        int *p = (int *)((CVehicle *)bank->m_groupB)->m_wheelMounts;
        int n = 5;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(CBankCarB));
        } while (--n);
    }
    {
        int *p = (int *)((CVehicle *)bank->m_extra)->m_wheelMounts;
        int n = 64;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(CPoolCar));
        } while (--n);
    }
    memset(&bank->m_blastIds, 0xFF, sizeof(bank->m_blastIds));    // four byte ids (SMgrBlast::m_ids), 0xFF = free
    bank->m_numSlots = 0;
    bank->m_numSweep = 0;
    bank->m_numContacts = 0;
    bank->m_numCars[0] = 0;
    bank->m_numCars[1] = 0;
    bank->m_numCars[2] = 0;
    bank->m_numCars[3] = 0;
    memset(bank->m_slots, 0, sizeof(bank->m_slots));
    memset(bank->m_sweep, 0, sizeof(bank->m_sweep));
    memset(bank->m_contacts, 0, sizeof(bank->m_contacts));
    for (int i = 0; i < 0x40; i++) {
        CPoolCar *e = &bank->m_extra[i];
        PrepareVehiclePhysics((CVehicle *)e);
        memset(&e->m_ownDef, 0, 0x80);
        memset(&e->m_ownDamage, 0, sizeof(e->m_ownDamage));
        e->m_type = 0;
        e->m_towPartner = 0;
        e->m_isTrailer = 0;
        e->m_driver = 0;
        e->m_racerSlot = 0;
        e->m_sectionLoaded = 1;
    }
    for (int i = 0; i < 0x40; i++)
        bank->m_crashed[i] = 0;
    bank->m_usedBits[0] = 0;
    bank->m_usedBits[1] = 0;
    bank->m_usedBits[2] = 0;
    bank->m_usedBits[3] = 0;
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)bank->m_rumble[i]);
    for (int i = 0; i < 0x40; i++)
        ConstructBodyPart((CRumbleSlotB *)bank->m_rumbleB[i]);
    for (int i = 0; i < 6; i++) {
        bank->m_numNear[i] = 0;
        memset(bank->m_near[i], 0, 6);
    }
    CEntityTable *table = (CEntityTable *)bank;
    bank->m_numCars[0] = g_raceState.numLocal;
    for (int i = 0; i < bank->m_numCars[0]; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        table->InitRacerSlot(racer, i);
        racer->progress.car = (CCarEntity *)bank->m_primary[i];
        bank->m_numSlots++;
    }
    bank->m_numCars[1] = g_raceState.numRemote;
    for (int i = 0; i < bank->m_numCars[1]; i++) {
        CAIDriverSlot *drv = &g_raceState.aiDrivers[i];
        table->InitRacerSlot((CRacer *)drv, i);
        ((CRacer *)drv)->progress.car = (CCarEntity *)&bank->m_groupA[i];
        bank->m_numSlots++;
    }
    bank->m_numCars[2] = g_raceState.numNet;
    for (int i = 0; i < bank->m_numCars[2]; i++) {
        CNetRacerSlot *net = &NetRacerSlots()[i];
        table->InitRacerSlot((CRacer *)net, i);
        ((CNetPlayer *)g_netPlayers[net->m_player])->m_car = (CCarEntity *)&bank->m_groupB[i];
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
            int id = ((CVehicle *)local)->m_streamSection;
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
// Sorts in ascending order, despite the name.
int __cdecl CompareFloatsDescending(const float *a, const float *b)
{
    if (*b > *a)
        return -1;
    return 1;
}

// An object of one of the table's six pools: only the vtable's slot 1 (Release) is called here.
struct CPoolObject
{
    virtual void Update();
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

// Another view of SAxisEnd and its lists, with other member types.
struct SLinkEntry
{
    int   a;                            // +0
    short id;                           // +4
    short b;                            // +6
};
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

// A CEntitySlot as RetireFinishedSlots (0x111850) copies it: vec is the box, lanes0/1 the minimum and maximum corner in
// the world.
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
struct SCuePoolEntry { char pad00[0x220]; unsigned *m_cueFlags; char pad224[0x780 - 0x224]; };
// The table as 0x111850 sees it.
struct CRetireView
{
    char           pad00[0x70];
    SRetSlot       slots[0x4C8];                // +0x70
    char           pad_links[0x1CB70 - 0xE5F0];
    int            slotCount;                   // +0x1CB70
    char           pad1CB74[0xC4380 - 0x1CB74];
    SCuePoolEntry  cuePool[0x20];               // +0xC4380 the props knocked loose
    char           padD3380[0xE6B80 - 0xD3380];
    CCarObject    *objects[64];                 // +0xE6B80 the crashed traffic cars
    char           padE6C80[0xE6C8C - 0xE6C80];
    int            objectCount;                 // +0xE6C8C
    char           padE6C90[0xE9C98 - 0xE6C90];
    unsigned __int64 busyMask7;                 // +0xE9C98
    unsigned __int64 busyMask6;                 // +0xE9CA0
};
typedef char CheckOff_CRetireView[offsetof(CRetireView, busyMask6) == 0xE9CA0 ? 1 : -1];

// FUNCTION: 0x00111850 RetireFinishedSlots
// Removes every slot flagged dirty: gives its object back to its pool, takes a crashed traffic car off the list of those
// and a loose prop out of the prop table, and moves the last slot down into the hole.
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
                    g_trafficDrivers[((CPoolCar *)s->obj)->m_driver].m_slot = 0;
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
                    if (e->m_cueFlags == &ct->cues[ct->count]) {
                        t->cuePool[k].m_cueFlags = dst;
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
                    g_trafficDrivers[((CPoolCar *)s->obj)->m_driver].m_slot = (int)s;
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

// A loose car part (64 of 0x4E0 bytes from +0xD3380): the car it came from (+0x2B0), how long it has been loose (+0x2B4;
// the name m_score misleads), which part it is (+0x2B8) and the kind (+0x2BA: 0 a wheel, 1 a body part, 2 a piece of load).
struct CMgrObj
{
    virtual void v0();
    virtual void v1();
    virtual void Release(int racerIndex, int zero);     // slot 2 (+8)
    char          pad04[0x1D0 - 0x04];
    char          m_box;                // +0x1D0 (its address goes into the slot's +8)
    char          pad1D1[0x204 - 0x1D1];
    const CMatrix *m_matrix;               // +0x204 the world matrix
    char          pad208[0x210 - 0x208];
    char          m_crashed;                // +0x210 (read of the car: a wreck's part is crashed too)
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
// Makes a part that came off `car` a loose object with an entity slot of type 7. When all 64 objects are taken, the one that
// has been loose longest is taken over: the car it came from counts that part as gone (state 4). Returns the object, or 0.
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
            obj->m_target->partState->wheelState[m->objs[idx].m_part] = 4;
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
                        s->vec = &obj->m_box;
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
        s->vec = &obj->m_box;
        s->dirty = 0;
        s->index = i;
        InitCrashSlot((CEntitySlot *) s);
        LinkSlot((CEntityTable *) m, m->slotCount);
        m->slotCount++;
    }
    return (CCarView *) obj;
}

// FUNCTION: 0x00111620 ?AddCrashedCar@CEntityTable@@QAEXPAUCCrashCar@@@Z
// Gives a driving traffic car a slot (type 3); despite the names the car is not crashed.
void CEntityTable::AddCrashedCar(CCrashCar *car)
{
    CEntitySlot *s = &slots[Count()];
    s->model = &car->m_world;
    s->obj = (CCarObject *)car;
    s->type = 3;
    s->box = (const CVec4 *)(car->m_body + 0xE80);
    s->dirty = 0;
    ((char *)s)[2] = 0;
    car->m_slot = s;
    InitCrashSlot(s);
    LinkSlot(this, Count());
    slotCount += 1;
}

// What 0x111230 reads of a racer: the pose it copies (+0x1798), its kind (+0x1920) and slot (+0x19BC).
struct CRacerPoseView
{
    char            pad0000[0x1798];
    CMatrix       **m_pose;             // +0x1798
    char            pad179C[0x1920 - 0x179C];
    int             m_kind;             // +0x1920 0 local player, 1 AI, 2 network player
    char            pad1924[0x19BC - 0x1924];
    signed char     m_slot;             // +0x19BC
};

// FUNCTION: 0x00111230
// Gives a racer car number `index` of the pool for its kind (m_kind) and the entity slot of its number, and places the car
// where the racer's record says.
// The matrix `look` (the inverse of the pose) must be copied row by row through a pointer local.
void CEntityTable::InitRacerSlot(CRacer *racer, int index)
{
    CONV_STACK(racer);
    CONV_STACK(index);
    CRacerPoseView *r = (CRacerPoseView *)racer;
    CB3CollidingBody *vehicle;
    switch (r->m_kind) {
    case 0:
        vehicle = (CB3CollidingBody *)((CVehicleBank *)this)->m_primary[index];
        break;
    case 1:
        vehicle = (CB3CollidingBody *)&((CVehicleBank *)this)->m_groupA[index];
        break;
    case 2:
        vehicle = (CB3CollidingBody *)&((CVehicleBank *)this)->m_groupB[index];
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
    slot->box = &((CVehicle *)slot->obj)->m_boxMax;
    slot->dirty = 0;
    ((char *)slot)[2] = (char)index;
    InitCrashSlot(slot);
}

// FUNCTION: 0x0010fbc0 ?Category@CEntitySlot@@QBEHXZ
// The row of the slot in the collide tables: 0 a local player's or AI car, 1 a network player's car, 2 a driving traffic
// car, 3 / 5 a crashed traffic car that belongs to the local player / to another one, 6 props and loose parts.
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
        return (((int)((CPoolCar *)obj)->m_racerSlot != mine) ? 2 : 0) + 3;
    case 5:
    case 6:
    case 7:
        return 6;
    }
    return 6;
}

// FUNCTION: 0x0010fc50 ?CollideKind@@YGHPBUCEntitySlot@@0@Z
// How BodyBodyResponse moves `other` in a contact with `self`; only the value 2 is told apart there: it stays where it is.
// A crashed traffic car (category 5) that belongs to the network player it meets counts as category 4.
int __stdcall CollideKind(const CEntitySlot *other, const CEntitySlot *self)
{
    CONV_STACK(other);
    int a = other->Category();
    int b = self->Category();
    if (a == 1 && b == 5) {
        if (((CPoolCar *)self->obj)->m_racerSlot == ((CVehicle *)other->obj)->m_racer->progress.slot)
            b = 4;
    } else if (b == 1 && a == 5) {
        if (((CPoolCar *)other->obj)->m_racerSlot == ((CVehicle *)self->obj)->m_racer->progress.slot)
            a = 4;
    }
    return g_collideKind[a][b];
}

// FUNCTION: 0x00112170 ?ClearTowing@CCarView@@QAEX_NPAUCCarDamageView@@PAD@Z
// A crashed traffic car is hit: its lights go out and its load drops, and the same for the truck or trailer it is coupled
// to (which stays coupled, despite the name). In the crash modes (`hit`) the crashbreaker's counting is told, with the
// racer's car `player` that hit it, if any.
void CCarView::ClearTowing(bool hit, CCarDamageView *damage, char *player)
{
    CONV_STACK(player);
    if (hit)
        BreakerHit(player, (char *)this, &g_breakerState);
    ((CPoolCar *)this)->m_ownDef.lights = 0;
    if (m_sectionLoaded && !damage->m_payloadDropped && damage->m_payload)
        ReleasePayload();
    CCarView *towed = m_towed;
    if (towed) {
        ((CPoolCar *)towed)->m_ownDef.lights = 0;
        if (towed->m_sectionLoaded && !towed->m_damage->m_payloadDropped && towed->m_damage->m_payload)
            towed->ReleasePayload();
    }
}

// FUNCTION: 0x00111680
// Frees the entity slot of a traffic car: the last slot is moved into the hole and its owner re-pointed.
void RemoveTrafficVehicle(void *mgr, CB3TrafficVehicle *car)
{
    CEntityTable *table = (CEntityTable *)mgr;
    int index = ((char *)car->m_slot - (char *)table - 0x70) / (int)sizeof(CEntitySlot);
    table->slotCount -= 1;
    UnlinkSlot(table, index);
    car->m_slot = 0;
    int last = table->Count();
    if (index != last) {
        CEntitySlot *src = &table->slots[last];
        CEntitySlot *dst = &table->slots[index];
        dst->type = src->type;
        dst->dirty = src->dirty;
        ((char *)dst)[2] = ((char *)src)[2];
        dst->model = src->model;
        dst->box = src->box;
        dst->obj = src->obj;
        *(CVec4 *)&dst->minX = *(CVec4 *)&src->minX;
        *(CVec4 *)&dst->maxX = *(CVec4 *)&src->maxX;
        if (dst->type == 3) {
            ((CCrashCar *)table->slots[index].obj)->m_slot = dst;
        } else if (g_onlineStage && dst->type == 4) {
            g_trafficDrivers[((CPoolCar *)table->slots[index].obj)->m_driver].m_slot = (int)dst;
        }
    }
}

// Notes in the record of crashed traffic car idx which car crashed it, unless it is a trailer. g_flowCars is the entity
// table's own list of those cars (m_crashed).
static __forceinline void MarkSlotPair(int idx, CRacer *racer)
{
    // ONLY-MATCHING: volatile keeps the car load behind the m_6 store. In the original both arrays are members of
    // one object (the entity manager, 0x60EA00); here they are two globals.
    *(MATCH_VOLATILE char *) &g_slotPairs[idx].m_6 = 0;
    CPairFlowCar *c = (CPairFlowCar *) *(CFlowCar *MATCH_VOLATILE *) &g_flowCars[idx];
    if (!c->m_isTrailer) {
        c->m_crashSteering = 1;
        g_slotPairs[idx].m_5 = 0;
        g_slotPairs[idx].m_racer = racer;
    }
}

// FUNCTION: 0x00111750
// The car `racer` crashes the driving traffic car `other` without touching it (both are cars, not racers): when the collide
// table allows it `other` becomes a crashed car (0x114910), and with `zero` set its record also names the car that did
// it. Returns the crashed car, or 0. MarkSlotPair must be written out in both arms.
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
    CPoolCar *obj = (CPoolCar *) otherSlot->obj;
    if ((char) zero) {
        // The last car of the list, or the one before it when its truck or trailer has just been added too.
        if (obj->m_towPartner)
            MarkSlotPair(((CVehicleBank *) table)->m_numCars[3] - 2, racer);
        else
            MarkSlotPair(((CVehicleBank *) table)->m_numCars[3] - 1, racer);
    }
    return (CSlotCar *) obj;
}

// ---- 0x1135E0: a loose object against a driving traffic car ----
// What the response reads of the two objects: of the loose one (CB3CollidingBody) all but +0xC4, of the traffic car
// (CB3TrafficVehicle) only +0xC4, which is its speed there, not a direction.
struct CHitCar
{
    char          pad000[0x70];
    CMatrix       m_invMatrix;                 // +0x70
    char          padB0[0xC4 - 0xB0];
    float         m_directionY;                 // +0xC4
    char          padC8[0x130 - 0xC8];
    CVec4         m_pushOut;                // +0x130 how far contacts push the body this frame
    char          pad140[0x204 - 0x140];
    CMatrix      *m_matrix;             // +0x204
    CDebugShape  *m_shape;              // +0x208
    char          pad20C[0x210 - 0x20C];
    char          m_crashed;                // +0x210
    char          m_touchingCar;                // +0x211
    char          pad212[0x218 - 0x212];
    signed char   m_racerIndex;                // +0x218
};

// The block 0x10ABC0 takes (the head of collisionhull.h's CCollisionPair): both bodies' hull, matrix and inverse matrix.
// It gives back the contact point and normal, and moves the matrices apart when the hulls overlap (hasDrift).
struct CHullPairBlock
{
    CDebugShape  *hullA;                // +0x000
    char          pad004[0x30 - 0x04];
    CMatrix       matrixA;              // +0x030
    CMatrix       invMatrixA;          // +0x070
    char          padB0[0xF0 - 0xB0];
    CDebugShape  *hullB;                // +0x0F0
    char          padF4[0x120 - 0xF4];
    CMatrix       matrixB;              // +0x120
    CMatrix       invMatrixB;          // +0x160
    char          pad1A0[0x1E0 - 0x1A0];
    int           flag;                 // +0x1E0
    int           hasDrift;             // +0x1E4
    char          pad1E8[0x1F0 - 0x1E8];
    CVec4         normal;               // +0x1F0
    CVec4         point;                // +0x200
};

// The slot pair (surfaces.h CSlotContact) seen as the contact result; depth is the strength of the hit.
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
// Despite the name: a loose prop or loose car part (slot a) against a driving traffic car (slot b). If their hulls touch,
// an object that belongs to a crash crashes the traffic car (0x114910, 0x113960); any other only bounces off it, with the
// impulse that 0x10A490 computes.
void __stdcall HandleCarContact(void *world, CSlotContact *pair)
{
    CHitCar *carA = (CHitCar *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    CHullPairBlock c;
    c.matrixA = *carA->m_matrix;
    c.invMatrixA = carA->m_invMatrix;
    c.hullA = carA->m_shape;
    c.matrixB = *slotB->model;
    c.invMatrixB = *slotB->model;
    NormaliseLook(&c.invMatrixB);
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
    carA->m_touchingCar = 1;
    if (carA->m_crashed) {
        ((CEntityTable *)world)->CrashTrafficBody(slotB, g_raceState.racerPool[0].progress.slot, carA->m_racerIndex, 1, 1, 1);
        ((CHitCar *)slotB->obj)->m_touchingCar = 1;     // by now the crashed copy of the traffic car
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

// The box test of a car and a prop (BoxVsBox, 0x1084E0). The call and the matrices must stay in these two helpers;
// operator* must stay a call (inline_depth(1) below).
static __forceinline bool CrashedHullTest(const CMatrix *m, void *hullB, int hullA)
{
    return BoxVsBox(hullB, hullA, m, 0, 0, 0);
}

static __forceinline bool CrashedPairHulls(const CEntitySlot *b, const CCarObject *objA, void *hullB, int hullA)
{
    CMatrix tmp = b->model->operator*(((const CVehicle *)objA)->m_invMatrix);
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
// A car or loose object (slot a) near a roadside prop (slot b, type 5): when their boxes meet, a racer gets it scored, the
// prop is knocked loose (0x114730) and the two then collide as bodies (0x113960).
void __stdcall CarPropResponse(void *world, CSlotContact *pair)
{
    CONV_STACK(pair);
    CCarObject *objA = pair->a->obj;
    CEntitySlot *const *slots = &pair->a;       // the pair's two slots as an array: a, b; must stay
    int hullA = (int)slots[0]->box;
    void *hullB = (void *)slots[1]->box;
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
extern float g_carTrafficCrashMphRep;   // 0x003EBE48 the same in crash mode
extern float g_carTrafficImpulseScale;  // 0x003EBE6C
extern float g_carTrafficImpulseCap;    // 0x003EBE70
extern float g_carTrafficDepthScale;    // 0x003EBE74

#define TOWED(car) ((CVehicle *)((CCarView *)(car))->m_towed)   // the trailer, or the truck of a trailer
#define OBJ(slot)  ((CVehicle *)(slot)->obj)
// CRaceProgress::CarId(). ONLY-MATCHING: as a call it changes the block order of VehicleTrafficResponse.
#define RACER_CAR_ID(racer) (*(const CgsID *)&(racer)->progress.snapA)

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

// The ends of a traffic car's core segment along its length: its box pulled in by the radius (box[0]). They must be
// called again for each component (0x1130FC, 0x113115).
static __forceinline float BoxRear(const CEntitySlot *slot)
{
    const CVec4 *box = slot->box;
    return box[1].z + box[0].x;
}
static __forceinline float BoxFront(const CEntitySlot *slot)
{
    const CVec4 *box = slot->box;
    return box[0].z - box[0].x;
}

// FUNCTION: 0x00112e70 ?VehicleTrafficResponse@@
// A racer's car (slot a, kinds 0/1/2/4) against a traffic car (slot b, kind 3). Contacts from the hull pair as for
// HandleCarContact; a crash is allowed when g_collideTable says so and the traffic car is not flagged (+0x174 & 8).
// A car not already crashed (+0x210) is first tested in 2D: the segment along its length against the traffic car's
// (SegmentSegmentDistance); if they overlap the contact normal is that separation, and a hit slower than
// m_crashResistance x 75 mph (20 in crash mode) is a bounce: the car is pushed out, gets a capped impulse and the mode is
// told (CarHitTraffic). Otherwise the crash path: start the car's crash (StartCrashOfRaceCar 0x10DCA0 for a racer,
// StartTrafficCrashing 0x10E580 for another car), give the traffic car a physics body (CrashTrafficBody 0x114910) and
// run the response of a crashed pair (BodyBodyResponse 0x113960).
void __stdcall VehicleTrafficResponse(void *world, CSlotContact *pair)
{
    CTrafficHitRules *rules = (CTrafficHitRules *)g_session->m_mode;
    CVehicle *car = (CVehicle *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    bool plain = false;
    CCarObject *&objRef = pair->b->obj;
    char *objB = (char *)objRef;
    char ta = pair->a->type;
    if ((ta == 2 || ta == 0 || ta == 1) && (car->m_collisionOff & 2))
        return;
    if (!car->m_crashed) {
        plain = true;
        if (Abs(pair->a->model->row[3].y - pair->b->model->row[3].y) > 2.0f)
            return;
    }
    CHitResult *res = (CHitResult *)pair;
    res->depth = 0.0f;
    CHullPairBlock c;
    c.matrixA = *car->m_matrix;
    c.invMatrixA = car->m_invMatrix;
    c.hullA = (CDebugShape *)&car->m_cueFlags;       // a car's hull lies in the object itself, here (+0x220)
    c.matrixB = *pair->b->model;
    c.invMatrixB = *pair->b->model;
    NormaliseLook(&c.invMatrixB);
    c.hullB = pair->b->GetShape();
    c.flag = 1;
    bool canCrash = GenerateContactsCall(&c) && g_collideTable[slotB->Category()][pair->a->Category()];
    if (pair->b->type == 3 && (((CB3TrafficVehicle *)pair->b->obj)->m_flags & 8))
        canCrash = false;
    if (plain) {
        // The 2D test: pa-pb is the car's segment, qa-qb the traffic car's.
        const CMatrix *m = car->m_matrix;
        float tA, tB;
        CVec2 outA, outB, qa, qb, pa, pb;
        float f = car->m_boxMin.z + car->m_boxMax.x;
        pa.x = f * m->row[2].x;
        pa.x += m->row[3].x;
        pa.y = f * m->row[2].z;
        pa.y += m->row[3].z;
        f = car->m_boxMax.z - car->m_boxMax.x;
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
        sep -= slotB->box->x +car->m_boxMax.x;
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
        // Is the hit hard enough for a crash?
        if (canCrash && !(car->m_collisionOff & 0x10) && 0.0f > car->m_invincibleTime) {
            CVec4 vA, vB;
            vA = car->m_matrix->row[2] * car->m_speed;
            vB = ((CB3TrafficVehicle *)objB)->m_matrix.row[2] * ((CB3TrafficVehicle *)objB)->m_speed;
            CVec4 rel(_mm_sub_ps(vB.v, vA.v));
            float mph = Abs(rel.Dot(res->normal) * 2.2369363f);
            float speed = mph, limit;
            res->depth = (((car->m_mass * 2.0f) * mph) * g_carTrafficDepthScale) * 0.5f;
            if (g_game.IsCrashMode()) {
                speed = rel.Length() * 2.2369363f;
                limit = car->m_crashResistance * g_carTrafficCrashMphRep;
            } else {
                limit = car->m_crashResistance * g_carTrafficCrashMph;
            }
            if (speed > limit)
                plain = false;
        }
        // A bounce. A car that also touches the world (a wall) goes straight to the crash below, however slow the hit and
        // without asking canCrash; not so a network player's car.
        if (!car->m_touching || car->m_driverKind == 3) {
            if (plain) {
                float overlap = 0.0f - sep;     // must be a local
                CVec4 &shift = car->m_pushOut;
                shift.v = _mm_add_ps(shift.v, _mm_mul_ps(n.v, _mm_load1_ps(&overlap)));
                CVec4 pos;
                pos.x = outA.x - car->m_boxMax.x * d.x;
                pos.y = car->m_matrix->row[3].y + g_carTrafficLift;
                pos.z = outA.y - car->m_boxMax.x * d.y;
                n *= MinF(car->m_mass, g_carTrafficImpulseCap) * g_carTrafficImpulseScale;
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
    car->m_touchingCar = 1;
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
        CrashStartCall(g_crashActionDirector, (CSlotCar *)car, car->m_racer->progress.slot,
                    (int)*(CSlotContact *MATCH_VOLATILE *)&pair, (int)&info);
    } else {
        StartTrafficCrashing((CRecordTable *)g_crashActionDirector, (ICrashSlotOwner *)car, car->m_racerIndex);
    }
    ((CEntityTable *)world)->CrashTrafficBody(slotB, playerSlot, car->m_racerIndex, 1, 1, 1);
    ((CVehicle *)objRef)->m_touchingCar = 1;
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
#define kFortyMph g_k3B1B68

// Where `p` lies along each car's length, 0 (rear, +0x1E8) to 1 (front, +0x1D8).
// Both cars must be worked out together, step by step, in this order.
static __forceinline void CarLengthParams(const CVehicle *carA, const CVehicle *carB, const CVec4 &p, float &tA, float &tB)
{
    const CMatrix *ma = carA->m_matrix;
    CVec4 startA(_mm_add_ps(ma->row[3].v, (ma->row[2] * carA->m_boxMin.z).v));
    CVec4 dirA = ma->row[2] * (carA->m_boxMax.z - carA->m_boxMin.z);
    const CMatrix *mb = carB->m_matrix;
    CVec4 startB(_mm_add_ps(mb->row[3].v, (mb->row[2] * carB->m_boxMin.z).v));
    CVec4 dirB = mb->row[2] * (carB->m_boxMax.z - carB->m_boxMin.z);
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
static __forceinline bool CarContactTell(CTrafficHitRules *rules, CSlotContact *pair, CVehicle *x, CVehicle *y, bool aOnB,
                           float s, float side, bool light, char hitKind)
{
    if (!(light ? rules->CarContact(3, x, y, s) : rules->CarContact(5, x, y, s)))
        return false;
    pair->pad2D[0] = hitKind;
    int v = aOnB ? (0.0f > side) : (side > 0.0f);
    y->m_steerAwaySide = (char)v;
    if (light)
        x->m_steerAwaySide = (char)v != 1;
    return true;
}

// The rear shunt of RaceCarRaceCarResponse (`aOnB` = car A's nose on car B's tail, else B on A).
// `took` is the caller's flag for the mode's answer; it must be the caller's variable.
static __forceinline void RearShunt(CTrafficHitRules *rules, CSlotContact *pair, CVehicle *carA, CVehicle *carB, bool aOnB, float mph,
                                    float side, float spdA, float spdB, bool &took)
{
    if (!(mph > g_carCarRearMphBase))       // must stay !(a > b), as in the next test
        return;
    if (aOnB ? !(spdA > spdB) : !(spdB > spdA))
        return;
    CVehicle *x = aOnB ? carA : carB;
    CVehicle *y = aOnB ? carB : carA;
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
    y->m_steerAwaySide = (char)v;
    if (light)
        x->m_steerAwaySide = (char)v != 1;
}

// FUNCTION: 0x001121f0 ?RaceCarRaceCarResponse@@YGXPAUCSlotContact@@@Z
// Plain car-vs-car contact (neither car crashed). Hull pair contacts (SetupPair); the cars are pushed apart in
// the ground plane by mass; the two-body impulse (ContactImpulse2 0x10F8D0) and a push that grows with the other car's
// steering (m_steer, +0x1408) are applied. Above 150 mph closing speed the collide table may start a crash of either car
// (StartCrashOfRaceCar 0x10DCA0; the second car gets the reversed contact). Then the contact is classified for the mode
// (slot 25): nose on tail is
// a rear shunt (4 light / 6 hard, the hard one with a sound cue), otherwise a side swipe (3 light / 5 hard)
// when fast enough for the heading difference; the attacker is the car behind unless the other is 40 mph faster.
void __stdcall RaceCarRaceCarResponse(CSlotContact *pair)
{
    CVehicle *carA = (CVehicle *)pair->a->obj;
    CVehicle *carB = (CVehicle *)pair->b->obj;
    // Tuning values of this function alone; keep their order.
    static float g_carCarPushScale = 20.0f;     // 0x0041A4D0
    static float g_carCarSwipeAngle = 40.0f;    // 0x0041A4CC heading difference (degrees) for the low threshold
    static float g_carCarSwipeMphLow = 20.0f;   // 0x0041A4C8
    static float g_carCarSwipeMph = 35.0f;      // 0x0041A4C4 any side contact faster than this counts
    CTrafficHitRules *rules = (CTrafficHitRules *)g_session->m_mode;
    CCollisionPair work;
    bool hit = SetupPair(&work, false, (CCollisionBody *)carA, (CCollisionBody *)carB);
    pair->hit = hit;
    if (!hit)
        return;
    carA->m_touchingCar = 1;
    carB->m_touchingCar = 1;
    if (work.f1E4) {
        CVec4 dA(_mm_sub_ps(work.matrixA.row[3].v, carA->m_matrix->row[3].v));
        CVec4 dB(_mm_sub_ps(work.matrixB.row[3].v, carB->m_matrix->row[3].v));
        dA.y = 0.0f;
        float r = carA->m_mass / (carB->m_mass + carA->m_mass);
        dB.y = 0.0f;
        dA = Vec4Sub(dA, dB);               // from here on the total push; must reuse dA
        if (carB->m_touching) {
            carA->m_pushOut.v = _mm_add_ps(carA->m_pushOut.v, dA.v);
        } else {
            CVec4 dPartB;
            if (carA->m_touching) {
                dPartB = -dA;
            } else {
                carA->m_pushOut.v = _mm_add_ps(carA->m_pushOut.v, (dA * (1.0f - r)).v);
                dPartB = dA * (0.0f - r);
            }
            carB->m_pushOut.v = _mm_add_ps(carB->m_pushOut.v, dPartB.v);
        }
    }
    pair->point = work.contactPoint;
    float fullHeight = carA->m_matrix->row[3].y * 2.0f;
    pair->point.y = fullHeight * 0.5f + g_carTrafficLift;
    pair->normal = work.contactNormal;
    pair->normal.y = 0.0f;
    carA->m_carContactPoint = pair->point;
    carB->m_carContactPoint = pair->point;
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
        carA->m_force.v = _mm_add_ps(carA->m_force.v, imp.v);
        imp = -imp;
        carB->m_force += imp;
        float spinB = Abs(carB->m_steer);
        float mB = MinF(carB->m_mass, g_carTrafficImpulseCap);
        CVec4 push = pair->normal * mB * (0.0f - g_carCarPushScale) * (spinB + 1.0f);
        carA->m_impulse.v = _mm_add_ps(carA->m_impulse.v, push.v);
        ((CCarEntity *)carA)->ApplyImpulseCapped(push, pair->point);
        float spinA = Abs(carA->m_steer);
        float mA = MinF(carA->m_mass, g_carTrafficImpulseCap);
        push = pair->normal * mA * g_carCarPushScale * (spinA + 1.0f);
        carB->m_impulse.v = _mm_add_ps(carB->m_impulse.v, push.v);
        ((CCarEntity *)carB)->ApplyImpulseCapped(push, pair->point);
    }
    pair->depth = (carB->m_mass + carA->m_mass) * mph * g_carTrafficDepthScale * 0.5f;
    // A crash of both, or a plain bump.
    if (mph > g_carCarCrashMph) {
        int slot;
        if (g_collideTable[pair->a->Category()][pair->b->Category()]) {
            CrashStartCall(g_crashActionDirector, (CSlotCar *)carA, carA->m_racer->progress.slot, (int)pair, 0);
            slot = carA->m_racer->progress.slot;
        } else {
            slot = carB->m_racer->progress.slot;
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
    const CMatrix *mxA = carA->m_matrix;
    const CMatrix *mxB = carB->m_matrix;
    CVec4 off(_mm_sub_ps(mxB->row[3].v, mxA->row[3].v));
    float side = mxB->row[0].Dot(off);
    float spdA = carA->m_speed;
    float spdB = carB->m_speed;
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
    CVec4 fA(carA->m_matrix->row[2].v);     // fA and fB must be copied through `.v`
    fA.y = 0.0f;
    CVec4 fB(carB->m_matrix->row[2].v);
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
    static float s_swipeSpeedGap = kFortyMph;   // 0x754B88 (its guard: 0x754B8C), 17.8816 m/s = 40 mph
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
extern float g_crashPairCrashDepthRacer; // 0x003EBE54 2500: the same for a rival on a local player's wreck
extern float g_crashPairTakedownGap;    // 0x003EBE7C 1.5 s since the last takedown/slam of that pair

// A prop knocked loose (type 6; vtable slot 2: a wreck hit it, so it joins that racer's crash).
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
// Two bodies that touch, of which at least one is crashed or loose. The contact comes from the box test
// BodiesTouch (0x108EF0) when m_hullReady (+0x20C) is 1 on both and g_app.debug.b13 is set, else from the hull pair
// (SetupPair). The bodies are pushed apart by mass (one of collide kind 2 and a racer still driving do not
// move; a truck and its trailer move together), the normal is bent towards the closing velocity, and the two-body
// impulse (ContactImpulse2 0x10F8D0) is applied as a force. A racer still driving that gets more than 5000 (a rival
// on a local player's wreck: 2500) is crashed too (StartCrashOfRaceCar 0x10DCA0), unless the collide table or a flagged
// traffic car forbids it, or it hits the wreck of a racer it took down less than 1.5 s ago. Loose props are told when a
// wreck hits them.
void __stdcall BodyBodyResponse(SContactWorld world, CSlotContact *pair)
{
    static float g_crashPairNormalBlend = -0.9f;    // 0x0041A4C0: the normal is bent towards the closing velocity by this
    CVec4 imp;
    CCollisionPair work;
    CVehicle *carA = (CVehicle *)pair->a->obj;
    CVehicle *carB = (CVehicle *)pair->b->obj;
    int kA = CollideKind(pair->a, pair->b);
    int kB = CollideKind(pair->b, pair->a);
    pair->hit = false;
    if (kA == 2 && kB == 2)
        return;
    if (pair->a->type == 4 && pair->b->type == 4 && TOWED(carA) == carB)
        return;
    if (g_app.debug.b13 && carA->m_hullReady == 1 && carB->m_hullReady == 1) {
        CVec4 pt, dir;
        float depth;
        {
            __m128 boxA[2], boxB[2];
            boxA[0] = carA->m_boxMax.v;
            CMatrix *matB = carB->m_matrix;
            boxA[1] = carA->m_boxMin.v;
            CMatrix *matA = carA->m_matrix;
            boxB[0] = carB->m_boxMax.v;
            boxB[1] = carB->m_boxMin.v;
            pair->hit = BodiesTouch(boxA, matA, (int)boxB, matB, &carB->m_invMatrix, &depth, &pt, &dir);
        }
        if (pair->hit) {
            work.f1E4 = 1;
            work.matrixA.row[3].v = _mm_add_ps(carA->m_matrix->row[3].v, (dir * depth * 0.5f).v);
            work.matrixB.row[3].v = _mm_sub_ps(carB->m_matrix->row[3].v, (dir * depth * 0.5f).v);
            work.contactPoint = pt;
            SlotAssign(work.contactNormal, -dir);
        }
    } else {
        pair->hit = SetupPair(&work, true, (CCollisionBody *)carA, (CCollisionBody *)carB);
    }
    if (!pair->hit)
        return;
    char ta = pair->a->type;
    if ((ta == 2 || ta == 0 || ta == 1) && !OBJ(pair->a)->m_crashed)
        kA = 2;
    carA->m_touchingCar = 1;
    carB->m_touchingCar = 1;
    if (work.f1E4) {
        // How far the contact pushes each car out of the other.
        __m128 offA = _mm_sub_ps(work.matrixA.row[3].v, carA->m_matrix->row[3].v);
        __m128 offB = _mm_sub_ps(work.matrixB.row[3].v, carB->m_matrix->row[3].v);
        CVec4 dA(offA);
        CVec4 dB(offB);
        if (kA == 2) {
            carB->m_pushOut.v = _mm_add_ps(carB->m_pushOut.v, _mm_sub_ps(offB, offA));
        } else if (kB == 2) {
            carA->m_pushOut.v = _mm_add_ps(carA->m_pushOut.v, _mm_sub_ps(offA, offB));
        } else {
            float r;                    // car A's share of the mass (one variable for the three arms)
            pair->RemoveSurfacePart(&dA, &dB);
            // The tow pointers must be read again after the stores to +0x130, hence _mm_store_ps.
            if (pair->a->type == 4 && TOWED(carA)) {
                float mA = TOWED(carA)->m_mass + carA->m_mass;
                r = mA / (carB->m_mass + mA);
                dA -= dB;
                _mm_store_ps((float *)&carA->m_pushOut, _mm_add_ps(carA->m_pushOut.v, (dA * (1.0f - r)).v));
                CVec4 &towA = TOWED(carA)->m_pushOut;
                towA.v = _mm_add_ps(towA.v, (dA * (1.0f - r)).v);
                carB->m_pushOut.v = _mm_add_ps(carB->m_pushOut.v, (dA * (0.0f - r)).v);
            } else if (pair->b->type == 4 && TOWED(carB)) {
                r = carA->m_mass
                    / (TOWED(carB)->m_mass + carB->m_mass
                       + carA->m_mass);
                dA -= dB;
                _mm_store_ps((float *)&carA->m_pushOut, _mm_add_ps(carA->m_pushOut.v, (dA * (1.0f - r)).v));
                _mm_store_ps((float *)&carB->m_pushOut, _mm_add_ps(carB->m_pushOut.v, (dA * (0.0f - r)).v));
                CVec4 &towB = TOWED(carB)->m_pushOut;
                towB.v = _mm_add_ps(towB.v, (dA * (0.0f - r)).v);
            } else {
                r = carA->m_mass / (carB->m_mass + carA->m_mass);
                dA -= dB;
                carA->m_pushOut.v = _mm_add_ps(carA->m_pushOut.v, (dA * (1.0f - r)).v);
                carB->m_pushOut.v = _mm_add_ps(carB->m_pushOut.v, (dA * (0.0f - r)).v);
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
    // Does a racer still driving crash too?
    float thr;
    if (SlotKindIsLow((const unsigned char *)pair->a) && !OBJ(pair->a)->m_crashed && pair->a->type != 2
        && CrashKindIsLow((const unsigned char *)pair->b) && OBJ(pair->b)->m_crashed && pair->b->type == 2)
        thr = g_crashPairCrashDepthRacer;
    else
        thr = g_crashPairCrashDepth;
    if (SlotKindIsLow((const unsigned char *)pair->a) && !OBJ(pair->a)->m_crashed && pair->depth > thr
        && pair->a->CanCollide(pair->b)) {
        struct { char kind; char one; char pad[6]; void *p8; void *pC; } info;
        void *infoPtr = 0;
        info.one = 0;
        info.kind = 0;
        info.p8 = 0;
        info.pC = 0;
        bool crash = true;
        if (CrashKindIsLow((const unsigned char *)pair->b)) {
            CRacer *racerB = carB->m_racer;
            CRacer *racerA = carA->m_racer;
            float since = 1000.0f;
            info.pC = racerB;
            infoPtr = &info;
            if (pair->a->type == 2 || pair->b->type != 2) {
                if (racerB->progress.takenDown && racerB->progress.takenDownBy == racerA) {
                    since = racerA->progress.time - racerB->progress.crashTime;
                } else {
                    float &when = racerA->progress.takedownTimes[racerB->progress.slot];
                    if (when > 0.0f)
                        since = racerA->progress.time - when;
                }
                if (since < g_crashPairTakedownGap)
                    crash = false;
            }
        }
        CEntitySlot *sb = pair->b;
        if (sb->type == 3 && (((CB3TrafficVehicle *)sb->obj)->m_flags & 8))
            crash = false;
        if (!(sb->type == 4 && (OBJ(pair->a)->m_collisionOff & 0x10)) && crash == true)
            CrashStartCall(g_crashActionDirector, (CSlotCar *)pair->a->obj, OBJ(sb)->m_racerIndex, (int)pair, (int)infoPtr);
    }
    if (pair->a->type == 6) {
        CCrashPairType6 *wa = (CCrashPairType6 *)pair->a->obj;
        if (!((CVehicle *)wa)->m_crashed && OBJ(pair->b)->m_crashed)
            wa->HitByWreck(OBJ(pair->b)->m_racerIndex, 0);
    }
    if (pair->b->type == 6) {
        CCrashPairType6 *wb = (CCrashPairType6 *)pair->b->obj;
        if (!((CVehicle *)wb)->m_crashed && OBJ(pair->a)->m_crashed)
            wb->HitByWreck(OBJ(pair->a)->m_racerIndex, 0);
    }
}

// FUNCTION: 0x00114270 InitCrashSlot
// Works out the slot's bounding box in the world (minX.., maxX..) from the object's own box and its matrix. Used for every
// type of slot, not only for crashes.
void InitCrashSlot(CEntitySlot *slot)
{
    const CMatrix *m = slot->model;
    const CVec4 *box = slot->box;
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
// Whether two entity slots may collide: not two driving traffic cars, two roadside props, or one of each; not two bodies at
// rest; not a car whose collisions are off (bit 2 of m_collisionOff); not a body outside the loaded track sections.
bool CanSlotsInteract(const CEntitySlot *slotA, const CEntitySlot *slotB)
{
    if (slotA->type == 3 && slotB->type == slotA->type)
        return false;
    if (slotA->type == 5 && slotB->type == slotA->type)
        return false;
    if (slotA->IsCar() && OBJ(slotA)->m_atRest == 1 && slotB->IsCar() && OBJ(slotB)->m_atRest == 1)
        return false;
    if (slotA->IsPlainCar() && (OBJ(slotA)->m_collisionOff & 4))
        return false;
    if (slotB->IsPlainCar() && (OBJ(slotB)->m_collisionOff & 4))
        return false;
    if (slotA->type == 5 && slotB->type == 3)
        return false;
    if (slotB->type == 5 && slotA->type == 3)
        return false;
    if (slotA->IsCar() && OBJ(slotA)->m_streamSection == -1)
        return false;
    if (slotB->IsCar() && OBJ(slotB)->m_streamSection == -1)
        return false;
    return true;
}

// FUNCTION: 0x00114730
// Turns a roadside prop into a loose object that physics moves: the slot becomes type 6 and gets the first free one of 16
// objects, else the one that was going to disappear first (its slot becomes type 8 and is removed). The loose prop also gets
// a copy of the prop's record in the table of loose props, and the record at the roadside is marked as gone (state 2).
bool DynamisePropBody(void *world, CEntitySlot *slot)
{
#define CRASH_OBJS ((CCrashObj *)((CVehicleBank *)world)->m_rumble)
    CCrashSlot6 *s = (CCrashSlot6 *)slot;
    unsigned *handle = (unsigned *)s->obj;
    int i = 0;
    unsigned __int64 bit = 1;
    SCueTable *ct = &g_crashCueTable;
    do {
        if ((((CVehicleBank *)world)->m_usedA & bit) == 0)
            break;
        bit <<= 1;
    } while (++i < 16);
    if (i == 16) {
        float best = 999999.0f;
        s->type = 6;
        int pick = 0;
        int k = 0;
        do {
            CCrashObj *p = CRASH_OBJS + k;
            if (p->m_cueFlags && !p->m_crashed && p->m_endTime < best) {
                best = p->m_endTime;
                pick = k;
            }
            k++;
        } while (k < 16);
        CEntityTable *tab = (CEntityTable *)world;
        for (k = 0; k < tab->Count(); k++) {
            if (tab->slots[k].type == 6 && tab->slots[k].obj == (CCarObject *)(CRASH_OBJS + pick)) {
                tab->slots[k].dirty = 1;
                tab->slots[k].type = 8;
                tab->slots[k].obj = 0;
                break;
            }
        }
        unsigned *owned = (CRASH_OBJS)[pick].m_cueFlags;
        int c = 0;
        for (; c < ct->count; c++) {
            if (owned == &ct->cues[c])
                break;
        }
        CCrashObj *o = CRASH_OBJS + pick;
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
    ((CVehicleBank *)world)->m_usedA |= bit;
    ct->cues[ct->count] = *handle;
    unsigned *cue = &ct->cues[ct->count];
    ct->count++;
    ((char *)handle)[3] = 2;
    ((char *)cue)[3] = 1;
    CCrashObj *n = CRASH_OBJS + i;
    n->Init(s->model, s->vec, cue);
    s->obj = n;
    return true;
}

// The game mode (CB3StageLogic, gamemodes/gamemode.h) as this file calls it: Detach = OnPreCrashReset, Attach =
// OnPostCrashReset, Active = ClearUpCrash, Mode / Kind = GetOffline / GetOnlineGameModeType.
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

// What ClearCrashingBodies (0x114D10) reads of a car.
struct CSlotCarState
{
    char        pad000[0x204];
    CMatrix    *m_matrix;               // +0x204
    char        pad208[0x218 - 0x208];
    signed char m_racerIndex;           // +0x218
    char        pad219[0x1554 - 0x219];
    char        m_removed;                 // +0x1554
};

// ---- 0x114910: turns a driving traffic car into a crashed one -----------------------------------------------
// The table's pool of crashed traffic cars and the list of those in use (m_crashed marks them).
struct CCarPoolView
{
    char     pad000[0x33780];
    CPoolCar m_pool[0x40];              // +0x33780
    char     padC4380[0xE6B80 - 0xC4380];
    CPoolCar *m_cars[0x43];             // +0xE6B80
    int      m_numCars;                 // +0xE6C8C
};
// What the function reads and clears of the driving car (a CB3TrafficVehicle).
struct COldCarView
{
    char          pad000[0x10C];
    void         *m_leader;                // +0x10C the truck that tows this one
    void         *m_trailer;                // +0x110 its trailer
    CTrafficCar  *m_route;                // +0x114 traffic route
    int           m_link;                // +0x118
    float         m_linkDist;                // +0x11C
    char          pad120[0x174 - 0x120];
    unsigned char m_flags;                // +0x174
    char          pad175[0x17A - 0x175];
    unsigned char m_placeFlags;                // +0x17A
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
    c->flow = 0.0f;
    c->exitSide = 0;
    c->exitOffset = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}
struct CTrafficAudioCar;
struct CTrafficAudioParams;
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params);    // 0x00134ED0
CVehicleStats g_vehicleStats[12];                        // 0x00479560

// FUNCTION: 0x00120ba0
// Turns a free pool car into the crashed copy of `old` (a traffic car hit by a racer): copies its definition (0x120EC0),
// the model's part and wheel matrices and the wheel radii, binds the car to them (0x122830), and sets its matrices, the
// mass and suspension (SetTrafficAudioParams, a wrong name), the moments of inertia (0x109BB0) and the speed and velocity along +Z.
bool __stdcall InitCrashRecord(CPoolCar *carp, void *oldp, int racerPoolSlot)
{
    // The parameter must be cast at each use (CAR), not copied; `i` must be declared after CopySnapshot.
#define CAR ((CVehicle *)carp)
    CB3TrafficVehicle *old = (CB3TrafficVehicle *)oldp;
    memset(&carp->m_ownDamage, 0, 0x410 * 4);
    CopySnapshot((const CCarSnapshot *)&old->m_matrix, (CCarSnapshot *)&carp->m_ownDef);
    int i = 0;
    for (; i < carp->m_ownDef.model->numParts; i++)
        carp->m_ownDamage.partBase[i] = carp->m_ownDef.model->partBase[i];
    for (i = 0; i < carp->m_ownDef.model->numWheels; i++) {
        carp->m_ownDamage.wheelMatrix[i] = carp->m_ownDef.model->wheelRest[i];
        carp->m_ownDamage.wheelRadius[i] = carp->m_ownDef.model->wheelRadius[i] * carp->m_ownDef.model->wheelScale;
    }
    carp->m_ownDef.rollSin = 0.0f;
    carp->m_ownDef.rollCos = 1.0f;
    carp->m_ownDef.pitchSin = 0.0f;
    carp->m_ownDef.pitchCos = 1.0f;
    carp->m_type = old->m_type;
    carp->m_modelIndex = old->m_modelIndex;
    CAR->BindModel(&carp->m_ownDef, &carp->m_ownDamage);
    CMatrix *snap = &carp->m_ownDef.m;
    *CAR->m_matrix = *snap;
    CAR->m_invMatrix = *snap;
    NormaliseLook(&CAR->m_invMatrix);
    SetTrafficAudioParams((CTrafficAudioCar *)carp, (const CTrafficAudioParams *)&g_vehicleStats[old->m_modelIndex]);
    CAR->SetRealisticMomentsOfInertia();
    CAR->m_comHeight = (CAR->m_boxMax.y - CAR->m_boxMin.y) * 0.3f;
    carp->m_ownDef.lights = old->m_lights;
    CAR->m_speed = old->m_speed;
    CAR->m_direction = CAR->m_matrix->row[2];
    CVec4 vel = CAR->m_direction * CAR->m_speed;
    CAR->m_velocityX = vel.x;
    CAR->m_velocityY = vel.y;
    CAR->m_velocityZ = vel.z;
    carp->m_racerSlot = (char)racerPoolSlot;
    carp->m_driver = old->m_index;
    carp->m_towPartner = 0;
    carp->m_isTrailer = 0;
    carp->m_ownDamage.payloadDropped = 0;
    SCarPartModel *model = carp->m_ownDef.model;
    if (model->numPayloads > 0)
        carp->m_ownDamage.payload = &model->payloads[old->m_payload];
    else
        carp->m_ownDamage.payload = 0;
    carp->m_sectionLoaded = 1;
    return true;
#undef CAR
}

// CrashTrafficBody must call ReleaseCar (0x1A3970) through this helper, or that function and RemoveTrafficVehicle (0x111680) change.
static __forceinline void SlotReleaseCar(COldCarView *old) { g_trafficSystem.ReleaseCar((CB3TrafficVehicle *)old, true); }

// FUNCTION: 0x00114910 ?CrashTrafficBody@CEntityTable@@QAEXPAUCEntitySlot@@HHHHH@Z
// Turns the traffic car of slot `other` into a crashed one: a free pool car becomes its copy (0x120BA0) and takes the
// slot (type 4), started as part of racer `racerSlot`'s crash (0x10E580); in the crash modes the crashbreaker's counting is
// told, with `a`. With `c` its trailer is crashed too, with `b` the truck that tows it, and the two copies are coupled. Then
// the traffic car leaves its route and is given back to the traffic system.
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
    other->model = ((CVehicle *)t->m_cars[t->m_numCars])->m_matrix;
    other->box = &((CVehicle *)t->m_cars[t->m_numCars])->m_boxMax;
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
    old->m_placeFlags |= 1;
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
// Clears up the crash of racer `racerIndex` (m_racerIndex of a body = the racer whose crash it belongs to). If the game mode
// agrees (ClearUpCrash), every body of the crash is reset: crashed traffic, loose props and loose parts leave the world, a
// network player's car is put far below the track until it is placed again. The mode is told before and after of each
// racer's car in the crash.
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
                        ((CSlotCarState *)car)->m_removed = 1;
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
// Lists for every racer the crashed traffic cars within 16 m, at most 16 of them.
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
// For each of the two cars that also touches the world (m_touching): takes out of the vector it is to be pushed by the part
// that points into the wall or ground (m_contactNormal, dot < -0.1), but keeps the vector's length; if nothing is left, the
// car is pushed back against its direction of travel.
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
                dir.v = (-carA->m_direction).v;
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
                dir.v = (-carB->m_direction).v;
            dir *= length;
            vecB->v = dir.v;
        }
    }
}
#pragma inline_depth()

// ---- 0x00115130 DoCrashBreakerBlast: the shock wave of an explosion ----------------------------------------------------
#include "core/random.h"
#include "audio/sound3d.h"
#include "camera/cartables.h"
#include "debug/entitymgr.h"
// This function's own partial layouts of the car, the entity table and its pools.
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
struct SBlastRacerId { char pad000[0x1970]; CgsID m_id; };                  // +0x1970
// A body the wave pushes: a loose prop (SBlastObjB, 0x780 bytes) or a loose car part (SBlastObjA, 0x4E0 bytes).
struct SBlastObj
{
    char    pad000[0x1CC];
    float   m_boundRadius;                      // +0x1CC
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
    unsigned char  m_driver;
    unsigned char  m_trafficIndex;

    const CMatrix &Matrix() const { return *m_matrix; }     // must be used in 0x115130
};
struct SMgrBlast
{
    char             pad0000[0xC4380];
    SBlastObjB       m_crash[32];       // +0xC4380 the props knocked loose
    SBlastObjA       m_objs[64];        // +0xD3380 the loose car parts
    SBlastCar       *m_cars[64];        // +0xE6B80 the crashed traffic cars
    char             padE6C80[0xE6C8C - 0xE6C80];
    int              m_carCount;        // +0xE6C8C
    char             padE6C90[0xE9C98 - 0xE6C90];
    unsigned __int64 m_used;            // +0xE9C98 in-use mask of m_objs
    unsigned __int64 m_usedCrash;       // +0xE9CA0 in-use mask of m_crash
    unsigned char    m_ids[4];          // +0xE9CA8 traffic cars that already made a wave (0xFF = free)
};
typedef char CheckOff_SMgrBlast[offsetof(SMgrBlast, m_objs) == 0xD3380 && offsetof(SMgrBlast, m_cars) == 0xE6B80
                                && offsetof(SMgrBlast, m_carCount) == 0xE6C8C && offsetof(SMgrBlast, m_ids) == 0xE9CA8 ? 1 : -1];
#define g_blastMgr (*(SMgrBlast *)&g_carMgr)    // the manager object 0x0064B310 under this file's view
struct SBlastTune { float force; float range; };
extern SBlastTune g_blastTable[];       // 0x005A8D18 per player car: force, range of its crashbreaker
extern float g_blastRangeB;             // 0x003EBE84 20 m, with `narrow`
extern float g_blastRangeA;             // 0x003EBE88 30 m, with `wide`
extern float g_blastForceB;             // 0x003EBE8C 2
extern float g_blastForceA;             // 0x003EBE90 3
extern int   g_blastDirs;               // 0x003EBE94 6 ways a car is made to turn over, one after the other
#include "core/vec4init.h"
extern const CVec4F kPartAxisX;  // 0x0040ADE0 (1,0,0,0)
extern float g_blastDebrisScale;        // 0x003EBE98 35
extern float g_blastSpinScale;          // 0x003EBE9C 0.35
struct CSlotCar;

// One loose prop or part inside the radius is thrown away from the centre and up, off its own centre by a random amount so
// that it spins.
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
// The shock wave of a crashbreaker, or with `wide` of a traffic vehicle that explodes (0x10EC10); each traffic car makes one
// only once. Driving traffic in range crashes; crashed traffic, loose props and loose parts are thrown away, the harder the
// nearer; the car itself goes to its last damage state, from this place and time on. The four nearest cars driven by a local
// player (m_driverKind 1) should follow it, but m_cars only holds crashed traffic (kind 4), so nearCount stays 0.
// Every local here must stay as it is (also `dist` in the traffic loop): any edit above the two pool loops can change their
// code.
void __stdcall DoCrashBreakerBlast(CCarMgr *mgrIn, CCarView *carIn, bool wide, bool narrow)
{
    SMgrBlast *mgr = (SMgrBlast *)mgrIn;
    CVec4 myPos = ((SBlastCar *)carIn)->Matrix().row[3];
    CVec4 d, rv;                           // push direction (cars and pools) and random offset (pools), see BlastObject
    int nearCount = 0;
    if (((SBlastCar *)carIn)->m_driverKind == 4) {
        unsigned char cid = ((SBlastCar *)carIn)->m_driver;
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
    // Driving traffic (flag 1 = in use, 2 = crashed already).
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
    // Crashed traffic: thrown away and up (0x10), then a second kick that turns it over, and it loses all its parts. The
    // explosive kind of vehicle goes to its last damage state too when it is within half the range.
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
    // Loose parts, then loose props. The loops must name the manager object itself, not the parameter.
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

// 0x0012FA40 (physics/partdamage.cpp): applies one hit to a car's body.
void __stdcall ImpactVehicleDeform(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70

// The game mode again (CB3StageLogic). Slot 42 (+0xA8) is UseCrashBattleScoring there; it has nothing to do with replays.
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
// Two entity slots whose boxes overlap: runs the handler for their types, with the slots swapped where it wants them the
// other way round. If they really touch and both are crashed cars, both are damaged (0x12FA40), and in a crash battle
// (`scoreHeat`) the added damage is shared out between the players. `replay` = a crash mode, not a replay; `heat` = the
// car's damage before the hit.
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
        if (!OBJ(a)->m_crashed && !OBJ(b)->m_crashed) {
            RaceCarRaceCarResponse(this);
        } else {
            if (!OBJ(b)->m_crashed)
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
    if (!OBJ(a)->m_crashed || !OBJ(b)->m_crashed)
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
        owner = g_trafficCarIds[((CPoolCar *)carA)->m_modelIndex];
        cval = ((CPoolCar *)carA)->m_type;
        if (CrashKindIsLow((const unsigned char *)b))
            CallClearTowing(carA, replay, dmgA, (char *)b->obj);
        else
            CallClearTowing(carA, replay, dmgA, 0);
    } else {
        owner = RACER_CAR_ID(((CVehicle *)carA)->m_racer);
        cval = 1;
    }
    if (scoreHeat)
        heat = ((SCarDamage *)dmgA)->fx.totalWear;
    ImpactVehicleDeform(dmgA, cval, &((SCarDamage *)dmgA)->fx, carA, def, owner, a->type, 0, &point, &dir, depth, 0);
    if (scoreHeat) {
        fA = ((SCarDamage *)dmgA)->fx.totalWear - heat;
        if (fA < 0.0f)
            fA = 0.0f;
    }
    CCarView *carB = (CCarView *)b->obj;
    CCarDamageView *dmgB = carB->m_damage;
    def = carB->m_def;
    if (b->type == 4) {
        owner = g_trafficCarIds[((CPoolCar *)carB)->m_modelIndex];
        cval = ((CPoolCar *)carB)->m_type;
        if (CrashKindIsLow((const unsigned char *)a))
            CallClearTowing(carB, replay, dmgB, (char *)a->obj);
        else
            CallClearTowing(carB, replay, dmgB, 0);
    } else {
        owner = RACER_CAR_ID(((CVehicle *)carB)->m_racer);
        cval = 1;
    }
    if (scoreHeat)
        heat = ((SCarDamage *)dmgB)->fx.totalWear;
    ImpactVehicleDeform(dmgB, cval, &((SCarDamage *)dmgB)->fx, carB, def, owner, b->type, 0, &point, &-dir, depth, 0);
    if (scoreHeat) {
        fB = ((SCarDamage *)dmgB)->fx.totalWear - heat;
        if (fB < 0.0f)
            fB = 0.0f;
        g_breakerState.ShareContact((char *)carA, fA, fB, (char *)carB);
    }
    HandleCrashingVehicleVehicleCollision((CRandom *)g_crashActionDirector, (SCrashHit *)this);
}
#pragma inline_depth()

// ---- 0x110AF0: the entity table's per-frame update ---------------------------------------------------------
// Called by CB3World's update (0x1AA85A) with g_world+0x3C910.
// Works out every slot's bounding box, sorts the ends of the boxes along x and goes along them to find the pairs of
// slots that overlap (at most 0x100), runs the bodies' pre-step (vtable +0x10), then the contact handlers, the lists of
// crashed cars near each racer, the crash director, the update of every car, loose prop and loose part (vtable slot 0),
// and the damage of racers' wrecks that lie against a wall.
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

// The virtual functions of a body (CB3CollidingBody) that the update calls.
struct CBankObject
{
    virtual void Update(float dt);      // slot 0
    virtual void Release();
    virtual void StartCrashing();
    virtual void StopCrashing();
    virtual void PreStep();             // slot 4 (+0x10)
};

#define BANK ((CVehicleBank *)bank)
#define BANK_SLOTS (((CEntityTable *)bank)->slots)

// The entity type (CEntitySlot::type) of a racer's car, from who drives it (+0x1920). It has nothing to do with debris.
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
// The update described above. `active` = the slots whose box has begun but not ended yet along x.
void __stdcall UpdateEntityPhysics(void *bankp, float dt)
{
    char *bank = (char *)bankp;
    short active[256];
    int numActive = 0;
    CEntitySlot *s = BANK_SLOTS;
    for (int i = 0; i < BANK->m_numSlots; s++, i++) {
        if (s->type != 5)
            InitCrashSlot(s);
    }
#define sweep (BANK->m_sweep)      // must not be a local
    for (int i = 0; i < BANK->m_numSweep; i++) {
        SSweepEnd *w = &sweep[i];
        CEntitySlot *s = &BANK_SLOTS[w->slot];
        if (w->isMin)
            w->xbits = *(int *)&s->minX;
        else
            w->xbits = *(int *)&s->maxX;
    }
    qsort(sweep, BANK->m_numSweep, 8, (int (__cdecl *)(const void *, const void *))CompareFloatsDescending);
    BANK->m_numContacts = 0;
    CSlotContact *contacts = BANK->m_contacts;
    for (int e = 0; e < BANK->m_numSweep; e++) {
        short *cur = &sweep[e].slot;
        if (sweep[e].isMin) {
            for (int k = 0; k < numActive; k++) {
                short ia = *cur, ib = active[k];
                if (BANK_SLOTS[ia].maxZ > BANK_SLOTS[ib].minZ && BANK_SLOTS[ib].maxZ > BANK_SLOTS[ia].minZ &&
                    CanSlotsInteract(&BANK_SLOTS[ia], &BANK_SLOTS[ib]) &&
                    BANK_SLOTS[ia].f24 > BANK_SLOTS[ib].f14 && BANK_SLOTS[ib].f24 > BANK_SLOTS[ia].f14) {
                    if (BANK->m_numContacts < 0x100) {
                        contacts[BANK->m_numContacts].b = &BANK_SLOTS[Max(ia, ib)];
                        contacts[BANK->m_numContacts].a = &BANK_SLOTS[Min(ia, ib)];
                        BANK->m_numContacts++;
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
    for (int i = 0; i < BANK->m_numSlots; i++) {
        CEntitySlot *s = &BANK_SLOTS[i];
        char t = s->type;
        if (s->IsCar()) {
            CVehicle *obj = OBJ(s);
            if ((!obj->m_atRest || t == 7) && !s->dirty)
                ((CBankObject *)obj)->PreStep();
            OBJ(s)->m_touchingCar = 0;
        }
    }
    for (int i = 0; i < BANK->m_numContacts; i++)
        contacts[i].CollideAndRespond(bank);
    for (int i = 0; i < BANK->m_numCars[0]; i++)
        ((CVehicle *)BANK->m_primary[i])->m_collisionOff = 0;
    for (int i = 0; i < BANK->m_numCars[1]; i++)
        ((CVehicle *)&BANK->m_groupA[i])->m_collisionOff = 0;
    for (int i = 0; i < BANK->m_numCars[2]; i++)
        ((CVehicle *)&BANK->m_groupB[i])->m_collisionOff = 0;
    for (int i = 0; i < BANK->m_numCars[3]; i++)
        ((CVehicle *)BANK->m_crashed[i])->m_collisionOff = 0;
    BuildNearLists((CProximityTable *)bank);
    UpdateCrashDirector((CRecordTable *)g_crashActionDirector, dt);
    for (int i = 0; i < BANK->m_numCars[0]; i++)
        ((CBankObject *)BANK->m_primary[i])->Update(dt);
    for (int i = 0; i < BANK->m_numCars[1]; i++)
        ((CBankObject *)&BANK->m_groupA[i])->Update(dt);
    for (int i = 0; i < BANK->m_numCars[2]; i++)
        ((CBankObject *)&BANK->m_groupB[i])->Update(dt);
    for (int i = 0; i < BANK->m_numCars[3]; i++)
        ((CBankObject *)BANK->m_crashed[i])->Update(dt);
    unsigned __int64 bit = 1;
    for (int i = 0; i < 32; i++) {
        if (BANK->m_usedA & bit)
            ((CBankObject *)BANK->m_rumble[i])->Update(dt);
        bit <<= 1;
    }
    unsigned __int64 bitB = 1;
    for (int i = 0; i < 64; i++) {
        if (BANK->m_usedB & bitB)
            ((CBankObject *)BANK->m_rumbleB[i])->Update(dt);
        bitB <<= 1;
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CVehicle *car = (CVehicle *)BANK_SLOTS[i].obj;
        if (car->m_touching && car->m_contactKind == 1 && car->m_crashed) {
            CRacer *racer = car->m_racer;
            float strength = car->m_hitStrength;
            int kind = DebrisKind(racer->progress.kind);
            SCarDamage *damage = car->m_damage;
            ImpactVehicleDeform((CCarDamageView *)damage, 0xC, &damage->fx, (CCarView *)car, (CCarDef *)car->m_def,
                             RACER_CAR_ID(racer), kind, 1,
                             &car->m_contactPoint, &car->m_contactNormal, strength, 0);
            car->m_damage->fx.wreckOnWall = 1;
        } else {
            car->m_damage->fx.wreckOnWall = 0;
        }
    }
}
#undef BANK_SLOTS
#undef BANK

// ==== data this file owns, in the original's order ====
int g_aiPhysicsMonitorId = -1;                                // 0x003EBDC0
int g_3EBDC4 = 1;                                        // 0x003EBDC4 (nothing reads it)
extern const char *g_cadCfgPath;
const char *g_cadCfgPath = "../Export/ValueDB/Physics/cad.cfg"; // 0x003EBDC8
int g_physicsMonitorIds[28] = {                              // 0x003EBDCC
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
float g_bodyBodyFriction = -0.2f;                                  // 0x003EBE78 (nothing reads it)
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
bool g_aiPhysicsRegistered = false;                             // 0x004A1D8C
float g_crashPairRestitution = 0.0f;                     // 0x004A1D98
int g_netClockTick = 0;                                  // 0x004A1D9C
// ==== end of data ====
