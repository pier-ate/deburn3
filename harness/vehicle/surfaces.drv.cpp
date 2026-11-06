// Harness driver for src/vehicle/surfaces.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20" /FORCE:UNRESOLVED
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "game/racers.h"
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

bool g_collideTable[7][7];                  // 0x0039AE50 (.rdata in the game)
int g_collideKind[7][7];                    // 0x0039AE88 (.rdata in the game)
CEntityTable g_entityTable;                      // 0x0064B310
CRaceState g_raceState;                     // 0x0073A184
CSnapSession *g_session;                    // 0x004D5370
CDebugShape *volatile g_shapeOut;
volatile int g_sink;
static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;
#include "common/leafclob.h"

// 0x114270: slot=EAX (kept).
// (real now: src/vehicle/surfaces.cpp)
// 0x40AE0 NormaliseLook and 0x11F890 (this=EDI, aligned frame, ret 8) stand-ins for 0x111230.
static CMatrix *volatile g_nlSink;
#include "render/normaliselook_real.h"     // esc186: the real leaf body (was ASM_OPAQUE + g_clob)
bool CVehicle::Func_11F890(int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    int t = g_s;
    g_clob(0);
    ((int *)this)[0] = t;
    ((int *)this)[1] = t + 1;
    g_s = a + b + t;
    return t != 0;
}
// 0x111AC0 (LinkSlot) is real now (src/vehicle/surfaces.cpp).

CB3TrafficVehicle g_trafficDrivers[4];
bool g_fe_5A3759;
static volatile int g_t2, g_t3, g_t4, g_t5;
// 0x1084E0 (a=EAX, c=ECX, b=EDX, three stack args): not decompiled.
static void __fastcall FSink84E0(int x, int y) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_s += x ^ y; }
static void (__fastcall *volatile g_fsink84E0)(int, int) = FSink84E0;
bool Func_1084E0(const CMatrix *a, const void *b, int c, const void *s1, CVec4 *pt, CVec4 *dir)
{
    CONV_STACK(s1);
    CONV_STACK(pt);
    CONV_STACK(dir);
    // This gives a=EAX, b=EDX, c=ESI (HandleCrashedPair 1174). Tried, worse (1251): integer reads of b, a, c
    // before the first call (a=ECX, b=EDX, c=ESI); SSE reads in that order, with or without ALIGN_NEED
    // (a=EAX, c=ECX, b=ESI).
    // (SSE reads in the order c, a, b also gave a=EAX, c=ECX, b=ESI: the read order doesn't move b.)
    // c only as a shift count before any call (CL: c=ECX), b forwarded as the fastcall sink's second
    // argument (EDX), a used first (EAX).
    g_s = ((int)a << c) ^ (int)b;
    g_fsink84E0(0, (int)b);
    g_s += (int)s1;
    g_clob((int)pt + (int)dir);
    return g_s != 0;
}
// 0x197A20: progress=EDI (score.cpp). Shaped like the real body: the boost bar's Add (0x17A530, this=ESI, amount
// on the stack, ret 4) takes ESI, so progress, kept across Add and the mode's virtual call, gets EDI.
float g_takedownBoostH;                      // 0x003F7420 (score tuning)
int g_takedownPointMulH;                    // 0x003F7430 (score tuning)
void *volatile harness_escape_takedown[] = { &g_takedownBoostH, &g_takedownPointMulH };
void CBoostBar::Add(float amount)
{
    CONV_STACK(amount);
    g_t2 = (int)amount;
    g_clob(0);
    g_t3 = (int)this;
    g_t4 = (int)this + 4;
}
// The real body's statements (score.cpp), the mode's ScoreFlags virtual call as g_clob.
void ScoreTakedownEvent(CRaceProgress *p)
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
// 0x11A020 (this=EAX, model=EDI, vec=EBX, cue on the stack, ret 4; aligned frame): not decompiled.
int g_crashCueCount;                        // 0x00737680
unsigned g_crashCues[16];                   // 0x00737690
static CVec4 *volatile g_v4Sink;
// CCrashObj::Init 0x11A020: the real body (with its callees) in surfaces.crashobj.cpp.
void CCrashObj::v0() {}
void CCrashObj::Release() { g_clob(9); }
// 0x113960: the real body (src/vehicle/surfaces.cpp, p567; was an aligned-frame stand-in).
PIN_FUNC(HandleCrashedPair);
PIN_FUNC(Func_113960);
static void __fastcall FSink(int a, int b) { g_s = a + b; }
static void (__fastcall *volatile g_fsink)(int, int) = FSink;
// 0x111BD0: table=EDX, index=EDI (callee-saved, used after an opaque call). The real body in src/ is #if 0
// (NONMATCHING register roles), so this stand-in stays.
void UnlinkSlot(CEntityTable *table, int index)
{
    g_fsink(0, (int)table);
    int keep = g_s;
    g_clob(0);
    g_sink = index;
    g_t2 = index;
    g_t3 = keep;
    g_t4 = keep;
    g_t5 = keep;
    g_s += index;
}

