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
#include "vehicle/entitycontacts.h"
#include "vehicle/poolcar.h"
#include "game/racers.h"
#include "core/conv.h"
#include "core/vec2.h"
#include "core/maths.h"
#include "traffic/carview.h"
#include "fx/fxtypes.h"
#include "world/trafficsystem.h"
#include "traffic/trafficcar.h"
#include "app/racetask.h"
#include "vehicle/vehiclesim.h"
#include "gamemodes/offlinemodes.h"
#include "vehicle/collidingbody.h"
#include "vehicle/playercar.h"
#include "render/viewrender.h"
#include "vehicle/snapshotbuffer.h"
#include "vehicle/carentity.h"
#include "world/eventmarkers.h"         // CStartPlace
#include "vehicle/crashdirector.h"
#include "world/trafficlight.h"
#include "gamemodes/onlinemodeglobals.h"
#include "physics/cardamage.h"
#include "game/b3game.h"

// The file's own constants, in the original's order; keep the names. Both tables go by CEntitySlot::Category. The first:
// whether a car of the row's category crashes when it hits one of the column's. The second is explained at CollideKind.
extern const bool g_collideTable[7][7] = { { true, true, true, true, true, true, false }, { false, false, false, false, false, false, false }, { true, false, false, true, false, false, false } };   // 0x0039AE50 who can crash with whom, by slot category
extern const int g_collideKind[7][7] = { { 0, 1, 0, 0, 1, 1, 0 }, { 2, 0, 2, 2, 0, 2, 0 }, { 3, 3, 3, 3, 3, 3, 3 }, { 0, 1, 0, 0, 1, 1, 0 }, { 2, 0, 2, 2, 0, 2, 2 }, { 2, 2, 2, 2, 2, 2, 0 } };   // 0x0039AE88
const float krContactSlack = -0.1f;

// A constant the original's file also has; where it is read is not known. This function only keeps it in the file.
inline float UnplacedConstants371(float r) { return r * krContactSlack; }

#include "physics/impactbody.h"

// FUNCTION: 0x0010fb20 ?IsBody@CEntitySlot@@QBE_NXZ
HEADER_INLINE(bool CEntitySlot::IsBody() const)

// FUNCTION: 0x0010fb50 ?IsCar@CEntitySlot@@QBE_NXZ
HEADER_INLINE(bool CEntitySlot::IsCar() const)

