// Harness driver for src/vehicle/entitytable.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20" /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/entitycontacts.h"
#include "game/racers.h"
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
#include "vehicle/crashdirector.h"
#include "world/trafficlight.h"

CEntityTable g_entityTable;                      // 0x0064B310
CDebugShape *volatile g_shapeOut;
volatile int g_sink;
static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;
#include "common/leafclob.h"

// 0x114270: slot=EAX (kept).
// (real now: src/vehicle/entitytable.cpp)
// 0x40AE0 InvertRigid and 0x11F890 (this=EDI, aligned frame, ret 8) stand-ins for 0x111230.
static CMatrix *volatile g_nlSink;
#include "render/normaliselook_real.h"     // esc186: the real leaf body (was ASM_OPAQUE + g_clob)
bool CVehicle::ResetOnTrack(bool a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    int t = g_s;
    g_clob(0);
    ((int *)this)[0] = t;
    ((int *)this)[1] = t + 1;
    g_s = a + b + t;
    g_s = t;                // (as aicarphysics.standins.cpp) reading the bool puts this in EAX; the game has EDI
    return t != 0;
}
// 0x111AC0 (LinkSlot) is real now (src/vehicle/entitytable.cpp).

static volatile int g_t2, g_t3, g_t4, g_t5;
// 0x1084E0: the real body (entitytable.bind.cpp).
// 0x197A20: progress=EDI (score.cpp). Shaped like the real body: the boost bar's Add (0x17A530, this=ESI, amount
// on the stack, ret 4) takes ESI, so progress, kept across Add and the mode's virtual call, gets EDI.
float g_takedownBoostH;                      // 0x003F7420 (score tuning)
int g_takedownPointMulH;                    // 0x003F7430 (score tuning)
void *volatile harness_escape_takedown[] = { &g_takedownBoostH, &g_takedownPointMulH };
void CBoostBar::Add(float amount)
{
    CONV_STACK(amount);
    g_clob(0);
    m_fill = amount;     // w49r: this=ESI like the real body (members written after the call; was a sink write: EAX)
    m_earned = amount;
}
// The real body's statements (score.cpp), the mode's ScoreFlags virtual call as g_clob.
void HandlePropHit(CRaceProgress *p)
{
    char *q = (char *)p;
    if (*(int *)(q + 0x27C) != 3) {
        if (*(*(char **)(q + 0xC8) + 0x18FA))
            return;
        int streak = *(int *)(q + 0x590) + 1;
        *(int *)(q + 0x58C) = *(int *)(q + 0xC);
        *(int *)(q + 0x588) = *(int *)(q + 0x588) + 1;
        *(int *)(q + 0x590) = streak;
        if (*(int *)(q + 0x590) > *(int *)(q + 0x594))
            *(int *)(q + 0x594) = *(int *)(q + 0x590);
        p->boostBar.Add(g_takedownBoostH);
        int n = *(int *)(q + 0x590) * g_takedownPointMulH;
        if (g_clob(0) & 1) {
            int pts = (int)(float)n;
            *(int *)(q + 0x4C) += pts;
            *(int *)(q + 0xB8) += pts;
        }
    }
}
// 0x11A020 (this=EAX, model=EDI, vec=EBX, prop on the stack, ret 4; aligned frame): not decompiled.
static CVec4 *volatile g_v4Sink;
// CCrashObj::Init 0x11A020: the real body (with its callees) in entitytable.crashobj.cpp.
// 0x113960: the real body (src/vehicle/entitytable.cpp, p567; was an aligned-frame stand-in).
PIN_FUNC(CarPropResponse);
PIN_FUNC(BodyBodyResponse);
static void __fastcall FSink(int a, int b) { g_s = a + b; }
static void (__fastcall *volatile g_fsink)(int, int) = FSink;
// 0x111BD0 UnlinkSlot: the real body (src/vehicle/entitytable.cpp, MATCH); esc569 dropped the opaque stand-in.

int __cdecl CompareFloatsAscending(const float *a, const float *b);
PIN_FUNC(CompareFloatsAscending);