int __cdecl CompareFloatsDescending(const float *a, const float *b);
PIN_FUNC(CompareFloatsDescending);

CBreakerState g_breakerState;               // 0x00739C60
// 0x17DAB0: player=EBX, car=EDI, state=ESI (callee-saved, used after an opaque call).
void BreakerHit(char *player, char *car, CBreakerState *state)
{
    g_clob(0);
    g_s += *player + *car + *(char *)state;
    g_s += player[1] + car[1] + ((char *)state)[1];
}
// 0x125AC0: this=EDI.
void CCarView::Func_125AC0()
{
    if (m_212) {
        m_212 = 1;
        for (int i = 0; i < m_190; i++) {
            g_clob(i);
            g_s += m_1353;
        }
    }
}

// 0x10A440 (m=EAX, car=EDX): same stand-in as vehicle_001.standins.cpp.
static CMatrix g_matCopy;
static void __fastcall FSinkMat(int a, int b) { g_s += a ^ b; }
static void (__fastcall *volatile g_fsinkMat)(int, int) = FSinkMat;
void SetCarMatrix(CVtCar *car, const CMatrix *m)
{
    // esc124: car=EDX needs car dead after the sink (a use after g_clob gave ESI: 0x114D10)
    g_s = (int)m;
    g_fsinkMat(0, (int)car);
    g_clob(0);
}
// ---- 0x110280 callees (stand-ins) ----
CVehicleTuning g_vehicleTuning[6];          // 0x00478A50
int g_cullTotals[2][6];                     // 0x00479530
int g_netStampLead8 = -1;                   // 0x003EBDC0
bool g_netClockFlag;                        // 0x004A1D8C
// 0x117730 (this=EAX), 0x122500 (car=ESI), 0x119F40 (slot=ESI), 0x1068A0 (slot=ESI).
void CVehicle::ResetNetState() { m_224 = -1.0f; g_clob(5); }
void Func_122500(CVehicle *car)
{
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    g_s += (int)car;
}
struct CRumbleSlot;
struct CRumbleSlotB;
void ResetRumbleSlot(CRumbleSlot *s)
{
    g_clob(7);
    g_t2 += (int)s;
    g_clob(8);
    g_t3 += (int)s;
}
void Func_1068A0(CRumbleSlotB *s)
{
    g_clob(3);
    g_t4 += (int)s;
    g_clob(4);
    g_t5 += (int)s;
}
void CVehicleTuning::SetDefaults() { m_gearReverse = 0.0f; m_gearNeutral = 0.0f; }
struct CVehicleBank;
void __stdcall Func_110280(CVehicleBank *bank);
extern "C" __declspec(dllexport) void HarnessEntry10(CVehicleBank *bank)
{
    Func_110280(bank);                      // 0x1A9DCC: lea eax,[ebx+0x3C910]; push eax
}
void __stdcall Func_114D10(CEntityTable *mgr, int index);
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CEntitySlot *s, CEntitySlot *t, CCrashCar *car, CCarView *cv, CCarDamageView *dmg, char *player, bool hit)
{
    cv->Func_112170(hit, dmg, player);
    if (s->IsPlainCar())
        g_sink = 1;
    if (s->IsCar())
        g_sink = 2;
    if (t->IsCar())
        g_sink = 3;
    g_shapeOut = s->GetShape();
    if (s->CanCollide(t->obj ? t : s))
        g_sink = 4;
    g_sink = CollideKind(t, s);
    g_entityTable.AddCrashedCar(car);
}