// FUNCTION: 0x0010fb70 ?GetShape@CEntitySlot@@QBEPAUCDebugShape@@XZ
CDebugShape *CEntitySlot::GetShape() const
{
    CDebugShape *shape = 0;
    if (type == SLOTTYPE_TRAFFIC) {
        if (obj->body)
            return &obj->body->shape;
    } else if (IsBody()) {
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
#include "vehicle/vehiclebank.h"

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
// Closest points between two segments A (startA to endA) and B in 2D (clamped projections of each end onto the other
// segment). Returns the distance; outA/outB get the two points, tA/tB their parameters along each segment
// (0 and 1 for end points). Pairs at right angles (|dirA.dirB| <= 1.5e-5), or of no length, return 1000.
// The locals must be reused for both halves, and 1.0f / lenSq must be written out in both clamps.
float SegmentSegmentDistance(const CVec2 *startA, const CVec2 *endA, float *tA, float *tB,
                             const CVec2 *startB, const CVec2 *endB, CVec2 *outA, CVec2 *outB)
{
    CVec2 dirA = *endA - *startA;
    CVec2 dirB = *endB - *startB;
    if (1.52587890625e-05f >= Abs(DotYX(dirB, dirA)))
        return 1000.0f;
    // The two ends of B against A ..
    float lenSq = DotXY(dirA, dirA);
    CVec2 fromStart = *startB - *startA;
    float along = DotXY(fromStart, dirA);
    fromStart = *endB - *startA;
    float shareStartB = ClampF(1.0f / lenSq * along, 0.0f, 1.0f);
    float shareEndB = ClampF(1.0f / lenSq * DotXY(fromStart, dirA), 0.0f, 1.0f);
    CVec2 footStart = SumXY(dirA * shareStartB, *startA);
    CVec2 footEnd = SumXY(dirA * shareEndB, *startA);
    CVec2 gap = *startB - footStart;
    *outA = footStart;
    *outB = *startB;
    *tA = shareStartB;
    *tB = 0.0f;
    float best = LenSq(gap);
    gap = *endB - footEnd;
    float distSq = LenSq(gap);
    if (best > distSq) {
        *outA = footEnd;
        *outB = *endB;
        best = distSq;
        *tA = shareEndB;
        *tB = 1.0f;
    }
    // .. and the two ends of A against B.
    lenSq = DotXY(dirB, dirB);
    fromStart = *startA - *startB;
    along = DotXY(fromStart, dirB);
    fromStart = *endA - *startB;
    float shareStartA = ClampF(1.0f / lenSq * along, 0.0f, 1.0f);
    float shareEndA = ClampF(1.0f / lenSq * DotXY(fromStart, dirB), 0.0f, 1.0f);
    footStart = SumXY(dirB * shareStartA, *startB);
    footEnd = SumXY(dirB * shareEndA, *startB);
    gap = *startA - footStart;
    distSq = LenSq(gap);
    if (best > distSq) {
        *outA = *startA;
        *outB = footStart;
        best = distSq;
        *tA = 0.0f;
        *tB = shareStartA;
    }
    gap = *endA - footEnd;
    distSq = LenSq(gap);
    if (best > distSq) {
        *outA = *endA;
        *outB = footEnd;
        *tA = 1.0f;
        best = distSq;
        *tB = shareEndA;
    }
    return Sqrt(best);
}

// FUNCTION: 0x00110280
// Puts the entity table into its first state when it is built: every car (with who drives it), loose prop and loose part of
// the pools, the counts, and the six records of car tuning.
void __stdcall ResetVehicleBank(CVehicleBank *bank)
{
    for (int i = 0; i < 2; i++)
        ((CVehicle *)bank->m_localCars[i])->SetUpLocalCar();
    for (int i = 0; i < 5; i++) {
        CVehicle *car = (CVehicle *)&bank->m_aiCars[i];
        ConstructVehiclePhysics(car);
        car->m_numWheels = 4;
        car->m_numWheelsCopy = 4;
        car->m_tuning = 0;
        car->m_driverKind = DRIVERKIND_AI;
        if (g_aiPhysicsMonitorId == -1)
            g_aiPhysicsMonitorId = 0;
        if (!g_aiPhysicsRegistered)
            g_aiPhysicsRegistered = true;
    }
    for (int i = 0; i < 5; i++) {
        CVehicle *car = (CVehicle *)&bank->m_networkCars[i];
        ConstructVehiclePhysics(car);
        car->m_numWheels = 4;
        car->m_numWheelsCopy = 4;
        car->m_tuning = 0;
        car->m_driverKind = DRIVERKIND_NETWORK;
    }
    for (int i = 0; i < 0x40; i++) {
        CVehicle *extraCar = (CVehicle *)&bank->m_trafficWrecks[i];
        ConstructVehiclePhysics(extraCar);
        extraCar->m_driverKind = DRIVERKIND_TRAFFIC;
    }
    for (int i = 0; i < 0x20; i++)
        ConstructProp(&bank->m_looseProps[i]);
    for (int i = 0; i < 0x40; i++)
        ConstructBodyPart(&bank->m_bodyParts[i]);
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
    CVehicleTuning **slot = g_tuningBank.m_unusedSlots;                 // must be declared before `record`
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
typedef char CheckG[offsetof(CVehicleBank, m_aiCars) == 0x26120 ? 1 : -1];
typedef char CheckH[offsetof(CVehicleBank, m_networkCars) == 0x2CCA0 ? 1 : -1];
typedef char CheckE[offsetof(CVehicleBank, m_numContacts) == 0xE9C90 ? 1 : -1];
typedef char CheckI[offsetof(CVehicleBank, m_numCars) == 0xE6C80 ? 1 : -1];

// What 0x110420 reaches through the prop lists (partial layouts).
struct SPropRecord { unsigned short m_id; unsigned char m_type; unsigned char pad03; };    // 4 bytes (m_id: its matrix)
#define g_netPlayers IN_OBJECT(g_netSession, 0x8, int *(*)[])  // 0x00572988 (g_netSession.m_players)
#define g_numPropTypes IN_OBJECT(g_world, 0x128c86, unsigned char *)  // 0x00737686
#define g_propCounts IN_OBJECT(g_world, 0x128c88, unsigned char ***)  // 0x00737688
#define g_propLists IN_OBJECT(g_world, 0x128c8c, SPropRecord ****)  // 0x0073768C
#define g_propMatrices IN_OBJECT(g_world, 0x128c78, char **)  // 0x00737678 (0x40 bytes per matrix)
// The net racer slots at 0x0074A7C0 (right after the AI drivers, g_raceState.aiDrivers[5]), counted by g_raceState+0x44.
#define NetRacerSlots() ((CNetRacerSlot *)&g_raceState.aiDrivers[5])
// 28 variables of their own (0x3EBDCC-0x3EBE38), not an array: an array of this size would stand on a multiple of 8.
extern int g_physicsMonitorId3, g_physicsMonitorId4, g_physicsMonitorId5, g_physicsMonitorId6, g_physicsMonitorId7, g_physicsMonitorId8,
    g_physicsMonitorId9, g_physicsMonitorId10, g_physicsMonitorId11, g_physicsMonitorId12, g_physicsMonitorId13, g_physicsMonitorId14,
    g_physicsMonitorId15, g_physicsMonitorId16, g_physicsMonitorId17, g_physicsMonitorId18, g_physicsMonitorId19, g_physicsMonitorId20,
    g_physicsMonitorId21, g_physicsMonitorId22, g_physicsMonitorId23, g_physicsMonitorId24, g_physicsMonitorId25, g_physicsMonitorId26,
    g_physicsMonitorId27, g_physicsMonitorId28, g_physicsMonitorId29, g_physicsMonitorId30;
#define PhysicsMonitorId(i) g_physicsMonitorId##i   // i counts from 0x003EBDC0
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
static __forceinline CPlayerCarView *LocalCarAt(int i)
{
    return i < g_numPlayers ? &g_firstPlayerCar + i : 0;
}

// The prop types, counts, records and matrices read here are fields of g_crashPropTable 0x737674 (world/entitymgr.h).
// FUNCTION: 0x00110420 ResetEntityTable
// Resets the whole entity table of the world: empties the lists and the pools of wrecks, loose props and loose parts (of the
// racers' cars it clears only the pointers to the wheels' matrices), gives every racer's car its slot, and a slot to
// each prop at the roadside (SLOTTYPE_PROP): in the crash modes only to the props of 19 track sections, from the one behind
// the player on; in Road Rage to none; else to those of all sections.
bool ResetEntityTable(CVehicleBank *bank)
{
    EntityTableAlign16();
    // Monitor numbers that are still -1 become 0 (what is left of a performance monitor that the retail game does not have).
    if (PhysicsMonitorId(3) == -1)
        PhysicsMonitorId(3) = 0;
    if (PhysicsMonitorId(5) == -1)
        PhysicsMonitorId(5) = 0;
    if (PhysicsMonitorId(4) == -1)
        PhysicsMonitorId(4) = 0;
    if (PhysicsMonitorId(6) == -1)
        PhysicsMonitorId(6) = 0;
    if (PhysicsMonitorId(7) == -1)
        PhysicsMonitorId(7) = 0;
    if (PhysicsMonitorId(30) == -1)
        PhysicsMonitorId(30) = 0;
    if (PhysicsMonitorId(18) == -1)
        PhysicsMonitorId(18) = 0;
    if (PhysicsMonitorId(20) == -1)
        PhysicsMonitorId(20) = 0;
    if (PhysicsMonitorId(8) == -1)
        PhysicsMonitorId(8) = 0;
    if (PhysicsMonitorId(19) == -1)
        PhysicsMonitorId(19) = 0;
    if (PhysicsMonitorId(21) == -1)
        PhysicsMonitorId(21) = 0;
    if (PhysicsMonitorId(9) == -1)
        PhysicsMonitorId(9) = 0;
    if (PhysicsMonitorId(13) == -1)
        PhysicsMonitorId(13) = 0;
    if (PhysicsMonitorId(14) == -1)
        PhysicsMonitorId(14) = 0;
    if (PhysicsMonitorId(15) == -1)
        PhysicsMonitorId(15) = 0;
    if (PhysicsMonitorId(17) == -1)
        PhysicsMonitorId(17) = 0;
    if (PhysicsMonitorId(16) == -1)
        PhysicsMonitorId(16) = 0;
    if (PhysicsMonitorId(10) == -1)
        PhysicsMonitorId(10) = 0;
    if (PhysicsMonitorId(11) == -1)
        PhysicsMonitorId(11) = 0;
    if (PhysicsMonitorId(12) == -1)
        PhysicsMonitorId(12) = 0;
    if (PhysicsMonitorId(25) == -1)
        PhysicsMonitorId(25) = 0;
    if (PhysicsMonitorId(22) == -1)
        PhysicsMonitorId(22) = 0;
    if (PhysicsMonitorId(23) == -1)
        PhysicsMonitorId(23) = 0;
    if (PhysicsMonitorId(24) == -1)
        PhysicsMonitorId(24) = 0;
    if (PhysicsMonitorId(26) == -1)
        PhysicsMonitorId(26) = 0;
    if (PhysicsMonitorId(29) == -1)
        PhysicsMonitorId(29) = 0;
    if (PhysicsMonitorId(27) == -1)
        PhysicsMonitorId(27) = 0;
    if (PhysicsMonitorId(28) == -1)
        PhysicsMonitorId(28) = 0;
    {
        int *p = (int *)((CVehicle *)bank->m_localCars)->m_wheelMounts;
        int n = 2;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(bank->m_localCars[0]));
        } while (--n);
    }
    {
        int *p = (int *)((CVehicle *)bank->m_aiCars)->m_wheelMounts;
        int n = 5;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(CBankCarA));
        } while (--n);
    }
    {
        int *p = (int *)((CVehicle *)bank->m_networkCars)->m_wheelMounts;
        int n = 5;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(CBankCarB));
        } while (--n);
    }
    {
        int *p = (int *)((CVehicle *)bank->m_trafficWrecks)->m_wheelMounts;
        int n = 64;
        do {
            Clear6(p);
            p = (int *)((char *)p + sizeof(CPoolCar));
        } while (--n);
    }
    memset(&bank->m_blastIds, 0xFF, sizeof(bank->m_blastIds));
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
        CPoolCar *e = &bank->m_trafficWrecks[i];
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
        ConstructProp(&bank->m_looseProps[i]);
    for (int i = 0; i < 0x40; i++)
        ConstructBodyPart(&bank->m_bodyParts[i]);
    for (int i = 0; i < 6; i++) {
        bank->m_numNear[i] = 0;
        memset(bank->m_near[i], 0, 6);
    }
    CEntityTable *table = (CEntityTable *)bank;
    bank->m_numCars[0] = g_raceState.numLocal;
    for (int i = 0; i < bank->m_numCars[0]; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        table->InitRacerSlot(racer, i);
        racer->progress.car = (CCarEntity *)bank->m_localCars[i];
        bank->m_numSlots++;
    }
    bank->m_numCars[1] = g_raceState.numAIDrivers;
    for (int i = 0; i < bank->m_numCars[1]; i++) {
        CAIDriverSlot *drv = &g_raceState.aiDrivers[i];
        table->InitRacerSlot((CRacer *)drv, i);
        ((CRacer *)drv)->progress.car = (CCarEntity *)&bank->m_aiCars[i];
        bank->m_numSlots++;
    }
    bank->m_numCars[2] = g_raceState.numNet;
    for (int i = 0; i < bank->m_numCars[2]; i++) {
        CNetRacerSlot *net = &NetRacerSlots()[i];
        table->InitRacerSlot((CRacer *)net, i);
        ((CNetPlayer *)g_netPlayers[net->m_player])->m_car = (CCarEntity *)&bank->m_networkCars[i];
        bank->m_numSlots++;
    }
    if (!g_session->mode->IsRoadRage()) {
        CB3StageLogic *mode = g_session ? g_session->mode : 0;
        int start;
        int n;                          // sections to walk
        if (mode && (mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE
                     || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE)) {
            CPlayerCarView *local = LocalCarAt(0);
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
            for (int i = 0; i < g_numPropTypes; i++) {
                // The volatile read of sec must stay: sec and the row must be loaded again at every test
                // (0x1109E4, 0x110A62).
                for (int j = 0; j < g_propCounts[*(MATCH_VOLATILE int *)&sec][i]; j++) {
                    SPropRecord *rec = &g_propLists[sec][i][j];
                    CEntitySlot *slot = &table->slots[bank->m_numSlots];
                    slot->obj = (CCarObject *)rec;
                    slot->type = SLOTTYPE_PROP;
                    slot->model = (const CMatrix *)(g_propMatrices + (rec->m_id << 6));
                    slot->box = (const CVec4 *)(g_streamIndex->m_propBoxes + rec->m_type * 0x70);
                    slot->dirty = 0;
                    slot->index = 0;
                    UpdateSlotBounds(slot);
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
// Sorts in ascending order (for qsort).
int __cdecl CompareFloatsAscending(const float *a, const float *b)
{
    if (*b > *a)
        return -1;
    return 1;
}

// FUNCTION: 0x00111140
// Releases every object of the table's pools (the first three are filled up to their counts).
void ReleasePools(CVehicleBank *t)
{
    for (int i = 0; i < t->m_numCars[0]; i++)
        ((CBodySlots *)&t->m_localCars[i])->Release();
    for (int i = 0; i < t->m_numCars[1]; i++)
        ((CBodySlots *)&t->m_aiCars[i])->Release();
    for (int i = 0; i < t->m_numCars[2]; i++)
        ((CBodySlots *)&t->m_networkCars[i])->Release();
    for (int i = 0; i < 0x40; i++)
        ((CBodySlots *)&t->m_trafficWrecks[i])->Release();
    for (int i = 0; i < 0x20; i++)
        ((CBodySlots *)&t->m_looseProps[i])->Release();
    for (int i = 0; i < 0x40; i++)
        ((CBodySlots *)&t->m_bodyParts[i])->Release();
}

// FUNCTION: 0x00111850 RetireFinishedSlots
// Removes every slot flagged dirty: gives its object back to its pool, takes a crashed traffic car off the list of those
// and a loose prop out of the prop table, and moves the last slot down into the hole.
void RetireFinishedSlots(CVehicleBank *t)
{
    CEntitySlot *s;
    CEntitySlot *last;
    int n;
    int i = 0;
    while (i < t->m_numSlots) {
        s = &t->m_slots[i];
        if (s->dirty == 1) {
            t->m_numSlots--;
            if (s->type == SLOTTYPE_WRECK) {
                if (g_onlineStage)
                    g_trafficDrivers[((CPoolCar *)s->obj)->m_driver].m_entitySlot = 0;
                s->obj->Reset();
                for (n = 0; n < t->m_numCars[3]; n++) {
                    if (t->m_crashed[n] == (CPoolCar *)s->obj)
                        break;
                }
                int lastObj = t->m_numCars[3] - 1;
                t->m_numCars[3] = lastObj;
                t->m_crashed[n] = t->m_crashed[lastObj];
            } else if (s->type == SLOTTYPE_LOOSE_PROP) {
                CCrashObj *object = (CCrashObj *)s->obj;
                SLoosePropTable *table = &g_loosePropTable;
                unsigned *prop = object->m_prop;
                int entry = 0;
                if (table->count > 0) {
                    unsigned *p = table->props;
                    do {
                        if (prop == p)
                            break;
                        entry++;
                        p++;
                    } while (entry < table->count);
                }
                table->count--;
                unsigned *dst = &table->props[entry];
                *dst = table->props[table->count];
                int k = 0;
                CCrashObj *other = t->m_looseProps;     // the object whose prop stood last in the table
                do {
                    if (other->m_prop == &table->props[table->count]) {
                        t->m_looseProps[k].m_prop = dst;
                        break;
                    }
                    k++;
                    other++;
                } while (k < 0x20);
                t->m_usedProps &= ~((unsigned __int64)1 << s->index);
                ((CBodySlots *)object)->Release();
            } else if (s->type == SLOTTYPE_PART) {
                t->m_usedParts &= ~((unsigned __int64)1 << s->index);
                ((CBodySlots *)s->obj)->Release();
            }
            UnlinkSlot((CEntityTable *)t, i);
            if (i != t->m_numSlots) {
                last = &t->m_slots[t->m_numSlots];
                s->type = last->type;
                s->dirty = last->dirty;
                s->index = last->index;
                s->model = last->model;
                s->box = last->box;
                s->obj = last->obj;
                *(CVec4 *)&s->minX = *(CVec4 *)&last->minX;
                *(CVec4 *)&s->maxX = *(CVec4 *)&last->maxX;
                if (s->type == SLOTTYPE_TRAFFIC) {
                    ((CB3TrafficVehicle *)s->obj)->m_entitySlot = (int)s;
                } else if (g_onlineStage && s->type == SLOTTYPE_WRECK) {
                    g_trafficDrivers[((CPoolCar *)s->obj)->m_driver].m_entitySlot = (int)s;
                }
            }
        } else {
            i++;
        }
    }
}

// FUNCTION: 0x00111ac0
// Appends the min and max ends of a slot's x, y and z extents to the lists of the three axes. Only the x list is sorted later.
void LinkSlot(CEntityTable *table, int slotIndex)
{
    CVehicleBank *view = (CVehicleBank *)table;
    float xMin = table->slots[slotIndex].minX, xMax = table->slots[slotIndex].maxX;
    SAxisEnd *end = &view->m_sweep[0][view->m_numSweep];
    end->id = (unsigned short)slotIndex;
    end->value = xMin;
    end->isMin = 1;
    end = &view->m_sweep[0][view->m_numSweep + 1];
    end->id = (unsigned short)slotIndex;
    end->value = xMax;
    end->isMin = 0;
    float yMin = table->slots[slotIndex].minY, yMax = table->slots[slotIndex].maxY;
    end = &view->m_sweep[1][view->m_numSweep];
    end->id = (unsigned short)slotIndex;
    end->value = yMin;
    end->isMin = 1;
    end = &view->m_sweep[1][view->m_numSweep + 1];
    end->id = (unsigned short)slotIndex;
    end->value = yMax;
    end->isMin = 0;
    float zMin = table->slots[slotIndex].minZ, zMax = table->slots[slotIndex].maxZ;
    end = &view->m_sweep[2][view->m_numSweep];
    end->id = (unsigned short)slotIndex;
    end->value = zMin;
    end->isMin = 1;
    end = &view->m_sweep[2][view->m_numSweep + 1];
    end->id = (unsigned short)slotIndex;
    end->value = zMax;
    end->isMin = 0;
    view->m_numSweep += 2;
}

// FUNCTION: 0x00111bd0
// Removes the two link entries of slot 'index' from each axis list, then renames the last slot's entries to 'index'.
void UnlinkSlot(CEntityTable *table, int index)
{
    CVehicleBank *view = (CVehicleBank *)table;
    for (int axis = 0; axis < 3; axis++) {
        int pos = 0;
        while ((short)view->m_sweep[axis][pos].id != index)
            pos++;
        if ((short)view->m_sweep[axis][pos + 1].id != index) {
            do {
                view->m_sweep[axis][pos] = view->m_sweep[axis][pos + 1];
                pos++;
            } while ((short)view->m_sweep[axis][pos + 1].id != index);
        }
        for (; pos < view->m_numSweep - 2; pos++)
            view->m_sweep[axis][pos] = view->m_sweep[axis][pos + 2];
    }
    view->m_numSweep -= 2;
    for (int axis = 0; axis < 3; axis++) {
        for (int pos = 0; pos < view->m_numSweep; pos++) {
            if ((short)view->m_sweep[axis][pos].id == view->m_numSlots)
                view->m_sweep[axis][pos].id = (unsigned short)index;
        }
    }
}

// FUNCTION: 0x00111340 AddBodyPart
// Makes a part that came off `car` a loose object with an entity slot (SLOTTYPE_PART). When all 64 objects are taken, the one
// that has been loose longest is taken over: the car it came from counts that part as gone (nothing is noted for a piece of
// load). Returns the object, or 0.
CCarView *__stdcall AddBodyPart(CCarMgr *mgr, CCarView *car, int part, int kind)
{
    CVehicleBank *m = (CVehicleBank *) mgr;
    CLooseBodyPart *obj;
    CCarEntity *c = (CCarEntity *) car;
    if (m->m_usedParts == ~0ULL) {
        float best = -1.0f;
        int idx;
        {
            int i = 0;
            while (i < 64) {
                if (best < m->m_bodyParts[i].m_age) {
                    best = m->m_bodyParts[i].m_age;
                    idx = i;
                }
                i++;
            }
        }
        obj = &m->m_bodyParts[idx];
        // Kind and part must be read through the array, the car through obj. 4 is PART_GONE of gamemodes/carparts.h; with that
        // header included 0x112E70 no longer matches.
        switch (m->m_bodyParts[idx].m_partKind) {
        case LOOSEPART_WHEEL :
            obj->m_ownerCar->m_damage->wheelState[m->m_bodyParts[idx].m_partIndex] = 4;
            break;
        case LOOSEPART_BODY :
            obj->m_ownerCar->m_damage->partState[m->m_bodyParts[idx].m_partIndex] = 4;
            break;
        }
        BindMgrObj((CCarObject *) car, part, (char) kind, obj);
        if (c->m_crashed) {
            ((CBodySlots *)obj)->StartCrashing(c->m_racerIndex, 0);
        }
        {
            int i = 0;
            while (i < m->m_numSlots) {
                CEntitySlot *s = &m->m_slots[i];
                if (s->type == SLOTTYPE_PART) {
                    if (s->index == idx) {
                        s->model = obj->m_matrix;
                        s->box = &obj->m_boxMax;
                        s->dirty = 0;
                        UpdateSlotBounds(s);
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
            if ((m->m_usedParts & bit) == 0) {
                break;
            }
            bit <<= 1;
        }
        if (i == 64) {
            return 0;
        }
        m->m_usedParts |= bit;
        obj = &m->m_bodyParts[i];
        BindMgrObj((CCarObject *) car, part, kind, obj);
        if (c->m_crashed) {
            ((CBodySlots *)obj)->StartCrashing(c->m_racerIndex, 0);
        }
        CEntitySlot *s = &m->m_slots[m->m_numSlots];
        s->type = SLOTTYPE_PART;
        s->obj = (CCarObject *) obj;
        s->model = obj->m_matrix;
        s->box = &obj->m_boxMax;
        s->dirty = 0;
        s->index = i;
        UpdateSlotBounds(s);
        LinkSlot((CEntityTable *) m, m->m_numSlots);
        m->m_numSlots++;
    }
    return (CCarView *) obj;
}

// FUNCTION: 0x00111620 ?AddTrafficCar@CEntityTable@@QAEXPAUCB3TrafficVehicle@@@Z
// Gives a driving traffic car a slot (SLOTTYPE_TRAFFIC).
void CEntityTable::AddTrafficCar(CB3TrafficVehicle *car)
{
    CEntitySlot *s = &slots[Count()];
    s->model = &car->m_matrix;
    s->obj = (CCarObject *)car;
    s->type = SLOTTYPE_TRAFFIC;
    s->box = &car->m_body->boxMax;
    s->dirty = 0;
    ((char *)s)[2] = 0;                 // s->index; also where it is written so below
    car->m_entitySlot = (int)s;
    UpdateSlotBounds(s);
    LinkSlot(this, Count());
    slotCount += 1;
}

// FUNCTION: 0x00111230
// Gives a racer car number `index` of the pool for its kind and the entity slot of its number, and places the car
// where the racer's record says.
// The matrix `look` (the inverse of the pose) must be copied row by row through a pointer local.
void CEntityTable::InitRacerSlot(CRacer *racer, int index)
{
    CONV_STACK(racer);
    CONV_STACK(index);
    CB3CollidingBody *vehicle;
    switch (racer->progress.kind) {
    case RACERKIND_PLAYER:
        vehicle = (CB3CollidingBody *)((CVehicleBank *)this)->m_localCars[index];
        break;
    case RACERKIND_AI:
        vehicle = (CB3CollidingBody *)&((CVehicleBank *)this)->m_aiCars[index];
        break;
    case RACERKIND_NETWORK:
        vehicle = (CB3CollidingBody *)&((CVehicleBank *)this)->m_networkCars[index];
        break;
    }
    ((CPlayerCar *)vehicle)->SetInput((CPlayerInput *)racer);
    CEntitySlot *slot = &slots[racer->progress.slot];
    switch (racer->progress.kind) {
    case RACERKIND_PLAYER:
        slot->type = SLOTTYPE_PLAYER_CAR;
        break;
    case RACERKIND_AI:
        slot->type = SLOTTYPE_AI_CAR;
        break;
    case RACERKIND_NETWORK:
        slot->type = SLOTTYPE_NETWORK_CAR;
        break;
    }
    slot->obj = (CCarObject *)vehicle;
    CMatrix pose;
    pose = *(CMatrix *)(*racer->progress.startPlace)->m_rows;
    CMatrix *matrix = vehicle->m_matrix;
    *matrix = pose;
    CMatrix *look = &vehicle->m_invMatrix;
    look->row[0] = pose.row[0];
    look->row[1] = pose.row[1];
    look->row[2] = pose.row[2];
    look->row[3] = pose.row[3];
    InvertRigid(look);
    ((CPlayerCar *)vehicle)->ResetOnTrack(0, 0);
    slot->model = ((CB3CollidingBody *)slot->obj)->m_matrix;
    slot->box = &((CVehicle *)slot->obj)->m_boxMax;
    slot->dirty = 0;
    ((char *)slot)[2] = (char)index;
    UpdateSlotBounds(slot);
}

// FUNCTION: 0x0010fbc0 ?Category@CEntitySlot@@QBEHXZ
// The row of the slot in the collide tables: 0 a local player's or AI car, 1 a network player's car, 2 a driving traffic
// car, 3 / 5 a crashed traffic car that belongs to the local player / to another one, 6 props and loose parts.
int CEntitySlot::Category() const
{
    int mine = g_raceState.racerPool[0].progress.slot;
    switch (type) {
    case SLOTTYPE_AI_CAR:
    case SLOTTYPE_PLAYER_CAR:
        return 0;
    case SLOTTYPE_NETWORK_CAR:
        return 1;
    case SLOTTYPE_TRAFFIC:
        return 2;
    case SLOTTYPE_WRECK:
        return (((int)((CPoolCar *)obj)->m_racerSlot != mine) ? 2 : 0) + 3;
    case SLOTTYPE_PROP:
    case SLOTTYPE_LOOSE_PROP:
    case SLOTTYPE_PART:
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

// FUNCTION: 0x00112170 ?ReleasePayloads@CCarView@@QAEX_NPAUSCarDamage@@PAD@Z
// A crashed traffic car is hit: its lights go out and its load drops, and the same for the truck or trailer it is coupled
// to (which stays coupled). In the crash modes (`hit`) the crashbreaker's counting is told, with the
// racer's car `player` that hit it, if any.
void CCarView::ReleasePayloads(bool hit, SCarDamage *damage, char *player)
{
    CONV_STACK(player);
    if (hit)
        CrashScoreHit(player, (char *)this, &g_crashScore);
    ((CPoolCar *)this)->m_ownDef.lights = 0;
    if (m_sectionLoaded && !damage->payloadDropped && damage->payload)
        ReleasePayload();
    CCarView *towed = m_towed;
    if (towed) {
        ((CPoolCar *)towed)->m_ownDef.lights = 0;
        if (towed->m_sectionLoaded && !towed->m_damage->payloadDropped && towed->m_damage->payload)
            towed->ReleasePayload();
    }
}

// FUNCTION: 0x00111680
// Frees the entity slot of a traffic car: the last slot is moved into the hole and its owner re-pointed.
void RemoveTrafficVehicle(void *mgr, CB3TrafficVehicle *car)
{
    CEntityTable *table = (CEntityTable *)mgr;
    int index = ((char *)car->m_entitySlot - (char *)table - 0x70) / (int)sizeof(CEntitySlot);
    table->slotCount -= 1;
    UnlinkSlot(table, index);
    car->m_entitySlot = 0;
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
        if (dst->type == SLOTTYPE_TRAFFIC) {
            ((CB3TrafficVehicle *)table->slots[index].obj)->m_entitySlot = (int)dst;
        } else if (g_onlineStage && dst->type == SLOTTYPE_WRECK) {
            g_trafficDrivers[((CPoolCar *)table->slots[index].obj)->m_driver].m_entitySlot = (int)dst;
        }
    }
}

// Makes crashed traffic car idx, unless it is a trailer, steer into the car `racer` (UpdateCrashingTraffic, crashdirector.cpp).
// Its spin at the end is still to come (thrown). g_crashedTraffic is the entity table's own list (m_crashed).
static __forceinline void SteerWreckInto(int idx, CRacer *racer)
{
    // ONLY-MATCHING: volatile keeps the car load behind the noTarget store. In the original both arrays are members of
    // one object (the entity manager, 0x60EA00); here they are two globals.
    *(MATCH_VOLATILE bool *) &g_crashActionDirector.marks[idx].noTarget = false;
    CPoolCar *c = *(CPoolCar *MATCH_VOLATILE *) &g_crashedTraffic[idx];
    if (!c->m_isTrailer) {
        c->m_crashSteering = 1;
        g_crashActionDirector.marks[idx].thrown = false;
        g_crashActionDirector.marks[idx].target = (CPoolCar *) racer;
    }
}

// FUNCTION: 0x00111750
// The car `racer` crashes the driving traffic car `other` without touching it (both are cars, not racers): when the collide
// table allows it `other` becomes a crashed car (CrashTrafficBody), which with `steerInto` set also steers into the car `racer`.
// Returns the crashed car, or 0. SteerWreckInto must be written out in both arms.
CSlotCar *__stdcall InduceTrafficVehicleCrash(CCarMgr *mgr, CRacer *other, CRacer *racer, int steerInto)
{
    CEntityTable *table = (CEntityTable *) mgr;
    CCarEntity *r = (CCarEntity *) racer;
    CEntitySlot *found = 0;
    if (r->m_racerIndex == -1) {
        r->m_racerIndex = 0;
    }
    CEntitySlot *otherSlot = (CEntitySlot *) ((CB3TrafficVehicle *) other)->m_entitySlot;
    for (int i = 0; i < table->Count(); i++) {
        if (table->slots[i].IsCar()) {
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
    if ((char) steerInto) {
        // The last car of the list, or the one before it when its truck or trailer has just been added too.
        if (obj->m_towPartner)
            SteerWreckInto(((CVehicleBank *) table)->m_numCars[3] - 2, racer);
        else
            SteerWreckInto(((CVehicleBank *) table)->m_numCars[3] - 1, racer);
    }
    return (CSlotCar *) obj;
}

// ---- 0x1135E0: a loose object against a driving traffic car ----
#include "vehicle/collisionhull.h"      // CCollisionPair, GenerateContacts
// 0x0010A490: the impulse response; returns the strength and writes the impulse to apply to carA (vehicle/collidingbody.cpp).
float __stdcall ContactImpulseBox(CB3TrafficVehicle *carB, CCarEntity *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int restitutionBits, CVec4 *force);
extern int g_looseTrafficRestitution;   // 0x004A1D9C the restitution of the contact below: the bits of a float, always 0

// FUNCTION: 0x001135e0 LooseObjectTrafficResponse
// A loose prop or loose car part (slot a) against a driving traffic car (slot b). If their hulls touch,
// an object that belongs to a crash crashes the traffic car (0x114910, 0x113960); any other only bounces off it, with the
// impulse that 0x10A490 computes.
void __stdcall LooseObjectTrafficResponse(void *world, CSlotContact *pair)
{
    CCarEntity *carA = (CCarEntity *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    CCollisionPair c;
    c.matrixA = *carA->m_matrix;
    c.invMatrixA = carA->m_invMatrix;
    c.hullA = carA->m_hull;
    c.matrixB = *slotB->model;
    c.invMatrixB = *slotB->model;
    InvertRigid(&c.invMatrixB);
    CDebugShape *hull = 0;
    if (slotB->type == SLOTTYPE_TRAFFIC) {
        if (slotB->obj->body)
            hull = &slotB->obj->body->shape;
    } else if (slotB->IsBody()) {
        hull = slotB->obj->shape;
    }
    c.hullB = (CHull *)hull;
    c.flag = 1;
    CSlotContact *res = (CSlotContact *)pair;
    res->hit = GenerateContacts(&c);
    if (!res->hit)
        return;
    carA->m_touchingCar = 1;
    if (carA->m_crashed) {
        ((CEntityTable *)world)->CrashTrafficBody(slotB, g_raceState.racerPool[0].progress.slot, carA->m_racerIndex, 1, 1, 1);
        ((CPoolCar *)slotB->obj)->m_touchingCar = 1;     // by now the crashed copy of the traffic car
        SContactWorld w = { world };
        BodyBodyResponse(w, pair);
        return;
    }
    res->point = c.contactPoint;
    res->normal = c.contactNormal;
    if (c.touching) {
        CVec4 dB, dA;
        dB.v = _mm_sub_ps(c.matrixB.row[3].v, slotB->model->row[3].v);
        dA.v = _mm_sub_ps(c.matrixA.row[3].v, carA->m_matrix->row[3].v);
        carA->m_pushOut = Vec4Add(carA->m_pushOut, Vec4Sub(dA, dB));
    }
    CVec4 vel;
    vel = ((CPlayerCar *)carA)->VelocityAt(&res->point);
    CB3TrafficVehicle *carB = (CB3TrafficVehicle *)slotB->obj;
    float scale = carB->m_speed;
    vel.v = _mm_sub_ps(_mm_mul_ps(slotB->model->row[2].v, _mm_load1_ps(&scale)), vel.v);
    CVec4 force;
    float strength = ContactImpulseBox(carB, carA, &res->point, &vel, &res->normal, g_looseTrafficRestitution, &force);
    if (strength > 0.0f) {
        carA->ApplyImpulse(force, res->point);
        res->strength = strength;
    } else {
        res->strength = 0.0f;
    }
}

// The box test of a car or loose object and a prop (BoxVsBox, 0x1084E0). The call and the matrices must stay in these two helpers;
// operator* must stay a call (inline_depth(1) below).
static __forceinline bool CarPropHullTest(const CMatrix *m, void *hullB, int hullA)
{
    return BoxVsBox(hullB, hullA, m, 0, 0, 0);
}

static __forceinline bool CarPropHullsTouch(const CEntitySlot *b, const CCarObject *objA, void *hullB, int hullA)
{
    CMatrix tmp = b->model->operator*(((const CVehicle *)objA)->m_invMatrix);
    CMatrix m;
    for (unsigned i = 0; i < 4; ++i)
        *(__m128 *)&m.row[i] = *(__m128 *)&tmp.row[i];
    return CarPropHullTest(&m, hullB, hullA);
}

// A racer's slot (kinds 0 to 2). Must take the slot, not the type.
static __forceinline bool SlotIsRacer(const CEntitySlot *s)
{
    return s->type == SLOTTYPE_PLAYER_CAR || s->type == SLOTTYPE_AI_CAR || s->type == SLOTTYPE_NETWORK_CAR;
}

// operator* is called out of line in the game.
#pragma inline_depth(1)
// FUNCTION: 0x00113890
// A car or loose object (slot a) near a roadside prop (slot b): when their boxes meet, a racer gets it scored, the prop is
// knocked loose (DynamisePropBody) and the two then collide as bodies (BodyBodyResponse).
void __stdcall CarPropResponse(void *world, CSlotContact *pair)
{
    CONV_STACK(pair);
    CCarObject *objA = pair->a->obj;
    CEntitySlot *const *slots = &pair->a;       // the pair's two slots as an array: a, b; must stay
    int hullA = (int)slots[0]->box;
    void *hullB = (void *)slots[1]->box;
    if (CarPropHullsTouch(slots[1], objA, hullB, hullA)) {
        if (SlotIsRacer(pair->a))
            HandlePropHit(&objA->racer->progress);
        if (DynamisePropBody(world, pair->b)) {
            if (pair->a->type < SLOTTYPE_NOTHING) {
                SContactWorld w = { world };
                BodyBodyResponse(w, pair);
            }
        }
    }
}
#pragma inline_depth()

// Tuning floats 0x112E70 reads (.data, image values: 0.1, 75, 20, 100, 2000, 0.1).
extern float g_carTrafficLift;          // 0x003EBE40 height of the bounce impulse point above the car
extern float g_carTrafficCrashMph;      // 0x003EBE44 impact (mph) above which a hit is a crash, times the car's m_crashResistance
extern float g_carTrafficCrashMphRep;   // 0x003EBE48 the same in crash mode
extern float g_carTrafficImpulseScale;  // 0x003EBE6C
extern float g_carTrafficImpulseCap;    // 0x003EBE70
extern float g_carTrafficDepthScale;    // 0x003EBE74

#define TOWED(car) ((CVehicle *)((CCarView *)(car))->m_towed)   // the trailer, or the truck of a trailer
#define OBJ(slot)  ((CVehicle *)(slot)->obj)
// CRaceProgress::CarId(). ONLY-MATCHING: as a call it changes the block order of VehicleTrafficResponse.
#define RACER_CAR_ID(racer) (*(const CgsID *)&(racer)->progress.carIdLow)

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
// A racer's car or a crashed traffic car (slot a) against a driving traffic car (slot b). Whether the hulls touch is found as in
// LooseObjectTrafficResponse; a crash is allowed when they do, when g_collideTable says so, and when the traffic car is not the
// scripted one (TRAFFICFLAG_SCRIPTED).
// A car that is not crashed yet is first tested in 2D, seen from above: the segment along its length against the traffic
// car's (SegmentSegmentDistance). If they are too near, a hit slower than 75 mph (20 in crash mode) times the car's
// m_crashResistance is a bounce: the car is pushed out, gets a capped push and the mode is told (OnNonFatalCollision). So is
// any hit when no crash is allowed or while traffic cannot crash the car (m_invincibleTime, 0x10 in m_collisionOff).
// Any other hit is a crash: a racer's car starts its own (StartCrashOfRaceCar, which does nothing for one that is crashed
// already); for a crashed traffic car StartTrafficCrashing is
// called again, which lets the crash of the racer it belongs to last longer (holdTime). The traffic car becomes a crashed one
// with a physics body (CrashTrafficBody), and the two collide as bodies (BodyBodyResponse).
void __stdcall VehicleTrafficResponse(void *world, CSlotContact *pair)
{
    CB3StageLogic *mode = g_session->mode;
    CVehicle *car = (CVehicle *)pair->a->obj;
    CEntitySlot *slotB = pair->b;
    bool plain = false;
    CCarObject *&objRef = pair->b->obj;
    char *objB = (char *)objRef;
    char ta = pair->a->type;
    if ((ta == SLOTTYPE_PLAYER_CAR || ta == SLOTTYPE_AI_CAR || ta == SLOTTYPE_NETWORK_CAR) && (car->m_collisionOff & 2))
        return;
    if (!car->m_crashed) {
        plain = true;
        if (Abs(pair->a->model->row[3].y - pair->b->model->row[3].y) > 2.0f)
            return;
    }
    CSlotContact *res = (CSlotContact *)pair;
    res->strength = 0.0f;
    CCollisionPair c;
    c.matrixA = *car->m_matrix;
    c.invMatrixA = car->m_invMatrix;
    c.hullA = (CHull *)&car->m_hullStorage;
    c.matrixB = *pair->b->model;
    c.invMatrixB = *pair->b->model;
    InvertRigid(&c.invMatrixB);
    c.hullB = (CHull *)pair->b->GetShape();
    c.flag = 1;
    bool canCrash = GenerateContacts(&c) && g_collideTable[slotB->Category()][pair->a->Category()];
    if (pair->b->type == SLOTTYPE_TRAFFIC && (((CB3TrafficVehicle *)pair->b->obj)->m_flags & TRAFFICFLAG_SCRIPTED))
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
        sep -= slotB->box->x + car->m_boxMax.x;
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
            res->strength = (((car->m_mass * 2.0f) * mph) * g_carTrafficDepthScale) * 0.5f;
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
        if (!car->m_touching || car->m_driverKind == DRIVERKIND_NETWORK) {
            if (plain) {
                float overlap = 0.0f - sep;     // must be a local
                CVec4 &shift = car->m_pushOut;
                shift.v = _mm_add_ps(shift.v, _mm_mul_ps(n.v, _mm_load1_ps(&overlap)));
                CVec4 pos;
                pos.x = outA.x - car->m_boxMax.x * d.x;
                pos.y = car->m_matrix->row[3].y + g_carTrafficLift;
                pos.z = outA.y - car->m_boxMax.x * d.y;
                n *= MinF(car->m_mass, g_carTrafficImpulseCap) * g_carTrafficImpulseScale;
                ((CCarEntity *)car)->ApplyForceCapped(n, pos);
                mode->OnNonFatalCollision((CCarEntity *)car, (CB3TrafficVehicle *)objB);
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
        CrashStartCall(&g_crashActionDirector, (CSlotCar *)car, car->m_racer->progress.slot,
                    *(CSlotContact *MATCH_VOLATILE *)&pair, (const CRaceResult *)&info);
    } else {
        StartTrafficCrashing(&g_crashActionDirector, (CPoolCar *)car, car->m_racerIndex);
    }
    ((CEntityTable *)world)->CrashTrafficBody(slotB, playerSlot, car->m_racerIndex, 1, 1, 1);
    ((CVehicle *)objRef)->m_touchingCar = 1;
    SContactWorld w = { world };
    // ONLY-MATCHING: `pair` is read as volatile here and in the CrashStartCall, to load the parameter again
    // (0x113553, 0x1135BA).
    BodyBodyResponse(w, *(CSlotContact *MATCH_VOLATILE *)&pair);
}

#include "audio/sfxplayer.h"
// Tuning floats 0x1121F0 reads.
extern float g_carCarRestitution;       // 0x003EBE3C 0.1: e of the two-body impulse
extern float g_carCarCrashMph;          // 0x003EBE4C 150: closing mph above which the collide table may crash a car
extern float g_carCarSwipeMphBase;      // 0x003EBE5C 30
extern float g_carCarRearMphBase;       // 0x003EBE60 20
extern float g_carCarSwipeMphRange;     // 0x003EBE64 20
extern float g_carCarRearMphRange;      // 0x003EBE68 50
extern float g_carCarLightFraction;     // 0x003EBE80 0.3: strengths up to this are the light kinds (RACECONTACT_LIGHT_..)
extern const float g_k3B1B68;           // 0x003B1B68 17.8816f (40 mph in m/s)
#define kFortyMph g_k3B1B68

// Where `p` lies along each car's length, 0 (rear) to 1 (front).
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

// Tells the mode of a side swipe by `attacker` on `victim` and, if it takes it, sets the side to which the victim steers away by
// itself (1 = to the right); after a light one the attacker steers away to the other side. `side` is positive when car B is to
// the left of car A. pad2D[0] gets the kind of the hit: 1 a side swipe, 2 a shunt.
// aOnB: the attacker is car A. The flag must be a constant at the calls, the kinds must be two calls, and `toRight` an int.
static __forceinline bool CarContactTell(CB3StageLogic *mode, CSlotContact *pair, CVehicle *attacker, CVehicle *victim, bool aOnB,
                           float strength, float side, bool light, char hitKind)
{
    if (!(light ? mode->OnRaceCarCollision(RACECONTACT_LIGHT_SLAM, (CCarEntity *)attacker, (CCarEntity *)victim, strength)
                : mode->OnRaceCarCollision(RACECONTACT_SLAM, (CCarEntity *)attacker, (CCarEntity *)victim, strength)))
        return false;
    pair->pad2D[0] = hitKind;
    int toRight = aOnB ? (0.0f > side) : (side > 0.0f);
    victim->m_steerAwaySide = (char)toRight;
    if (light)
        attacker->m_steerAwaySide = (char)toRight != 1;
    return true;
}

// The rear shunt of RaceCarRaceCarResponse (`aOnB` = car A's nose on car B's tail, else B on A).
// `took` is the caller's flag for the mode's answer; it must be the caller's variable.
static __forceinline void RearShunt(CB3StageLogic *mode, CSlotContact *pair, CVehicle *carA, CVehicle *carB, bool aOnB, float mph,
                                    float side, float spdA, float spdB, bool &took)
{
    if (!(mph > g_carCarRearMphBase))       // must stay !(a > b), as in the next test
        return;
    if (aOnB ? !(spdA > spdB) : !(spdB > spdA))
        return;
    CVehicle *attacker = aOnB ? carA : carB;
    CVehicle *victim = aOnB ? carB : carA;
    bool light = false;
    float strength = (mph - g_carCarRearMphBase) / g_carCarRearMphRange;
    if (strength > 1.0f)
        strength = 1.0f;
    if (strength <= g_carCarLightFraction) {
        light = true;
        if (strength > 0.0f)
            strength /= g_carCarLightFraction;
        took = mode->OnRaceCarCollision(RACECONTACT_LIGHT_SHUNT, (CCarEntity *)attacker, (CCarEntity *)victim, strength);
    } else {
        took = mode->OnRaceCarCollision(RACECONTACT_SHUNT, (CCarEntity *)attacker, (CCarEntity *)victim, strength);
        g_sfx.PlayShuntAtCar((CCarEntity *)carB, (CCarEntity *)carA);
    }
    if (!took)
        return;
    pair->pad2D[0] = 2;
    int toRight = aOnB ? (0.0f > side) : (side > 0.0f);
    victim->m_steerAwaySide = (char)toRight;
    if (light)
        attacker->m_steerAwaySide = (char)toRight != 1;
}

// FUNCTION: 0x001121f0 ?RaceCarRaceCarResponse@@YGXPAUCSlotContact@@@Z
// Two racers' cars that touch, neither of them crashed. When their hulls meet (SetupPair) the cars are pushed apart along the
// ground by their mass, then get the impulse between two bodies (ContactImpulse2) and a push that grows with the other car's
// steering (m_steer). The push is added twice: to m_force itself, and again by ApplyForceCapped, which also turns the car
// unless it is in a powerslide or already spins fast that way.
// Above 150 mph closing speed either car crashes, as the collide table allows (StartCrashOfRaceCar; the second car gets the
// reversed contact); a slower contact is told to the mode as RACECONTACT_TOUCHING. Then, for the takedowns, the mode is told of an
// attack (OnRaceCarCollision): nose on tail is a shunt (the hard one with a sound), anything else a slam from the side if it is
// fast enough for the angle between the cars. The attacker of a slam is the car behind, unless the other is 40 mph faster.
void __stdcall RaceCarRaceCarResponse(CSlotContact *pair)
{
    CVehicle *carA = (CVehicle *)pair->a->obj;
    CVehicle *carB = (CVehicle *)pair->b->obj;
    // Tuning values of this function alone; keep their order.
    static float g_carCarPushScale = 20.0f;     // 0x0041A4D0
    static float g_carCarSwipeAngle = 40.0f;    // 0x0041A4CC heading difference (degrees) for the low threshold
    static float g_carCarSwipeMphLow = 20.0f;   // 0x0041A4C8
    static float g_carCarSwipeMph = 35.0f;      // 0x0041A4C4 any side contact faster than this counts
    CB3StageLogic *mode = g_session->mode;
    CCollisionPair work;
    bool hit = SetupPair(&work, false, (CCollisionBody *)carA, (CCollisionBody *)carB);
    pair->hit = hit;
    if (!hit)
        return;
    carA->m_touchingCar = 1;
    carB->m_touchingCar = 1;
    if (work.touching) {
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
        carA->m_impulse.v = _mm_add_ps(carA->m_impulse.v, imp.v);
        imp = -imp;
        carB->m_impulse += imp;
        float steerB = Abs(carB->m_steer);
        float massB = MinF(carB->m_mass, g_carTrafficImpulseCap);
        CVec4 push = pair->normal * massB * (0.0f - g_carCarPushScale) * (steerB + 1.0f);
        carA->m_force.v = _mm_add_ps(carA->m_force.v, push.v);
        ((CCarEntity *)carA)->ApplyForceCapped(push, pair->point);
        float steerA = Abs(carA->m_steer);
        float massA = MinF(carA->m_mass, g_carTrafficImpulseCap);
        push = pair->normal * massA * g_carCarPushScale * (steerA + 1.0f);
        carB->m_force.v = _mm_add_ps(carB->m_force.v, push.v);
        ((CCarEntity *)carB)->ApplyForceCapped(push, pair->point);
    }
    pair->strength = (carB->m_mass + carA->m_mass) * mph * g_carTrafficDepthScale * 0.5f;
    // A crash, or a plain bump. When both crash, car B crashes in the slot of car A: it belongs to A's crash.
    if (mph > g_carCarCrashMph) {
        int slot;
        if (g_collideTable[pair->a->Category()][pair->b->Category()]) {
            CrashStartCall(&g_crashActionDirector, (CSlotCar *)carA, carA->m_racer->progress.slot, pair, 0);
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
            rev.strength = MaxF(0.0f, j);
            CrashStartCall(&g_crashActionDirector, (CSlotCar *)carB, slot, &rev, 0);
        }
    } else {
        mode->OnRaceCarCollision(RACECONTACT_TOUCHING, (CCarEntity *)carA, (CCarEntity *)carB, 1.0f);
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
        RearShunt(mode, pair, carA, carB, true, mph, side, spdA, spdB, hit);
        return;
    }
    if (Abs(1.0f - tB) <= eps && Abs(0.0f - tA) <= eps) {
        RearShunt(mode, pair, carA, carB, false, mph, side, spdA, spdB, hit);
        return;
    }
    CVec4 fA(carA->m_matrix->row[2].v);     // fA and fB must be copied through `.v`
    fA.y = 0.0f;
    CVec4 fB(carB->m_matrix->row[2].v);
    fB.y = 0.0f;
    float angle = AngleBetween(&fA, &fB);
    // A swipe counts above 35 mph, above 20 mph with more than 40 degrees between the cars, or above a limit that grows from 20
    // to 35 mph with the angle.
    bool hardEnough = false;
    if (mph > g_carCarSwipeMph)
        hardEnough = true;
    if (mph > g_carCarSwipeMphLow && Abs(angle) > g_carCarSwipeAngle)
        hardEnough = true;
    if (!(mph > (g_carCarSwipeMph - g_carCarSwipeMphLow) / g_carCarSwipeAngle * angle + g_carCarSwipeMphLow) && !hardEnough)
        return;
    bool light = false;
    static float s_swipeSpeedGap = kFortyMph;   // 0x754B88 (its guard: 0x754B8C), 17.8816 m/s = 40 mph
    float strength = (mph - g_carCarSwipeMphBase) / g_carCarSwipeMphRange;
    if (strength > 1.0f)
        strength = 1.0f;
    if (strength <= g_carCarLightFraction) {
        light = true;
        if (strength > 0.0f)
            strength /= g_carCarLightFraction;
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
        CarContactTell(mode, pair, carA, carB, true, strength, side, light, 1);
    else
        CarContactTell(mode, pair, carB, carA, false, strength, side, light, 1);
}

#include "app/appstate.h"                // g_app.debug.looseHitEachOtherAsBoxes (0x4A52B3, set at boot by 0x116080): test boxes, not hulls, where m_hullKind is 1
#include "vehicle/debugdisplay.h"
extern float g_crashPairRestitution;    // 0x004A1D98 (0.0): e of the crashed-pair impulse
extern float g_crashPairCrashDepth;     // 0x003EBE50 5000: impulse above which a racer hitting a wreck crashes too
extern float g_crashPairCrashDepthRacer; // 0x003EBE54 2500: the same for a rival on a local player's wreck
extern float g_crashPairTakedownGap;    // 0x003EBE7C 1.5 s since the last takedown/slam of that pair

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

// IsRacerSlot (0x10C550: whether a slot, by its first byte, is that of a racer's car), as 0x113960 expands it. Must take a
// pointer.
static inline bool IsRacerSlotInl(const unsigned char *kind)
{
    return *kind == SLOTTYPE_PLAYER_CAR || *kind == SLOTTYPE_AI_CAR || *kind == SLOTTYPE_NETWORK_CAR;
}

// FUNCTION: 0x00113960 ?BodyBodyResponse@@
// Two bodies that touch, of which at least one is crashed or loose. The contact comes from the box test
// BodiesTouch when m_hullKind is HULLKIND_BOX on both and g_app.debug.looseHitEachOtherAsBoxes is set, else from the hulls
// (SetupPair). The bodies are pushed apart by mass (one of collide kind 2 and a racer still driving do not move; a
// truck and its trailer move together), the normal is bent towards the closing velocity, and the impulse between
// the two (ContactImpulse2) is applied. A racer still driving that gets more than 5000 (a rival on a local player's wreck: 2500)
// crashes too, in the crash of the racer whose wreck it is, unless the collide table forbids it, or it hits the wreck of a
// racer it took down less than 1.5 s ago (this does not save a rival on a local player's wreck), or the wreck is a traffic
// car's and traffic cannot crash the racer (0x10 in m_collisionOff). The test for the scripted traffic car never holds: a driving traffic
// car has become a wreck before every call. A loose prop that a crashed body hits joins that racer's crash.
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
    if (pair->a->type == SLOTTYPE_WRECK && pair->b->type == SLOTTYPE_WRECK && TOWED(carA) == carB)
        return;
    if (g_app.debug.looseHitEachOtherAsBoxes && carA->m_hullKind == HULLKIND_BOX && carB->m_hullKind == HULLKIND_BOX) {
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
            work.touching = 1;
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
    if ((ta == SLOTTYPE_PLAYER_CAR || ta == SLOTTYPE_AI_CAR || ta == SLOTTYPE_NETWORK_CAR) && !OBJ(pair->a)->m_crashed)
        kA = 2;
    carA->m_touchingCar = 1;
    carB->m_touchingCar = 1;
    if (work.touching) {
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
            if (pair->a->type == SLOTTYPE_WRECK && TOWED(carA)) {
                float mA = TOWED(carA)->m_mass + carA->m_mass;
                r = mA / (carB->m_mass + mA);
                dA -= dB;
                _mm_store_ps((float *)&carA->m_pushOut, _mm_add_ps(carA->m_pushOut.v, (dA * (1.0f - r)).v));
                CVec4 &towA = TOWED(carA)->m_pushOut;
                towA.v = _mm_add_ps(towA.v, (dA * (1.0f - r)).v);
                carB->m_pushOut.v = _mm_add_ps(carB->m_pushOut.v, (dA * (0.0f - r)).v);
            } else if (pair->b->type == SLOTTYPE_WRECK && TOWED(carB)) {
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
                ((CCarEntity *)carB)->ApplyImpulse(imp, ptB);
            } else if (kB == 2) {
                ((CCarEntity *)carA)->ApplyImpulse(imp, ptA);
            } else {
                ((CCarEntity *)carA)->ApplyImpulse(imp, ptA);
                SlotAssign(imp, -imp);
                ((CCarEntity *)carB)->ApplyImpulse(imp, ptB);
            }
            pair->strength = j;
        } else {
            pair->strength = 0.0f;
        }
    }
    // Does a racer still driving crash too?
    float crashDepth;
    if (IsRacerSlotInl((const unsigned char *)pair->a) && !OBJ(pair->a)->m_crashed && pair->a->type != SLOTTYPE_PLAYER_CAR
        && IsRacerSlot((const unsigned char *)pair->b) && OBJ(pair->b)->m_crashed && pair->b->type == SLOTTYPE_PLAYER_CAR)
        crashDepth = g_crashPairCrashDepthRacer;
    else
        crashDepth = g_crashPairCrashDepth;
    if (IsRacerSlotInl((const unsigned char *)pair->a) && !OBJ(pair->a)->m_crashed && pair->strength > crashDepth
        && pair->a->CanCollide(pair->b)) {
        struct { char kind; char one; char pad[6]; void *p8; void *pC; } info;
        void *infoPtr = 0;
        info.one = 0;
        info.kind = 0;
        info.p8 = 0;
        info.pC = 0;
        bool crash = true;
        if (IsRacerSlot((const unsigned char *)pair->b)) {
            CRacer *racerB = carB->m_racer;
            CRacer *racerA = carA->m_racer;
            float since = 1000.0f;
            info.pC = racerB;
            infoPtr = &info;
            if (pair->a->type == SLOTTYPE_PLAYER_CAR || pair->b->type != SLOTTYPE_PLAYER_CAR) {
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
        if (sb->type == SLOTTYPE_TRAFFIC && (((CB3TrafficVehicle *)sb->obj)->m_flags & TRAFFICFLAG_SCRIPTED))
            crash = false;
        if (!(sb->type == SLOTTYPE_WRECK && (OBJ(pair->a)->m_collisionOff & 0x10)) && crash == true)
            CrashStartCall(&g_crashActionDirector, (CSlotCar *)pair->a->obj, OBJ(sb)->m_racerIndex, pair, (const CRaceResult *)infoPtr);
    }
    if (pair->a->type == SLOTTYPE_LOOSE_PROP) {
        CBodySlots *wa = (CBodySlots *)pair->a->obj;
        if (!((CVehicle *)wa)->m_crashed && OBJ(pair->b)->m_crashed)
            wa->StartCrashing(OBJ(pair->b)->m_racerIndex, 0);
    }
    if (pair->b->type == SLOTTYPE_LOOSE_PROP) {
        CBodySlots *wb = (CBodySlots *)pair->b->obj;
        if (!((CVehicle *)wb)->m_crashed && OBJ(pair->a)->m_crashed)
            wb->StartCrashing(OBJ(pair->a)->m_racerIndex, 0);
    }
}

// FUNCTION: 0x00114270 UpdateSlotBounds
// Works out the slot's bounding box in the world (minX.., maxX..) from the object's own box and its matrix. Used for every
// type of slot, not only for crashes.
void UpdateSlotBounds(CEntitySlot *slot)
{
    const CMatrix *m = slot->model;
    const CVec4 *box = slot->box;
    __m128 boxMax = box[0].v;
    __m128 boxMin = box[1].v;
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
    // The six column products. Their names are the wrong way round: (min*, za) = column * boxMax, (max*, zb) = column * boxMin; the
    // Vec4Min and Vec4Max below do not mind. Do not rename them: their names decide their places on the stack.
    CVec4 zb, maxx, minx, za, maxy, miny;
    maxx.v = _mm_mul_ps(cx.v, boxMin);
    minx.v = _mm_mul_ps(cx.v, boxMax);
    maxy.v = _mm_mul_ps(cy.v, boxMin);
    miny.v = _mm_mul_ps(cy.v, boxMax);
    zb.v = _mm_mul_ps(cz.v, boxMin);
    za.v = _mm_mul_ps(cz.v, boxMax);
    CVec4 minX = Vec4Min(maxx, minx);
    CVec4 maxX = Vec4Max(maxx, minx);
    CVec4 minY = Vec4Min(maxy, miny);
    CVec4 maxY = Vec4Max(maxy, miny);
    CVec4 minZ = Vec4Min(zb, za);
    CVec4 maxZ = Vec4Max(zb, za);
    slot->minX = minX.x + minX.y + minX.z;
    slot->maxX = maxX.x + maxX.y + maxX.z;
    slot->minY = minY.x + minY.y + minY.z;
    slot->maxY = maxY.x + maxY.y + maxY.z;
    slot->minZ = minZ.x + minZ.y + minZ.z;
    slot->maxZ = maxZ.x + maxZ.y + maxZ.z;
    CVec4 *lowCorner = (CVec4 *) & slot->minX;
    CVec4 *highCorner = (CVec4 *) & slot->maxX;
    lowCorner->v = _mm_add_ps(lowCorner->v, m->row[3].v);
    highCorner->v = _mm_add_ps(highCorner->v, m->row[3].v);
}

// FUNCTION: 0x00114610
// Whether two entity slots may collide: not two driving traffic cars, two roadside props, or one of each; not two bodies at
// rest; not a car that is left out of the tests (the value 4 in m_collisionOff); not a body outside the loaded track sections.
bool CanSlotsInteract(const CEntitySlot *slotA, const CEntitySlot *slotB)
{
    if (slotA->type == SLOTTYPE_TRAFFIC && slotB->type == slotA->type)
        return false;
    if (slotA->type == SLOTTYPE_PROP && slotB->type == slotA->type)
        return false;
    if (slotA->IsBody() && OBJ(slotA)->m_atRest == 1 && slotB->IsBody() && OBJ(slotB)->m_atRest == 1)
        return false;
    if (slotA->IsCar() && (OBJ(slotA)->m_collisionOff & 4))
        return false;
    if (slotB->IsCar() && (OBJ(slotB)->m_collisionOff & 4))
        return false;
    if (slotA->type == SLOTTYPE_PROP && slotB->type == SLOTTYPE_TRAFFIC)
        return false;
    if (slotB->type == SLOTTYPE_PROP && slotA->type == SLOTTYPE_TRAFFIC)
        return false;
    if (slotA->IsBody() && OBJ(slotA)->m_streamSection == -1)
        return false;
    if (slotB->IsBody() && OBJ(slotB)->m_streamSection == -1)
        return false;
    return true;
}

// FUNCTION: 0x00114730
// Turns a roadside prop into a loose object that physics moves: the slot becomes SLOTTYPE_LOOSE_PROP and gets the first free one
// of 16 objects, else the one that was going to disappear first (whose slot becomes SLOTTYPE_NOTHING and is removed). The loose
// prop also gets a copy of the prop's record (SCrashProp, world/entitymgr.h) in the table of loose props. The last byte of a
// record is its state: 2 = knocked loose for the one at the roadside, 1 for the copy.
bool DynamisePropBody(void *world, CEntitySlot *slot)
{
#define CRASH_OBJS (((CVehicleBank *)world)->m_looseProps)
    CEntitySlot *s = slot;
    unsigned *handle = (unsigned *)s->obj;
    int i = 0;
    unsigned __int64 bit = 1;
    SLoosePropTable *ct = &g_loosePropTable;
    do {
        if ((((CVehicleBank *)world)->m_usedProps & bit) == 0)
            break;
        bit <<= 1;
    } while (++i < 16);
    if (i == 16) {
        float best = 999999.0f;
        s->type = SLOTTYPE_LOOSE_PROP;
        int pick = 0;
        int k = 0;
        do {
            CCrashObj *p = CRASH_OBJS + k;
            if (p->m_prop && !p->m_crashed && p->m_endTime < best) {
                best = p->m_endTime;
                pick = k;
            }
            k++;
        } while (k < 16);
        CEntityTable *tab = (CEntityTable *)world;
        for (k = 0; k < tab->Count(); k++) {
            if (tab->slots[k].type == SLOTTYPE_LOOSE_PROP && tab->slots[k].obj == (CCarObject *)(CRASH_OBJS + pick)) {
                tab->slots[k].dirty = 1;
                tab->slots[k].type = SLOTTYPE_NOTHING;
                tab->slots[k].obj = 0;
                break;
            }
        }
        unsigned *owned = (CRASH_OBJS)[pick].m_prop;
        int c = 0;
        for (; c < ct->count; c++) {
            if (owned == &ct->props[c])
                break;
        }
        CCrashObj *o = CRASH_OBJS + pick;
        ((CBodySlots *)o)->Release();
        unsigned *prop = &ct->props[c];
        *prop = *handle;
        ((char *)handle)[3] = PROPSTATE_GONE;
        ((char *)prop)[3] = PROPSTATE_LOOSE;
        o->Init(s->model, (const float *)s->box, prop);
        s->obj = (CCarObject *)o;
        s->index = (char)pick;
        return true;
    }
    s->index = (char)i;
    s->type = SLOTTYPE_LOOSE_PROP;
    ((CVehicleBank *)world)->m_usedProps |= bit;
    ct->props[ct->count] = *handle;
    unsigned *prop = &ct->props[ct->count];
    ct->count++;
    ((char *)handle)[3] = PROPSTATE_GONE;
    ((char *)prop)[3] = PROPSTATE_LOOSE;
    CCrashObj *n = CRASH_OBJS + i;
    n->Init(s->model, (const float *)s->box, prop);
    s->obj = (CCarObject *)n;
    return true;
}

// ---- 0x114910: turns a driving traffic car into a crashed one -----------------------------------------------
// CTrafficCar::Reset (0x1A0940) expanded here, the same as trafficsystem.cpp's ResetCarFields.
static __forceinline void ResetRouteFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->gapTable = 0;
    c->gapTableSlot = 0xFF;
    c->path = 0xFF;
    c->carInFront = 0xFF;
    c->carFollowing = 0xFF;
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
    c->m_leavingVehicle = 0xFF;
    c->flow = 0.0f;
    c->exitSide = 0;
    c->lanesToExit = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}
// FUNCTION: 0x00120ba0
// Turns a free pool car into the crashed copy of `old` (the driving traffic car that crashes): copies its definition (0x120EC0),
// notes whose wreck it is (`ownerSlot`, see CPoolCar::m_racerSlot), copies the model's part and wheel
// matrices and the wheel radii, binds the car to them (0x122830), and sets its matrices, the mass and suspension
// (SetTrafficMassAndSuspension), the moments of inertia (0x109BB0) and the speed, straight ahead of the car.
bool __stdcall InitTrafficWreck(CPoolCar *carp, void *oldp, int ownerSlot)
{
    // The parameter must be cast at each use (CAR), not copied; `i` must be declared after CopyCarDefinition.
#define CAR ((CVehicle *)carp)
    CB3TrafficVehicle *old = (CB3TrafficVehicle *)oldp;
    memset(&carp->m_ownDamage, 0, 0x410 * 4);
    CopyCarDefinition((const SCarDefinition *)&old->m_matrix, &carp->m_ownDef);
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
    InvertRigid(&CAR->m_invMatrix);
    SetTrafficMassAndSuspension(carp, &g_vehicleStats[old->m_modelIndex]);
    CAR->SetRealisticMomentsOfInertia();
    CAR->m_comHeight = (CAR->m_boxMax.y - CAR->m_boxMin.y) * 0.3f;
    carp->m_ownDef.lights = old->m_lights;
    CAR->m_speed = old->m_speed;
    CAR->m_direction = CAR->m_matrix->row[2];
    CVec4 vel = CAR->m_direction * CAR->m_speed;
    CAR->m_velocityX = vel.x;
    CAR->m_velocityY = vel.y;
    CAR->m_velocityZ = vel.z;
    carp->m_racerSlot = (char)ownerSlot;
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
static __forceinline void SlotReleaseCar(CB3TrafficVehicle *old) { g_trafficSystem.ReleaseCar(old, true); }

// FUNCTION: 0x00114910 ?CrashTrafficBody@CEntityTable@@QAEXPAUCEntitySlot@@HHHHH@Z
// Turns the traffic car of slot `other` into a crashed one: a free pool car becomes its copy (InitTrafficWreck) and takes the
// slot, as part of the crash of the racer in race slot `crashSlot` (StartTrafficCrashing); `ownerSlot` is the player whose
// wreck it counts as (CPoolCar::m_racerSlot: the first one at this console, or the network player who reported the crash). In
// the crash modes the crashbreaker's counting is told, with `counted`. With `withTrailer` its trailer is crashed too, with
// `withTruck` the truck that tows it, and the two copies are coupled. Then the traffic car leaves its route and is given back to
// the traffic system; with g_trafficTimedSections it is only marked as crashed.
void CEntityTable::CrashTrafficBody(CEntitySlot *other, int ownerSlot, int crashSlot, int counted, int withTruck, int withTrailer)
{
    CB3TrafficVehicle *old = (CB3TrafficVehicle *)other->obj;
    CVehicleBank *t = (CVehicleBank *)this;
    other->type = SLOTTYPE_WRECK;
    int i = 0;
    for (; i < 0x40; i++) {
        if (!t->m_trafficWrecks[i].m_crashed)
            break;
    }
    t->m_crashed[t->m_numCars[3]] = &t->m_trafficWrecks[i];
    other->obj = (CCarObject *)t->m_crashed[t->m_numCars[3]];
    InitTrafficWreck(t->m_crashed[t->m_numCars[3]], old, ownerSlot);
    StartTrafficCrashing(&g_crashActionDirector, t->m_crashed[t->m_numCars[3]], crashSlot);
    other->model = t->m_crashed[t->m_numCars[3]]->m_matrix;
    other->box = &t->m_crashed[t->m_numCars[3]]->m_boxMax;
    t->m_numCars[3]++;
    if (g_session) {
        CB3StageLogic *mode = g_session->mode;
        if (mode && (mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE
                     || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE))
            CrashScoreAddTracked(&g_crashScore, (char *)other->obj, (char *)old, *(bool *)&counted);
    }
    // The trailer crashes with its truck.
    if ((char)withTrailer && old->m_trailer) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == SLOTTYPE_TRAFFIC && (void *)slots[j].obj == old->m_trailer)
                break;
        }
        CrashTrafficBody(&slots[j], ownerSlot, crashSlot, counted, 0, 1);
        CPoolCar *trailer = (CPoolCar *)slots[j].obj;
        CPoolCar *mine = (CPoolCar *)other->obj;
        trailer->m_isTrailer = 1;
        trailer->m_towPartner = mine;
        mine->m_isTrailer = 0;
        mine->m_towPartner = trailer;
    }
    // The truck crashes with its trailer.
    if ((char)withTruck && old->m_leader) {
        int j = 0;
        for (; j < Count(); j++) {
            if (slots[j].type == SLOTTYPE_TRAFFIC && (void *)slots[j].obj == old->m_leader)
                break;
        }
        CrashTrafficBody(&slots[j], ownerSlot, crashSlot, counted, 1, 0);
        CPoolCar *truck = (CPoolCar *)slots[j].obj;
        CPoolCar *mine = (CPoolCar *)other->obj;
        mine->m_isTrailer = 1;
        mine->m_towPartner = truck;
        truck->m_isTrailer = 0;
        truck->m_towPartner = mine;
    }
    // The driving car leaves its route and its road link.
    old->m_flags |= TRAFFICFLAG_CRASHED;
    if (g_trafficTimedSections)
        return;
    old->m_placeFlags |= 1;
    if (old->m_route) {
        old->m_route->LeaveLightQueues();
        old->m_route->LeaveLane();
        CTrafficCar *route = old->m_route;
        ResetRouteFields(route);
        route->carInFront = g_trafficSystem.m_freeRoutes->index;
        g_trafficSystem.m_freeRoutes = route;
        ClearSlotBit(g_trafficSystem.m_usedRoutes, route->index);
        route->m_flags &= ~CARFLAG_USED;
        old->m_route = 0;
    }
    if (old->m_link) {
        old->m_link = 0;
        old->m_linkParam = -1.0f;
    }
    // Neither arm ever runs here: with g_trafficTimedSections the function has returned above, and TRAFFICFLAG_CRASHED is set.
    if (g_trafficTimedSections) {
        if (old->m_trailer)
            old->m_trailer->Remove();
    } else if (old->m_trailer && !(old->m_flags & TRAFFICFLAG_CRASHED)) {
        old->m_trailer->Remove();
    }
    SlotReleaseCar(old);
    old->m_flags = 0;
}

// FUNCTION: 0x00114d10
// Clears up the crash of racer `racerIndex` (m_racerIndex of a body = the racer whose crash it belongs to). If the game mode
// agrees (ClearUpCrash), every body of the crash is reset: crashed traffic, loose props and loose parts leave the world, a
// network player's car is put far below the track until it is placed again. The mode is told before and after of each
// racer's car in the crash (OnPreCrashReset, OnPostCrashReset).
void __stdcall ClearCrashingBodies(CEntityTable *table, int racerIndex)
{
    CB3StageLogic *mode = g_session->mode;
    bool released[kMaxRacers];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CCarObject *car = table->slots[i].obj;
        released[i] = false;
        if (((CPlayerCar *)car)->m_racerIndex == racerIndex) {
            mode->OnPreCrashReset((CCarEntity *)car);
            released[i] = true;
        }
    }
    if (mode->ClearUpCrash(racerIndex)) {
        for (int j = 0; j < table->Count(); j++) {
            CEntitySlot *slot = &table->slots[j];
            if (table->slots[j].IsBody()) {
                CCarObject *car = slot->obj;
                if (((CPlayerCar *)car)->m_racerIndex == racerIndex) {
                    if (slot->type == SLOTTYPE_WRECK || slot->type == SLOTTYPE_LOOSE_PROP || slot->type == SLOTTYPE_PART) {
                        car->Reset();
                        slot->dirty = 1;
                    } else if (slot->type != SLOTTYPE_NETWORK_CAR) {
                        car->Reset();
                    } else {
                        ((CPlayerCar *)car)->m_matrix->row[3].y = -100000.0f;
                        SetCarMatrix((CB3CollidingBody *)car, ((CPlayerCar *)car)->m_matrix);
                        ((CPlayerCar *)car)->m_removed = true;
                    }
                }
            }
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (released[i])
            mode->OnPostCrashReset((CCarEntity *)table->slots[i].obj);
    }
}

// FUNCTION: 0x00114e60
// Lists for every racer the crashed traffic cars within 16 m, at most 16 of them.
void BuildNearLists(CVehicleBank *table)
{
    int racers = g_raceState.numRacers;
    for (int i = 0; i < racers; i++) {
        table->m_numNear[i] = 0;
        for (int j = 0; j < table->m_numCars[3]; j++) {
            CVec4 diff = Vec4Sub(table->m_slots[i].model->row[3], table->m_crashed[j]->m_matrix->row[3]);
            float d = LengthSq(diff);
            if (d < krNearContactSq && table->m_numNear[i] < 16) {
                ((unsigned char *)table->m_near)[i * 16 + table->m_numNear[i]] = (unsigned char)j;
                table->m_numNear[i]++;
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
#include "world/entitymgr.h"
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
typedef char CheckOff_BlastIds[offsetof(CVehicleBank, m_crashed) == 0xE6B80 && offsetof(CVehicleBank, m_blastIds) == 0xE9CA8 ? 1 : -1];
#define g_blastBank (*(CVehicleBank *)&g_carMgr)    // the entity bank at 0x0064B310
// How strong a car's crashbreaker is, and how far it reaches in metres.
struct SBlastTune { float force; float range; };
extern SBlastTune g_blastTable[];       // 0x005A8D18 per player car: force, range of its crashbreaker
extern float g_blastRangeNarrow;             // 0x003EBE84 20 m, with `narrow`
extern float g_blastRangeWide;             // 0x003EBE88 30 m, with `wide`
extern float g_blastForceNarrow;             // 0x003EBE8C 2
extern float g_blastForceWide;             // 0x003EBE90 3
extern int   g_blastDirs;               // 0x003EBE94 6 ways a car is made to turn over, one after the other
#include "core/vec4init.h"
extern const CVec4F kPartAxisX;  // 0x0040ADE0 (1,0,0,0)
extern float g_blastDebrisScale;        // 0x003EBE98 35
extern float g_blastSpinScale;          // 0x003EBE9C 0.35
struct CSlotCar;

// One loose prop or part inside the radius is thrown away from the centre and up, off its own centre by a random amount so
// that it spins.
// push (its direction, then the impulse) and offCentre (the random offset) must be DoCrashBreakerBlast's own locals.
static __forceinline void BlastObject(CB3CollidingBody *object, const CVec4 &myPos, float range, CVec4 &push, CVec4 &offCentre)
{
    CVec4 pos = object->m_matrix->row[3];
    push.v = _mm_sub_ps(pos.v, myPos.v);
    float dist = push.Length();
    if (range > dist) {
        if (IsNearZero(push)) {
            push.x = 0.0f;
            push.z = 0.0f;
        } else
            push.Normalise();
        push.y = 0.65f;
        push.Normalise();
        float fall = ClampF((1.0f - dist / range) * 2.0f, 0.0f, 1.0f);
        float force = object->m_mass * fall;
        force *= g_blastDebrisScale;
        push *= force;
        CRandom *rng = &g_crashActionDirector.m_rng;
        float offX = (float)(unsigned)rng->Int() * g_breakerRandScale;
        offX -= 0.5f;
        offCentre.x = offX;
        offCentre.y = 0.5f * ((float)(unsigned)rng->Int() * g_breakerRandScale);
        offCentre.z = (float)(unsigned)rng->Int() * g_breakerRandScale - 0.5f;
        offCentre.Normalise();
        float offLength = (float)(unsigned)rng->Int() * g_breakerRandScale;
        float spin = object->m_boundRadius;              // must be a local
        offLength = offLength * g_blastSpinScale * spin;
        offCentre *= offLength;
        CVec4 at = object->m_matrix->row[3];
        CVec4 hitPoint;
        hitPoint.v = _mm_add_ps(at.v, offCentre.v);
        ((CCarEntity *)object)->ApplyImpulse(push, hitPoint);
        object->m_atRest = false;
    }
}

// DoCrashBreakerBlast must call 0x111750 through this helper.
inline void BlastHitCar(CCarEntity *car, CCarMgr *mgr, CB3TrafficVehicle *drv)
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
// The shock wave of a crashbreaker, with `wide` of a traffic vehicle that explodes (CPoolCar::ExplodeVehicle), or with `narrow`
// of the crashbreaker pickup (fx/crashpickups.cpp; in a crash battle it blows up the other player's car). A traffic car
// makes one only once, as far as the four places of m_blastIds go. Driving traffic in range crashes and steers into
// the car; crashed traffic, loose props and loose parts are thrown away, the harder the nearer; the car itself blows up
// (IgniteVehicle). The four nearest cars of local players should burn too, but m_crashed only holds crashed
// traffic (DRIVERKIND_TRAFFIC), so nearCount stays 0.
// Every local here must stay as it is (also `dist` in the traffic loop): any edit above the two pool loops can change their
// code.
void __stdcall DoCrashBreakerBlast(CCarMgr *mgrIn, CCarView *carIn, bool wide, bool narrow)
{
    CVehicleBank *mgr = (CVehicleBank *)mgrIn;
    CVec4 myPos = ((const CCarEntity *)carIn)->Matrix().row[3];
    CVec4 push, offCentre;                           // push direction (cars and pools) and random offset (pools), see BlastObject
    int nearCount = 0;
    if (((CCarEntity *)carIn)->m_driverKind == DRIVERKIND_TRAFFIC) {
        unsigned char ownId = ((CPoolCar *)carIn)->m_driver;
        int i = 0;
        do {
            unsigned char id = mgr->m_blastIds[i];
            if (id == 0xFF) {
                mgr->m_blastIds[i] = ownId;
                break;
            }
            if (id == ownId)
                return;
            i++;
        } while (i < 4);
    }
    float range, force;
    if (wide) {
        range = g_blastRangeWide;
        force = g_blastForceWide;
    } else if (narrow) {
        range = g_blastRangeNarrow;
        force = g_blastForceNarrow;
    } else {
        CgsID id = ((CCarEntity *)carIn)->m_racer->progress.CarId();
        range = BlastRangeOf(id);
        force = BlastForceOf(id);
    }
    float limit = range;
    if (wide)
        carIn->HitAllSides();
    // Driving traffic.
    for (int ti = 0; ti < 254; ti++) {
        CB3TrafficVehicle *drv = &g_trafficDrivers[ti];
        if (TRAFFICFLAG_USED & drv->m_flags) {
            if (!(drv->m_flags & TRAFFICFLAG_CRASHED)) {
                CVec4 toCar;
                toCar.v = _mm_sub_ps(drv->m_matrix.row[3].v, myPos.v);
                {
                    float dist = toCar.Length();
                    if (range > dist)
                        BlastHitCar((CCarEntity *)carIn, mgrIn, drv);
                }
            }
        }
    }
    // Crashed traffic: thrown away and up, then a second kick that turns it over or round, and it loses all its parts. The
    // explosive kind of vehicle blows up too (IgniteVehicle) when it is within half the range.
    float nearDist[4];
    CPoolCar *nearCar[4];
    for (int i = 0; i < mgr->m_numCars[3]; i++) {
        CPoolCar *wreck = mgr->m_crashed[i];
        CVec4 pos = wreck->Matrix().row[3];
        push.v = _mm_sub_ps(pos.v, myPos.v);
        float dist = push.Length();
        if (dist < range) {
            if (IsNearZero(push)) {
                push.x = 0.0f;
                push.z = 0.0f;
            } else
                push.Normalise();
            push.y = 0.7f;
            push.Normalise();
            float fall = ClampF((1.0f - dist / range) * 2.0f, 0.0f, 1.0f);
            float kick = 1600.0f * (force * (fall / wreck->m_mass));
            ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_LIFT, kick, &push);
            int dir = i % g_blastDirs;
            switch (dir) {              // the wrecks get one of six kicks in turn; the numbers mean nothing else
            case 0: {
                CVec4 kickDir; kickDir.v = kPartAxisY.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_FRONT, kick, &kickDir);
                break;
            }
            case 1: {
                CVec4 kickB; kickB.v = kPartAxisY.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_RIGHT, kick, &kickB);
                break;
            }
            case 2: {
                CVec4 kickDir; kickDir.v = kPartAxisX.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_FRONT_QUIET, kick, &kickDir);
                break;
            }
            case 3: {
                CVec4 kickDir; kickDir.v = kPartAxisX.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_REAR_QUIET, kick, &kickDir);
                break;
            }
            case 4: {
                CVec4 kickE; kickE.v = kPartAxisY.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_LEFT, kick, &kickE);
                break;
            }
            case 5: {
                CVec4 kickDir; kickDir.v = kPartAxisX.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_REAR_QUIET, kick, &kickDir);
                break;
            }
            default: {
                CVec4 kickD; kickD.v = kPartAxisY.v;
                ((CSlotCar *)wreck)->FireAirRamWithDirection(RAM_REAR, kick, &kickD);
                break;
            }
            }
            SCarDamage *parts = wreck->m_damage;
            parts->level = DAMAGELEVEL_WORST;
            parts->pending |= DAMAGEFX_GLASS;
            ((CCarView *)wreck)->DetachAll(true);
            if (g_trafficCarIds[wreck->m_modelIndex] == 0x77042838671E0800ULL && range * 0.5f > dist) {
                IgniteVehicle((const CPartVec3 *)&wreck->Matrix().row[3], (CVehicle *)wreck);
                ((CCarView *)wreck)->HitAllSides();
            } else if ((1 << (unsigned char)wreck->m_driverKind) & (1 << DRIVERKIND_LOCAL)) {
                if (limit > dist) {
                    int n = nearCount;
                    if (n < 4)
                        nearCount = ++n;
                    // The original's own bug, kept: it compares with entry k itself (0x1156B0), not with the one
                    // before it. While the list grows, that entry is the new slot, so what it holds there decides
                    // how far the car moves up.
                    int k = n - 1;
                    while (0 < k && dist < nearDist[k]) {
                        nearCar[k] = nearCar[k - 1];
                        nearDist[k] = nearDist[k - 1];
                        k--;
                    }
                    nearCar[k] = wreck;
                    nearDist[k] = dist;
                    if (n == 4)
                        limit = nearDist[3];
                }
            }
        }
    }
    // Loose parts, then loose props. The loops must name the bank itself, not the parameter.
    for (int i = 0; i < 64; i++) {
        CLooseBodyPart *object = &g_blastBank.m_bodyParts[i];
        if (((1ULL << i) & g_blastBank.m_usedParts) != 0 && object)
            BlastObject(object, myPos, range, push, offCentre);
    }
    for (int i = 0; i < 32; i++) {
        CCrashObj *object = &g_blastBank.m_looseProps[i];
        if (((1ULL << i) & g_blastBank.m_usedProps) != 0 && object)
            BlastObject(object, myPos, range, push, offCentre);
    }
    IgniteVehicle((const CPartVec3 *)&((const CCarEntity *)carIn)->Matrix().row[3], (CVehicle *)carIn);
    while (nearCount) {
        CPoolCar *wreck = nearCar[--nearCount];
        wreck->m_damage->pointMask |= 0xF0;
        wreck->m_damage->pending |= DAMAGEFX_BURNT;
        const CPartVec3 *src = (const CPartVec3 *)&wreck->Matrix().row[3];
        CPartVec3 *dst = (CPartVec3 *)wreck->m_damage->explosionPos;
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        wreck->m_damage->explosionTime = g_worldTime;
    }
}

// IsBody and IsCar for the places in 0x111CD0 where they are expanded: a body with physics (IsBody 0x10FB20: a
// car, or a loose prop or part), and a car alone (IsCar 0x10FB50). They must take the slot, not its type.
static __forceinline bool SlotIsBody(const CEntitySlot *s)
{
    return s->type == SLOTTYPE_PLAYER_CAR || s->type == SLOTTYPE_AI_CAR || s->type == SLOTTYPE_NETWORK_CAR || s->type == SLOTTYPE_WRECK
        || s->type == SLOTTYPE_LOOSE_PROP || s->type == SLOTTYPE_PART;
}
static __forceinline bool SlotIsCar(const CEntitySlot *s)
{
    return s->type == SLOTTYPE_PLAYER_CAR || s->type == SLOTTYPE_AI_CAR || s->type == SLOTTYPE_NETWORK_CAR || s->type == SLOTTYPE_WRECK;
}
// IsBody where it must be a call (0x10FB20).
#pragma inline_depth(0)
static __forceinline bool SlotIsBodyCall(const CEntitySlot *s) { return s->IsBody(); }
#pragma inline_depth()
static __forceinline void SwapSlots(CSlotContact *c)
{
    CEntitySlot *t = c->a;
    c->a = c->b;
    c->b = t;
}

// 0x0012FA40 (physics/partdamage.cpp): applies one hit to a car's body.
void __stdcall ImpactVehicleDeform(SCarDamage *damage, int trafficType, SCarPartFx *block, CCarView *car, SCarDefinition *def,
                                CgsID owner, int slotType, int damageCause, const CVec4 *pos, const CVec4 *dir,
                                float strength, bool atOnce);

// 0x111CD0 must call these two functions through wrappers.
static __forceinline void CallReleasePayloads(CCarView *car, bool hit, SCarDamage *dmg, char *player)
{
    car->ReleasePayloads(hit, dmg, player);
}

static __forceinline void CarPropResponseCall(void *world, CSlotContact *pair)
{
    CarPropResponse(world, pair);
}

#pragma inline_depth(1)
// FUNCTION: 0x00111CD0 CollideAndRespond
// Two entity slots whose boxes overlap: runs the handler for their types, with the slots swapped where it wants them the
// other way round. If they really touch and both are crashed cars, both are damaged (ImpactVehicleDeform), and in the modes
// with UseCrashBattleScoring (`shareDamage`) the added damage is shared out between the players.
// The slots, their types and the cars must be read again at every use, not kept in locals.
void CSlotContact::CollideAndRespond(void *world)
{
    CONV_STACK(world);
    point.v = _mm_setzero_ps();
    normal.v = _mm_setzero_ps();
    hit = false;
    strength = 0.0f;
    pad2D[0] = 0;
    if (a->type == SLOTTYPE_NOTHING)
        return;
    if (b->type == SLOTTYPE_NOTHING)
        return;
    if ((SlotIsBody(a) && b->type == SLOTTYPE_TRAFFIC) || (SlotIsBody(b) && a->type == SLOTTYPE_TRAFFIC)) {
        if (a->type == SLOTTYPE_TRAFFIC)
            SwapSlots(this);
        if (SlotIsCar(a))
            VehicleTrafficResponse(world, this);
        else
            LooseObjectTrafficResponse(world, this);
    } else if (SlotIsRacer(a) && SlotIsRacer(b)) {
        if (!OBJ(a)->m_crashed && !OBJ(b)->m_crashed) {
            RaceCarRaceCarResponse(this);
        } else {
            if (!OBJ(b)->m_crashed)
                SwapSlots(this);
            SContactWorld w = { world };
            BodyBodyResponse(w, this);
        }
    } else if ((SlotIsBodyCall(a) && b->type == SLOTTYPE_PROP) || (SlotIsBodyCall(b) && a->type == SLOTTYPE_PROP)) {
        if (a->type == SLOTTYPE_PROP)
            SwapSlots(this);
        CarPropResponseCall(world, this);
    } else if (SlotIsBodyCall(a) && SlotIsBodyCall(b)) {
        if (IsRacerSlot((const unsigned char *)b))
            SwapSlots(this);
        SContactWorld w = { world };
        BodyBodyResponse(w, this);
    }
    if (!hit)
        return;
    if (!SlotIsCar(a) || !b->IsCar())
        return;
    if (!OBJ(a)->m_crashed || !OBJ(b)->m_crashed)
        return;
    // Two crashed cars: first a is damaged, then b.
    bool crashMode = g_game.IsCrashMode();
    bool shareDamage = crashMode ? g_session->mode->UseCrashBattleScoring() : false;
    CVec4 dir;
    dir.v = _mm_sub_ps(a->model->row[3].v, b->model->row[3].v);
    SlotNormalise(&dir);
    float wearBefore, addedA, addedB;
    int trafficType;
    CgsID owner;
    CCarView *carA = (CCarView *)a->obj;
    SCarDefinition *def = carA->m_def;
    SCarDamage *dmgA = carA->m_damage;
    if (a->type == SLOTTYPE_WRECK) {
        owner = g_trafficCarIds[((CPoolCar *)carA)->m_modelIndex];
        trafficType = ((CPoolCar *)carA)->m_type;
        if (IsRacerSlot((const unsigned char *)b))
            CallReleasePayloads(carA, crashMode, dmgA, (char *)b->obj);
        else
            CallReleasePayloads(carA, crashMode, dmgA, 0);
    } else {
        owner = RACER_CAR_ID(((CVehicle *)carA)->m_racer);
        trafficType = TRAFFICTYPE_CAR;
    }
    if (shareDamage)
        wearBefore = dmgA->fx.totalWear;
    ImpactVehicleDeform(dmgA, trafficType, &dmgA->fx, carA, def, owner, a->type, DAMAGECAUSE_CAR, &point, &dir, strength, 0);
    if (shareDamage) {
        addedA = dmgA->fx.totalWear - wearBefore;
        if (addedA < 0.0f)
            addedA = 0.0f;
    }
    CCarView *carB = (CCarView *)b->obj;
    SCarDamage *dmgB = carB->m_damage;
    def = carB->m_def;
    if (b->type == SLOTTYPE_WRECK) {
        owner = g_trafficCarIds[((CPoolCar *)carB)->m_modelIndex];
        trafficType = ((CPoolCar *)carB)->m_type;
        if (IsRacerSlot((const unsigned char *)a))
            CallReleasePayloads(carB, crashMode, dmgB, (char *)a->obj);
        else
            CallReleasePayloads(carB, crashMode, dmgB, 0);
    } else {
        owner = RACER_CAR_ID(((CVehicle *)carB)->m_racer);
        trafficType = TRAFFICTYPE_CAR;
    }
    if (shareDamage)
        wearBefore = dmgB->fx.totalWear;
    ImpactVehicleDeform(dmgB, trafficType, &dmgB->fx, carB, def, owner, b->type, DAMAGECAUSE_CAR, &point, &-dir, strength, 0);
    if (shareDamage) {
        addedB = dmgB->fx.totalWear - wearBefore;
        if (addedB < 0.0f)
            addedB = 0.0f;
        g_crashScore.ShareContact((char *)carA, addedA, addedB, (char *)carB);
    }
    HandleCrashingVehicleVehicleCollision(&g_crashActionDirector.m_rng, this);
}
#pragma inline_depth()

// ---- 0x110AF0: the entity table's per-frame update ---------------------------------------------------------
// Called by CB3World's update (0x1AA85A) with g_world+0x3C910.
// Works out the bounding box of every slot but the standing props', sorts the ends of the boxes along x and goes along them to
// find the pairs of slots that overlap (at most 256), lets each body collide with the world (CollideWithWorld), then runs the
// contact handlers, the lists of crashed cars near each racer, the crash director, the update of every car, loose prop and
// loose part (Update), and the damage of racers' wrecks that touch the world.
#include <stdlib.h>

#define BANK ((CVehicleBank *)bank)
#define BANK_SLOTS (((CEntityTable *)bank)->slots)

// The slot type of a racer's car, from who drives it (CRaceProgress::kind).
static __forceinline int RacerSlotType(int racerKind)
{
    switch (racerKind) {
    case RACERKIND_PLAYER: return SLOTTYPE_PLAYER_CAR;
    case RACERKIND_NETWORK: return SLOTTYPE_NETWORK_CAR;
    case RACERKIND_AI:
    case RACERKIND_GHOST: return SLOTTYPE_AI_CAR;   // must be one arm for both
    default: return SLOTTYPE_AI_CAR;
    }
}

// FUNCTION: 0x00110AF0 ?UpdateEntityPhysics@@YGXPAXM@Z
// The update described above. After it a racer's wreck whose body touches the world is damaged by that, with the strength of the
// hit. `active` = the slots whose box has begun but not ended yet along x.
void __stdcall UpdateEntityPhysics(void *bankp, float dt)
{
    char *bank = (char *)bankp;
    short active[256];
    int numActive = 0;
    CEntitySlot *s = BANK_SLOTS;
    for (int i = 0; i < BANK->m_numSlots; s++, i++) {
        if (s->type != SLOTTYPE_PROP)
            UpdateSlotBounds(s);
    }
#define sweep (BANK->m_sweep[0])   // must not be a local
    for (int i = 0; i < BANK->m_numSweep; i++) {
        SAxisEnd *end = &sweep[i];
        CEntitySlot *s = &BANK_SLOTS[(short)end->id];
        if (end->isMin)
            *(int *)&end->value = *(int *)&s->minX;     // must be copied as whole numbers
        else
            *(int *)&end->value = *(int *)&s->maxX;
    }
    // Along x: a slot whose box begins is tested against all whose boxes are open there.
    qsort(sweep, BANK->m_numSweep, 8, (int (__cdecl *)(const void *, const void *))CompareFloatsAscending);
    BANK->m_numContacts = 0;
    CSlotContact *contacts = BANK->m_contacts;
    for (int e = 0; e < BANK->m_numSweep; e++) {
        short *cur = (short *)&sweep[e].id;
        if (sweep[e].isMin) {
            for (int k = 0; k < numActive; k++) {
                short ia = *cur, ib = active[k];
                if (BANK_SLOTS[ia].maxZ > BANK_SLOTS[ib].minZ && BANK_SLOTS[ib].maxZ > BANK_SLOTS[ia].minZ &&
                    CanSlotsInteract(&BANK_SLOTS[ia], &BANK_SLOTS[ib]) &&
                    BANK_SLOTS[ia].maxY > BANK_SLOTS[ib].minY && BANK_SLOTS[ib].maxY > BANK_SLOTS[ia].minY) {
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
    // The bodies against the world, then the pairs, then the cars and loose things move.
    for (int i = 0; i < BANK->m_numSlots; i++) {
        CEntitySlot *s = &BANK_SLOTS[i];
        char t = s->type;
        if (s->IsBody()) {
            CVehicle *obj = OBJ(s);
            if ((!obj->m_atRest || t == SLOTTYPE_PART) && !s->dirty)
                ((CBodySlots *)obj)->CollideWithWorld();
            OBJ(s)->m_touchingCar = 0;
        }
    }
    for (int i = 0; i < BANK->m_numContacts; i++)
        contacts[i].CollideAndRespond(bank);
    for (int i = 0; i < BANK->m_numCars[0]; i++)
        ((CVehicle *)BANK->m_localCars[i])->m_collisionOff = 0;
    for (int i = 0; i < BANK->m_numCars[1]; i++)
        ((CVehicle *)&BANK->m_aiCars[i])->m_collisionOff = 0;
    for (int i = 0; i < BANK->m_numCars[2]; i++)
        ((CVehicle *)&BANK->m_networkCars[i])->m_collisionOff = 0;
    for (int i = 0; i < BANK->m_numCars[3]; i++)
        ((CVehicle *)BANK->m_crashed[i])->m_collisionOff = 0;
    BuildNearLists(BANK);
    UpdateCrashDirector(&g_crashActionDirector, dt);
    for (int i = 0; i < BANK->m_numCars[0]; i++)
        ((CBodySlots *)BANK->m_localCars[i])->Update(dt);
    for (int i = 0; i < BANK->m_numCars[1]; i++)
        ((CBodySlots *)&BANK->m_aiCars[i])->Update(dt);
    for (int i = 0; i < BANK->m_numCars[2]; i++)
        ((CBodySlots *)&BANK->m_networkCars[i])->Update(dt);
    for (int i = 0; i < BANK->m_numCars[3]; i++)
        ((CBodySlots *)BANK->m_crashed[i])->Update(dt);
    unsigned __int64 bit = 1;
    for (int i = 0; i < 32; i++) {
        if (BANK->m_usedProps & bit)
            ((CBodySlots *)&BANK->m_looseProps[i])->Update(dt);
        bit <<= 1;
    }
    unsigned __int64 bitB = 1;
    for (int i = 0; i < 64; i++) {
        if (BANK->m_usedParts & bitB)
            ((CBodySlots *)&BANK->m_bodyParts[i])->Update(dt);
        bitB <<= 1;
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CVehicle *car = (CVehicle *)BANK_SLOTS[i].obj;
        // Wall means a wall only for a car that drives; for a crashed one BodyContactStep sets it for the ground too.
        if (car->m_touching && car->m_contactKind == CONTACTKIND_WALL && car->m_crashed) {
            CRacer *racer = car->m_racer;
            float strength = car->m_hitStrength;
            int kind = RacerSlotType(racer->progress.kind);
            SCarDamage *damage = car->m_damage;
            // 0xC: not a traffic car.
            ImpactVehicleDeform(damage, 0xC, &damage->fx, (CCarView *)car, car->m_def,
                             RACER_CAR_ID(racer), kind, DAMAGECAUSE_WORLD,
                             &car->m_contactPoint, &car->m_contactNormal, strength, 0);
            car->m_damage->fx.wreckOnWorld = 1;
        } else {
            car->m_damage->fx.wreckOnWorld = 0;
        }
    }
}
#undef BANK_SLOTS
#undef BANK

// ==== data this file owns, in the original's order ====
int g_physicsMonitorId3 = -1;                            // 0x003EBDCC
int g_physicsMonitorId4 = -1;                            // 0x003EBDD0
int g_physicsMonitorId5 = -1;                            // 0x003EBDD4
int g_physicsMonitorId6 = -1;                            // 0x003EBDD8
int g_physicsMonitorId7 = -1;                            // 0x003EBDDC
int g_physicsMonitorId8 = -1;                            // 0x003EBDE0
int g_physicsMonitorId9 = -1;                            // 0x003EBDE4
int g_physicsMonitorId10 = -1;                           // 0x003EBDE8
int g_physicsMonitorId11 = -1;                           // 0x003EBDEC
int g_physicsMonitorId12 = -1;                           // 0x003EBDF0
int g_physicsMonitorId13 = -1;                           // 0x003EBDF4
int g_physicsMonitorId14 = -1;                           // 0x003EBDF8
int g_physicsMonitorId15 = -1;                           // 0x003EBDFC
int g_physicsMonitorId16 = -1;                           // 0x003EBE00
int g_physicsMonitorId17 = -1;                           // 0x003EBE04
int g_physicsMonitorId18 = -1;                           // 0x003EBE08
int g_physicsMonitorId19 = -1;                           // 0x003EBE0C
int g_physicsMonitorId20 = -1;                           // 0x003EBE10
int g_physicsMonitorId21 = -1;                           // 0x003EBE14
int g_physicsMonitorId22 = -1;                           // 0x003EBE18
int g_physicsMonitorId23 = -1;                           // 0x003EBE1C
int g_physicsMonitorId24 = -1;                           // 0x003EBE20
int g_physicsMonitorId25 = -1;                           // 0x003EBE24
int g_physicsMonitorId26 = -1;                           // 0x003EBE28
int g_physicsMonitorId27 = -1;                           // 0x003EBE2C
int g_physicsMonitorId28 = -1;                           // 0x003EBE30
int g_physicsMonitorId29 = -1;                           // 0x003EBE34
int g_physicsMonitorId30 = -1;                           // 0x003EBE38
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
float g_blastRangeNarrow = 20.0f;                             // 0x003EBE84
float g_blastRangeWide = 30.0f;                             // 0x003EBE88
float g_blastForceNarrow = 2.0f;                              // 0x003EBE8C
float g_blastForceWide = 3.0f;                              // 0x003EBE90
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
// The `= 0` must be written out: it decides where the globals are placed.
bool g_aiPhysicsRegistered = false;                             // 0x004A1D8C
int g_maxSortCount = 0;                                  // 0x004A1D90 nothing touches these two. The PS2 version's B3PhysicsManager.cpp has
int g_sortCount = 0;                                     // 0x004A1D94 _gnMaxSortCount and _gnSortCount here, in front of the two restitutions
float g_crashPairRestitution = 0.0f;                     // 0x004A1D98
int g_looseTrafficRestitution = 0;                                  // 0x004A1D9C
// ==== end of data ====