// 0x17DAB0: player=EBX, car=EDI, state=ESI (callee-saved, used after an opaque call).
void CrashScoreHit(char *player, char *car, CB3CrashScore *state)
{
    g_clob(0);
    g_s += *player + *car + *(char *)state;
    g_s += player[1] + car[1] + ((char *)state)[1];
}
// 0x125AC0: this=EDI.
void CCarView::ReleasePayload()
{
    if (m_touching) {
        m_touching = 1;
        for (int i = 0; i < m_contactSurface; i++) {
            g_clob(i);
            g_s += m_collisionOff;
        }
    }
}

// 0x10A440 SetCarMatrix: the real body (entitytable.bind.cpp).
// ---- 0x110280 callees (stand-ins) ----
extern int g_aiPhysicsMonitorId;                   // 0x003EBDC0
extern int g_physicsMonitorIds[];           // 0x003EBDCC
extern bool g_aiPhysicsRegistered;                        // 0x004A1D8C
// 0x117730 (this=EAX), 0x122500 (car=ESI), 0x119F40 (slot=ESI), 0x1068A0 (slot=ESI).
void CVehicle::SetUpLocalCar() { m_speed = -1.0f; g_clob(5); }
void ConstructVehiclePhysics(CVehicle *car)
{
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    g_s += (int)car;
}
void ConstructProp(CCrashObj *s)
{
    g_clob(7);
    g_t2 += (int)s;
    g_clob(8);
    g_t3 += (int)s;
}
void CVehicleTuning::SetDefaults() { m_gearReverse = 0.0f; m_gearNeutral = 0.0f; }
struct CVehicleBank;
void __stdcall ResetVehicleBank(CVehicleBank *bank);
extern "C" __declspec(dllexport) void HarnessEntry10(CVehicleBank *bank)
{
    ResetVehicleBank(bank);                      // 0x1A9DCC: lea eax,[ebx+0x3C910]; push eax
}
void __stdcall ClearCrashingBodies(CEntityTable *mgr, int index);
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CEntitySlot *s, CEntitySlot *t, CB3TrafficVehicle *car, CCarView *cv, SCarDamage *dmg, char *player, bool hit)
{
    cv->ReleasePayloads(hit, dmg, player);
    if (s->IsCar())
        g_sink = 1;
    if (s->IsBody())
        g_sink = 2;
    if (t->IsBody())
        g_sink = 3;
    g_shapeOut = s->GetShape();
    if (s->CanCollide(t->obj ? t : s))
        g_sink = 4;
    g_sink = CollideKind(t, s);
    g_entityTable.AddTrafficCar(car);
}

// 0x1A39B0: mgr=EAX, car=EBX (kept direct: no aligned locals here).
extern "C" __declspec(dllexport) void HarnessEntry9(CEntityTable *mgr, int index)
{
    ClearCrashingBodies(mgr, index);                // 0x106189 / 0x10D40E: mgr=g_carMgr, racer index
}
// 0x111BD0 as RetireFinishedSlots calls it (+0x1BD: table in EDX, index in EDI, kept after the call).
extern "C" __declspec(dllexport) void HarnessEntry71(CEntityTable *table, int index)
{
    g_clob(index);
    UnlinkSlot(table, index);
    g_sink = index;
    g_t2 = (int)table;
}
extern "C" __declspec(dllexport) void HarnessEntry7(CRacer *racer, int index)
{
    g_entityTable.InitRacerSlot(racer, index);
}
// 0x110C49: a=EDX+0x70 -> EDI, b=EAX+0x70 -> ESI.
extern "C" __declspec(dllexport) void HarnessEntry8(CEntityTable *p, CEntityTable *q)
{
    if (CanSlotsInteract(&q->slots[0], &p->slots[0]))
        g_sink = 5;
}
extern "C" __declspec(dllexport) void HarnessEntry3(void *world, CSlotContact *pair)
{
    CarPropResponse(world, pair);
}
extern "C" __declspec(dllexport) void HarnessEntry5(CVehicleBank *t)
{
    ReleasePools(t);
}
extern "C" __declspec(dllexport) void HarnessEntry4(CVehicleBank *t)
{
    BuildNearLists(t);
}
// 0x110AF0: bank and dt pushed (caller 0x1AA85A: lea eax,[ebp+0x3C910]; push edx; push eax).
void __stdcall UpdateEntityPhysics(void *bank, float dt);
// h3c: not pinned. A pinned (address-taken) target has no aligned entry; the game's only caller is aligned, which keeps
// both arguments on the stack and gives the frame its pad dword (0x224).
extern "C" __declspec(dllexport) void HarnessEntry50(char *base, float dt)
{
    ALIGN_PROVIDER();
    UpdateEntityPhysics(base + 0x3C910, dt);
}
extern "C" __declspec(dllexport) void HarnessEntry2(CB3TrafficVehicle *drv)
{
    RemoveTrafficVehicle(&g_entityTable, drv);
}