// 0x1A39B0: mgr=EAX, car=EBX (kept direct: no aligned locals here).
extern "C" __declspec(dllexport) void HarnessEntry9(CEntityTable *mgr, int index)
{
    Func_114D10(mgr, index);                // 0x106189 / 0x10D40E: mgr=g_carMgr, racer index
}
// 0x111BD0 as RetireFinishedSlots calls it (+0x1BD: table in EDX, index in EDI, kept after the call).
void func_00111BD0(CEntityTable *table, int index);
extern "C" __declspec(dllexport) void HarnessEntry71(CEntityTable *table, int index)
{
    g_clob(index);
    func_00111BD0(table, index);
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
    HandleCrashedPair(world, pair);
}
extern "C" __declspec(dllexport) void HarnessEntry5(CPoolTableView *t)
{
    ReleasePools(t);
}
extern "C" __declspec(dllexport) void HarnessEntry4(CProximityTable *t)
{
    BuildNearLists(t);
}
// 0x110AF0: bank and dt pushed (caller 0x1AA85A: lea eax,[ebp+0x3C910]; push edx; push eax).
void __stdcall EntityBankUpdate_110AF0(void *bank, float dt);
PIN_FUNC(EntityBankUpdate_110AF0);          // stack convention (ret 8) in the original
extern "C" __declspec(dllexport) void HarnessEntry50(char *base, float dt)
{
    EntityBankUpdate_110AF0(base + 0x3C910, dt);
}
extern "C" __declspec(dllexport) void HarnessEntry2(CB3TrafficVehicle *drv)
{
    RestartDriver(&g_entityTable, drv);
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
CSlotPair g_slotPairs[8];                   // 0x0064AF64
CFlowCar     *g_flowCars[8];                // 0x00731E90
void *volatile harness_escape_pairs[] = { g_slotPairs, g_flowCars, &g_raceState };
// 0x114910: this=ECX, six stack arguments, ret 0x18.
// (0x114910 is real now: src/vehicle/surfaces.cpp)
typedef void (CEntityTable::*PFN_114910)(CEntitySlot *, int, int, int, int, int);
PIN_METHOD(CEntityTable, Func_114910, PFN_114910);
extern "C" __declspec(dllexport) CSlotCar *HarnessEntry6(CRacer *racer, CRacer *other)
{
    return Func_111750(racer, (CCarMgr *)&g_entityTable, other, 0);   // 0x26ADB C_vt_003A9170::OnV21 (zero 0)
}
// 0x111750 from CTrafficCar::UpdateSpeed (+0x2CE, b3_world_trafficmodels): racer=EBX, other pushed, zero 1.
extern "C" __declspec(dllexport) void HarnessEntry6b(CRacer *racer, CRacer **others, int n)
{
    for (int i = 0; i < n; i++)
        Func_111750(racer, (CCarMgr *)&g_entityTable, others[i], 1);
}

// 0x111850: table=ESI (single caller 0x1AA907: lea esi,[ebp+0x3C910]; call).
struct CRetireView;
void RetireFinishedSlots(CRetireView *t);
char *volatile g_retireBase;
extern "C" __declspec(dllexport) void HarnessEntry12()
{
    RetireFinishedSlots((CRetireView *)(g_retireBase + 0x3c910));
}

// 0x10F8D0: a=ECX, b=EAX, six stack arguments (callers 0x112618, 0x113F78, 0x1211F4).
struct CImpactBody;
float __stdcall Func_10F8D0(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out);
CImpactBody *volatile g_impA, *volatile g_impB;
const CVec4 *volatile g_impP, *volatile g_impV, *volatile g_impN;
CVec4 *volatile g_impOut;
float g_impE;                               // 0x003EBE3C
float g_impResult;
extern "C" __declspec(dllexport) void HarnessEntry13()
{
    g_impResult = Func_10F8D0(g_impA, g_impB, g_impP, g_impP, g_impV, g_impN, g_impE, g_impOut);
}

// ---- p227_veh: callees and call site of 0x1135E0 (caller 0x111D86: push pair; push world) ----
int g_netClockTick;                         // 0x004A1D9C
struct CHitCar;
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
// 0x10A490: carB=EDI, carA=ESI (both used after opaque calls), five stack arguments, ret 0x14, aligned frame.
float __stdcall Func_10A490(CHitCar *carB, CHitCar *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    CONV_STACK(point);
    CONV_STACK(vel);
    CONV_STACK(normal);
    CONV_STACK(stamp);
    CONV_STACK(force);
    ALIGN_NEED();
    g_clob(1);
    g_s += (int)carA + (int)carB;
    g_p227Out = *vel;
    g_clob(2);
    g_s += (int)carA + (int)carB + (int)point + (int)normal + stamp;
    *force = g_p227Out;
    return (float)g_s;
}
// 0x106500 CCarEntity::ApplyForce: this=EAX, force=ECX, point on the stack, ret 4, aligned frame.
void CCarEntity::ApplyForce(const CVec4 &force, const CVec4 &point)
{
    CONV_STACK(point);
    ALIGN_NEED();
    g_s = (int)this;
    g_p227Out = force;
    g_clob(4);
    g_p227Out = point;
}
// 0x1066A0 CPlayerCar::VelocityAt: this=ECX, slot=EAX, p on the stack, ret 4; realigns the stack.
static CVec4 g_p227Vel;
CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CONV_STACK(p);
    CVec4 out;
    out.v = _mm_add_ps(_mm_mul_ps(p->v, g_p227Vel.v), *(const __m128 *)((const char *)this + 0xB0));
    // esc418 tried CLOB_XMM3 alone (game set XMM0-4): 0x113960 313 -> 294 but 0x1121F0 1632 -> 1652, as esc346's XMM3+4
    return out;
}
void __stdcall HandleCarContact(void *world, CSlotContact *pair);
PIN_FUNC(HandleCarContact);
extern "C" __declspec(dllexport) void HarnessEntry14(void *world, CSlotContact *pair)
{
    HandleCarContact(world, pair);
}

// ---- p236_veh: 0x111340 CarMgrFind (callers 0x1231F1, 0x125A7B, 0x125AFF: push b; push a; push car; push g_carMgr) ----
struct CMgrObj;
// 0x1069C0: part=EAX, car=ECX, obj=ESI (callee-saved, used after an opaque call), kind on the stack, ret 4.
// esc508 tried: an aligned local (ebx/esi/edi direct, 249) and an aligned Func_109270 stand-in called first with the
// game's stores (esi/edi + ret 8, 156); the real body MATCHes in src/vehicle/C_vt_003B1108.cpp (next: use it here).
bool __stdcall BindMgrObj(CCarObject *car, int part, char kind, CMgrObj *obj)
{
    CONV_STACK(kind);
    g_s = part + (int)car;
    g_clob(0);                        // esc356 tried: `int ck = car + kind` before this call: still car=EDI, 0x111340 144 neutral
    g_t2 = (int)obj;
    g_t3 = ((int *)obj)[0x2B0 / 4];
    ((int *)obj)[0x2B0 / 4] = (int)car + kind;
    return true;
}
struct CMgrStore { char pad[0xEA000]; };
CMgrStore g_mgrStore;
CCarView *volatile g_cmfOut;
extern "C" __declspec(dllexport) void HarnessEntry15(CCarView *car, int a, int b)
{
    g_cmfOut = CarMgrFind((CCarMgr *)&g_mgrStore, car, a, b);
}