// 0x10FCE0 caller 0x11319B (in the aligned 0x112E70): R=ECX, S=EDX, outA=EDI, outB=ESI, P/Q/tA/tB pushed.
#include "core/vec2.h"
CVec2 *volatile g_sdP, *volatile g_sdQ, *volatile g_sdR, *volatile g_sdS, *volatile g_sdA, *volatile g_sdB;
float *volatile g_sdTa, *volatile g_sdTb;
float g_sdOut;
extern "C" __declspec(dllexport) void HarnessEntry41()
{
    ALIGN_PROVIDER();
    g_sdOut = SegmentSegmentDistance(g_sdP, g_sdQ, g_sdTa, g_sdTb, g_sdR, g_sdS, g_sdA, g_sdB);
}

// 0x111750 callers (0x26ADB...): racer=EBX, mgr=ESI (g_carMgr), other and zero pushed.
void *volatile harness_escape_pairs[] = { g_crashActionDirector.marks, g_crashedTraffic, &g_raceState };
// 0x114910: this=ECX, six stack arguments, ret 0x18.
// (0x114910 is real now: src/vehicle/entitytable.cpp)
typedef void (CEntityTable::*PFN_114910)(CEntitySlot *, int, int, int, int, int);
PIN_METHOD(CEntityTable, CrashTrafficBody, PFN_114910);
extern "C" __declspec(dllexport) CSlotCar *HarnessEntry6(CRacer *racer, CRacer *other)
{
    return InduceTrafficVehicleCrash((CCarMgr *)&g_entityTable, other, racer, 0);   // 0x26ADB CB3OfflineSingleCrashLogic::OnV21 (zero 0)
}
// 0x111750 from CTrafficCar::UpdateSpeed (+0x2CE, b3_world_trafficmodels): racer=EBX, other pushed, zero 1.
extern "C" __declspec(dllexport) void HarnessEntry6b(CRacer *racer, CRacer **others, int n)
{
    for (int i = 0; i < n; i++)
        InduceTrafficVehicleCrash((CCarMgr *)&g_entityTable, others[i], racer, 1);
}

// 0x111850: table=ESI (single caller 0x1AA907: lea esi,[ebp+0x3C910]; call).
void RetireFinishedSlots(CVehicleBank *t);
char *volatile g_retireBase;
extern "C" __declspec(dllexport) void HarnessEntry12()
{
    RetireFinishedSlots((CVehicleBank *)(g_retireBase + 0x3c910));
}

// 0x10F8D0: a=ECX, b=EAX, six stack arguments (callers 0x112618, 0x113F78, 0x1211F4).
struct CImpactBody;
float __stdcall ContactImpulse2(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out);
CImpactBody *volatile g_impA, *volatile g_impB;
const CVec4 *volatile g_impP, *volatile g_impV, *volatile g_impN;
CVec4 *volatile g_impOut;
float g_impE;                               // 0x003EBE3C
float g_impResult;
extern "C" __declspec(dllexport) void HarnessEntry13()
{
    g_impResult = ContactImpulse2(g_impA, g_impB, g_impP, g_impP, g_impV, g_impN, g_impE, g_impOut);
}

// ---- p227_veh: callees and call site of 0x1135E0 (caller 0x111D86: push pair; push world) ----
extern int g_looseTrafficRestitution;                         // 0x004A1D9C
struct CHullPairBlock { char pad[0x210]; };
static CVec4 g_p227Out;
// 0x10ABC0 GenerateContacts: block in EAX, aligned frame, returns AL (alias GenerateContactsFor).
bool GenerateContactsFor(CHullPairBlock *block)
{
    ALIGN_NEED();
    g_s = (int)block;
    ((int *)block)[0x7C] = g_s;
    g_clob(1);
    return g_s != 0;
}
// 0x10A490 and 0x1066A0 CPlayerCar::VelocityAt: the real bodies (entitytable.bind.cpp).
// 0x106500 CCarEntity::ApplyImpulse: this=EAX, force=ECX, point on the stack, ret 4, aligned frame.
void CCarEntity::ApplyImpulse(const CVec4 &force, const CVec4 &point)
{
    CONV_STACK(point);
    ALIGN_NEED();
    g_s = (int)this;
    g_p227Out = force;
    g_clob(4);
    g_p227Out = point;
}
// h5v: no PIN_FUNC (a pinned target saves EDI / ESI at the entry; the game does it late: 0x1135E0 48 -> 11).
void __stdcall LooseObjectTrafficResponse(void *world, CSlotContact *pair);
extern "C" __declspec(dllexport) void HarnessEntry14(void *world, CSlotContact *pair)
{
    LooseObjectTrafficResponse(world, pair);
}

// ---- p236_veh: 0x111340 AddBodyPart (callers 0x1231F1, 0x125A7B, 0x125AFF: push b; push a; push car; push g_carMgr) ----
// 0x1069C0: part=EAX, car=ECX, obj=ESI (callee-saved, used after an opaque call), kind on the stack, ret 4.
// esc508 tried: an aligned local (ebx/esi/edi direct, 249) and an aligned PrepareCollidingBody stand-in called first with the
// game's stores (esi/edi + ret 8, 156); esc510: the real body (matched in src/vehicle/rigidbody.cpp) is in
// entitytable.bind.cpp.
struct CMgrStore { char pad[0xEA000]; };
CMgrStore g_mgrStore;
CCarView *volatile g_cmfOut;
extern "C" __declspec(dllexport) void HarnessEntry15(CCarView *car, int a, int b)
{
    g_cmfOut = AddBodyPart((CCarMgr *)&g_mgrStore, car, a, b);
}

// ---- p525_mix: 0x115130 DoCrashBreakerBlast (callers 0x10EC49, 0x120871: push b; push a; push car; push g_carMgr) ----
extern "C" __declspec(dllexport) void HarnessEntry525(CCarView *car, bool a, bool b)
{
    DoCrashBreakerBlast((CCarMgr *)&g_mgrStore, car, a, b);
}

// 0x114270: slot=EAX (callers 0x110A46 ..., 0x111659).
extern "C" __declspec(dllexport) void HarnessEntry16(CEntitySlot *s)
{
    UpdateSlotBounds(s);
}