// ---- p525_mix: 0x115130 CarMgrCall (callers 0x10EC49, 0x120871: push b; push a; push car; push g_carMgr) ----
extern "C" __declspec(dllexport) void HarnessEntry525(CCarView *car, bool a, bool b)
{
    CarMgrCall((CCarMgr *)&g_mgrStore, car, a, b);
}

// 0x114270: slot=EAX (callers 0x110A46 ..., 0x111659).
extern "C" __declspec(dllexport) void HarnessEntry16(CEntitySlot *s)
{
    InitCrashSlot(s);
}

// ---- callees of 0x114910 ----
unsigned char g_trafficFrozen;              // 0x00649B97
CB3TrafficSystem g_trafficSystem;               // 0x006137E0
char g_64ACE8[0x100];                       // 0x0064ACE8
void *volatile harness_escape_114910[] = { &g_trafficFrozen, &g_trafficSystem, g_64ACE8, &g_breakerState, &g_session };
struct CPoolCar;
// 0x120BA0 InitCrashRecord is the real body now (src/vehicle/surfaces.cpp, p552); its callees:
// 0x120EC0 CopySnapshot (src=ECX, dst=EAX in the game): the real body (src/traffic/traffic_001.cpp).
void CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst)
{
    CCarSnapshot &r = *dst;
    const CCarSnapshot *p = src;
    r.m_vec[0] = p->m_vec[0];
    r.m_vec[1] = p->m_vec[1];
    r.m_vec[2] = p->m_vec[2];
    r.m_vec[3] = p->m_vec[3];
    for (int i = 0; i < 6; i++)
        r.m_40[i] = p->m_40[i];
    r.m_58 = p->m_58;
    r.m_59 = p->m_59;
    r.m_5A = p->m_5A;
    r.m_5B = p->m_5B;
    memcpy(r.m_5C, p->m_5C, sizeof(r.m_5C));
}
// 0x109BB0: this=EAX.
void CVehicle::Func_109BB0() { g_s = (int)this; g_clob(5); }
// 0x122830: this=ESI, two stack arguments, ret 8, aligned frame.
bool CVehicle::Func_122830(const void *a, const void *b)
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
// 0x134ED0 SetTrafficAudioParams (car=EAX, params=ECX).
// The real body (src/audio/vehicleaudiomgr.cpp).
#include "audio/vehicleaudiomgr.h"
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params)
{
    car->m_model = params->m_model;
    car->m_front[3] = params->m_front[3];
    car->m_front[2] = params->m_front[1];
    car->m_front[1] = params->m_front[2];
    car->m_front[0] = params->m_front[0];
    car->m_rear[3] = params->m_rear[2];
    car->m_rear[2] = params->m_rear[0];
    car->m_rear[1] = params->m_rear[1];
    car->m_rear[0] = params->m_rear[3];

    for (int i = 0; i < car->m_numWheels; i++) {
        if (i < 2)
            car->m_wheels[i].m_param = car->m_front[0];
        else
            car->m_wheels[i].m_param = car->m_rear[0];
    }
}
char g_vehicleStatsBytes[0xB0 * 40];    // 0x00479560 g_vehicleStats (0xB0-byte records)
void *volatile harness_escape_crash[] = { g_vehicleStatsBytes };
int g_numFlowCars;                          // 0x00731F9C
void *volatile harness_escape_flow[] = { &g_numFlowCars };
// 0x10E580 (index=EAX, owner=ECX, table=ESI; ESI used twice after an opaque call).
void Func_10E580(int index, ICrashSlotOwner *owner, CRecordTable *table)
{
    g_s *= index;
    owner->ResetSlot(index, 0);     // owner is the virtual call's this (ECX); only table lives across calls
    ((int *)table)[0] = 1;
    g_clob(2);
    ((int *)table)[1] = 2;
}
// 0x17DA40 (state=EAX, car=EDI, obj and hit on the stack, ret 8).
// The real body (src/fx/C_vt_003B122C.cpp) with its inlined BreakerFindCar.
int g_breakerIdBase[0x100];                 // 0x00647C00
void *volatile harness_escape_breaker[] = { g_breakerIdBase };
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == (int)car)
            return;
    }
    state->m_hit[state->m_numCars] = hit;
    state->m_cars[state->m_numCars] = (int)car;
    state->m_ids[state->m_numCars] = g_breakerIdBase[*(unsigned char *)(obj + 0x176)];
    state->m_numCars++;
}
// 0x1A06F0 (this on the stack, ret 4), 0x1A0600 (this=EAX), 0x1A75A0 (this=ECX), 0x1A3970 (this=ESI, car=EAX, restart on the stack).
// esc416: the real bodies (harness/world/trafficroute_real.h, plus a second call site) scored 131 -> 132 for
// 0x114910: our Clear came out 0xC0 bytes with this=ESI (the game's is 0xEE, this=EAX), so the stand-ins stay.
// esc508: call-free memory-writing bodies with the game's clobber sets (Unlink eax/ecx/edx, Clear xmm0/eax/ecx/edx;
// xmmclobber MORE!): the game keeps -1.0f in XMM2 across both calls (0x114910 +0x272).
void CTrafficCar::Unlink() { CONV_STACK_THIS(); *(int *)((char *)this + 0x38) = 0; CLOB_ECX(); CLOB_EDX(); }
bool CTrafficRoute::Clear() { *(int *)((char *)this + 0x10) = 0; CLOB_XMM0(); CLOB_ECX(); CLOB_EDX(); return true; }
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
bool Func_122710(CVehicle *car)
{
    g_clob(9);
    g_t2 += (int)car;
    g_clob(10);
    g_t3 += (int)car;
    return true;
}
unsigned char g_cueRows;
unsigned char **g_cueCounts;
struct SCueRec;
SCueRec ***g_cueRecs;
char *g_cueMatrices;
CLocalSlot g_localSlotA;
int g_localCountA;
CWorldStream g_worldStreams[2];
SStreamIndex *g_streamIndex;
int *g_netPlayers[8];
void *volatile harness_escape_110420[] = { &g_raceState, &g_localSlotA, g_worldStreams, g_netPlayers, &g_cueRows, &g_cueCounts, &g_cueRecs, &g_cueMatrices };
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
    c->Func_114F30(&g_p406A, &g_p406B);
}

// ---- p406_veh: 0x111CD0 (caller 0x110DF4: lea edi,[table+0xE6C90]; push table; mov eax,edi): entry and stand-ins in
// surfaces.p406.cpp (re-enabled esc44).
// 0x1A9xxx second CopySnapshot caller (InitCrashRecord's site shape: src in ECX, dst in EAX).
extern "C" __declspec(dllexport) void HarnessEntryCopySnap(const CCarSnapshot *src, CCarSnapshot *dst)
{
    CopySnapshot(src, dst);
}
// Car-contact tuning globals read by Func_1121F0 (non-const, zero-initialised: LTCG must not fold them).
float g_carCarCrashMph, g_carCarLightFraction, g_carCarPushScale, g_carCarRearMphBase, g_carCarRearMphRange;
float g_carCarRestitution, g_carCarSwipeAngle, g_carCarSwipeMph, g_carCarSwipeMphBase, g_carCarSwipeMphLow;
float g_carCarSwipeMphRange, g_carCarSwipeSpeedGap, g_carTrafficDepthScale, g_carTrafficImpulseCap, g_carTrafficLift;
unsigned int g_carCarSwipeGuard;