// ---- callees of 0x114910 ----
void *volatile harness_escape_114910[] = { &g_trafficTimedSections, &g_trafficSystem, &g_crashActionDirector, &g_crashScore, &g_session };
struct CPoolCar;
// 0x120BA0 InitTrafficWreck is the real body now (src/vehicle/entitytable.cpp, p552); its callees:
// 0x120EC0 CopyCarDefinition (src=ECX, dst=EAX in the game): the real body (src/traffic/trafficwreck.cpp).
void CopyCarDefinition(const SCarDefinition *src, SCarDefinition *dst)
{
    SCarDefinition &r = *dst;
    const SCarDefinition *p = src;
    r.m.row[0] = p->m.row[0];
    r.m.row[1] = p->m.row[1];
    r.m.row[2] = p->m.row[2];
    r.m.row[3] = p->m.row[3];
    for (int i = 0; i < 6; i++)
        ((int *)&r.model)[i] = ((const int *)&p->model)[i];
    r.lights = p->lights;
    r.colour = p->colour;
    r.streamSection = p->streamSection;
    r.visible = p->visible;
    memcpy(r.light, p->light, sizeof(r.light));
}
// 0x122830: this=ESI, two stack arguments, ret 8, aligned frame.
bool CVehicle::BindModel(const void *a, const void *b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_clob(6);
    g_s += (int)this + (int)a;
    g_clob(7);
    g_s += (int)this + (int)b;
    return true;
}
// 0x134ED0 SetTrafficMassAndSuspension (car=EAX, params=ECX).
// The real body (src/audio/vehicleaudiomgr.cpp).
#include "audio/vehicleaudiomgr.h"
#include "physics/vehiclestats.h"
#include "vehicle/poolcar.h"
void SetTrafficMassAndSuspension(CPoolCar *car, const CVehicleStats *params)
{
    car->m_mass = params->m_springs.mass;
    car->m_travelFront = params->m_springs.frontSpringLength;
    car->m_stiffnessFront = params->m_springs.frontSpringForce;
    car->m_dampingFront = params->m_springs.frontSpringDamping;
    car->m_attachHeightFront = params->m_springs.frontAttachHeight;
    car->m_travelRear = params->m_springs.rearSpringLength;
    car->m_stiffnessRear = params->m_springs.rearSpringForce;
    car->m_dampingRear = params->m_springs.rearSpringDamping;
    car->m_attachHeightRear = params->m_springs.rearAttachHeight;

    for (int i = 0; i < car->m_numWheels; i++) {
        if (i < 2)
            car->m_wheels[i].m_restHeight = car->m_attachHeightFront;
        else
            car->m_wheels[i].m_restHeight = car->m_attachHeightRear;
    }
}
extern struct CVehicleStats g_vehicleStats[];  // 0x00479560
#define g_vehicleStatsBytes IN_OBJECT(g_vehicleStats, 0, char (*)[0xB0 * 40])  // 0x00479560 g_vehicleStats (0xB0-byte records)
void *volatile harness_escape_crash[] = { g_vehicleStatsBytes };
#define g_numCrashedTraffic IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
void *volatile harness_escape_flow[] = { &g_numCrashedTraffic };
// 0x10E580 (index=EAX, owner=ECX, table=ESI; ESI used twice after an opaque call).
void StartTrafficCrashing(CB3CrashActionDirector *table, CPoolCar *owner, int index)
{
    g_s *= index;
    ((CBodySlots *)owner)->StartCrashing(index, 0);    // owner is the virtual call's this (ECX); only table lives across calls
    ((int *)table)[0] = 1;
    g_clob(2);
    ((int *)table)[1] = 2;
}
// 0x17DA40 (state=EAX, car=EDI, obj and hit on the stack, ret 8).
// The real body (src/fx/crashcount.cpp) with its inlined CrashScoreFindCar.
void *volatile harness_escape_breaker[] = { g_trafficCrashValues };
void __stdcall CrashScoreAddTracked(CB3CrashScore *state, char *car, char *obj, bool hit)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == (int)car)
            return;
    }
    state->m_hit[state->m_numCars] = hit;
    state->m_cars[state->m_numCars] = (int)car;
    state->m_carValues[state->m_numCars] = g_trafficCrashValues[*(unsigned char *)(obj + 0x176)];
    state->m_numCars++;
}
// 0x1A06F0 (this on the stack, ret 4), 0x1A0600 (this=EAX), 0x1A75A0 (this=ECX), 0x1A3970 (this=ESI, car=EAX, restart on the stack).
// esc416: the real bodies (harness/world/trafficroute_real.h, plus a second call site) scored 131 -> 132 for
// 0x114910: our LeaveLane came out 0xC0 bytes with this=ESI (the game's is 0xEE, this=EAX), so the stand-ins stay.
// esc508: call-free memory-writing bodies with the game's clobber sets (LeaveLightQueues eax/ecx/edx, LeaveLane xmm0/eax/ecx/edx;
// xmmclobber MORE!): the game keeps -1.0f in XMM2 across both calls (0x114910 +0x272).
void CTrafficCar::LeaveLightQueues() { CONV_STACK_THIS(); *(int *)((char *)this + 0x38) = 0; CLOB_ECX(); CLOB_EDX(); }
bool CTrafficCar::LeaveLane() { *(int *)((char *)this + 0x10) = 0; CLOB_XMM0(); CLOB_ECX(); CLOB_EDX(); return true; }
void CB3TrafficVehicle::Remove() { g_s <<= (int)this; g_clob(4); }   // esc356: shift count pins this=ECX
void CB3TrafficSystem::ReleaseCar(CB3TrafficVehicle *car, bool restart)
{
    CONV_STACK(restart);
    g_s += (int)car;                // car only before the first call (EAX), this across both (ESI)
    g_clob(5);
    g_s += (int)this + restart;
    g_clob(6);
    g_s += (int)this;
}

// ---- p337: 0x110420 ResetEntityTable (table=EBX, caller 0x1AA54E: lea ebx,[ebp+0x3C910]) ----
// 0x122710 (car=ESI, caller-pop; returns a bool the caller ignores).
bool PrepareVehiclePhysics(CVehicle *car)
{
    g_clob(9);
    g_t2 += (int)car;
    g_clob(10);
    g_t3 += (int)car;
    return true;
}
#define g_numPropTypes IN_OBJECT(g_world, 0x128c86, unsigned char *)  // 0x00737686
#define g_propCounts IN_OBJECT(g_world, 0x128c88, unsigned char ***)  // 0x00737688
struct SPropRecord;
#define g_propLists IN_OBJECT(g_world, 0x128c8c, SPropRecord ****)  // 0x0073768C
#define g_propMatrices IN_OBJECT(g_world, 0x128c78, char **)  // 0x00737678
#define g_netPlayers IN_OBJECT(g_netSession, 0x8, int *(*)[8])  // 0x00572988
void *volatile harness_escape_110420[] = { &g_raceState, &g_firstPlayerCar, g_worldStreams, g_netPlayers, &g_streamIndex, &g_numPropTypes, &g_propCounts,&g_propLists, &g_propMatrices };
struct CVehicleBank;
bool ResetEntityTable(CVehicleBank *bank);
extern "C" __declspec(dllexport) void HarnessEntry20(CVehicleBank *bank)
{
    ResetEntityTable(bank);
}

// ---- p406_veh: 0x114F30 (caller 0x113C2A: eax = contact, push &outB; push &outA) ----
static CVec4 g_p406A, g_p406B;
extern "C" __declspec(dllexport) void HarnessEntry30(CSlotContact *c)
{
    c->RemoveSurfacePart(&g_p406A, &g_p406B);
}

// ---- p406_veh: 0x111CD0 (caller 0x110DF4: lea edi,[table+0xE6C90]; push table; mov eax,edi): entry and stand-ins in
// entitytable.p406.cpp (re-enabled esc44).
// 0x1A9xxx second CopyCarDefinition caller (InitTrafficWreck's site shape: src in ECX, dst in EAX).
extern "C" __declspec(dllexport) void HarnessEntryCopySnap(const SCarDefinition *src, SCarDefinition *dst)
{
    CopyCarDefinition(src, dst);
}
// Car-contact tuning globals read by RaceCarRaceCarResponse (non-const, zero-initialised: LTCG must not fold them).
extern float g_carCarRearMphRange;  extern float g_carCarRearMphBase;  extern float g_carCarPushScale;  extern float g_carCarLightFraction;  extern float g_carCarCrashMph;
extern float g_carCarSwipeMphLow;  extern float g_carCarSwipeMphBase;  extern float g_carCarSwipeMph;  extern float g_carCarSwipeAngle;  extern float g_carCarRestitution;
float g_carCarSwipeSpeedGap;  extern float g_carTrafficLift;  extern float g_carTrafficImpulseCap;  extern float g_carTrafficDepthScale;  extern float g_carCarSwipeMphRange;
unsigned int g_carCarSwipeGuard;
