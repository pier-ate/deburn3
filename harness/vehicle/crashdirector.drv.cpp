// Harness driver for src/vehicle/crashdirector.cpp. Call sites shaped like the originals.
#include "core/inobject.h"
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/crashdirector.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
#include "vehicle/entitytable.h"
#include "net/netsession_min.h"
#include "gamemodes/offlinemodes.h"
#include "audio/sound3d.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "vehicle/snapshotbuffer.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#define g_carMgr g_carMgr_carview
#include "traffic/carview.h"
#undef g_carMgr

#define g_carMgr IN_OBJECT(g_world, 0x3c910, CEntityTable *)  // 0x0064B310
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];      // g_netSession (0x572980): CLobbyClient is polymorphic
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
static int g_s;
void __stdcall ClearCrashingBodies(CEntityTable *table, int index)
{
    CONV_STACK(table); CONV_STACK(index);
    g_s += (int)table + index;
}
float g_breakerRandScale;               // 0x0054F46C
CB3Game g_game;
static void (*volatile g_fp)();
static int g_sink, g_sink2;
// 0x10DD20 (this=EBX, crashInfo=EAX, slot=ECX, table and contactPair on the stack, ret 8): esc685, the real body in
// src/vehicle/crashdirector.cpp has the game's convention (its callees' stand-ins: crashdirector.esc685.cpp); the
// esc15-recipe stand-in that was here is gone. The caller chain must not hold a CVec4 (a 16-class caller
// re-homes EBX parameters on the stack: e43_ebxaligned.cpp).
int g_zeroA, g_zeroB;
CSlotCar *volatile g_car;
CPartVec3 *volatile g_target;
CVehicle *volatile g_vehicle;
static CVec4 g_vecOut;
static CCrashState g_stateOut;
// esc339: re-escaped g_breakerRandScale (esc305 had un-escaped it as DIRECT-RW; escaped, harness --score all 0x10CD10 310 -> 309, nothing worse)
void *volatile harness_escape[] = { &g_vecOut, &g_stateOut, g_netSessionStorage, &g_carMgr, &g_game, g_onlineCoOpCrash, &g_session, &g_worldTime, &g_numCrashedTraffic, &g_breakerRandScale };

// The CVec4 temporaries live in their own helper so HarnessEntry stays unaligned (R7d / e43).
static __declspec(noinline) void VecCalls(CCrashProp *p, CB3CrashActionDirector *recs, int idx)
{
    CVec4 v = p->GetDirection();
    g_vecOut = v;
    p->m_state.CopyTo(&g_stateOut);
}

static __declspec(noinline) void BoxCall(CB3CrashActionDirector *recs)
{
    CVec4 pt = g_vecOut;
    FindBoxSide(&pt, (const CVec4 *)recs, &g_zeroB, &g_zeroA);
}

extern "C" __declspec(dllexport) void HarnessEntry(CCrashProp *p, CB3CrashActionDirector *recs, int idx, unsigned char b, CPoolCar *owner, CB3CrashActionDirector *tbl)
{
    BoxCall(recs);
    StartTrafficCrashing(tbl, owner, idx);
    VecCalls(p, recs, idx);
    StartCrashOfRaceCar(recs, g_car, idx, (const CSlotContact *)g_zeroB, (const CRaceResult *)g_zeroA);
    g_netSession.SendExplodedTraffic(b);
    StopRaceCarCrashing(idx, recs);
    IgniteVehicle(g_target, g_vehicle);
    HandleCrashingVehicleWorldCollision((CB3CrashActionDirector *)&g_netSessionStorage[0], g_vehicle);
}

// 0x10EC10: vel=EAX, car=EBX; callers 0x10EB18 / 0x101790.
#include "core/vec4init.h"
static volatile float s_kPartAxisY[4]; extern const CVec4F kPartAxisY(s_kPartAxisY[0], s_kPartAxisY[1], s_kPartAxisY[2], s_kPartAxisY[3]);  // 0x0040ADF0
CVec4 *volatile g_velArg;
float g_limitArg;
extern "C" __declspec(dllexport) void HarnessEntry2(CPoolCar *car, int u, bool noNet)
{
    car->ExplodeVehicle(g_velArg, u, g_limitArg, noNet);
}

// 0x10C3B0: a=EAX, b=ECX, axis on the stack; callers hold aligned frames.
static CVec4 g_angA, g_angB, g_angAxis;
static float g_angOut;
static __declspec(noinline) void AngleCall()
{
    g_angOut = SignedAngleAbout(&g_angA, &g_angB, &g_angAxis);
}
extern "C" __declspec(dllexport) void HarnessEntry3()
{
    AngleCall();
}

// 0x10DAC0: flags=ECX, pts=EDX, obj/car/m on the stack; its caller 0x10DD20 holds an aligned frame.
static CB3CrashActionDirector *volatile g_modeObj;
static CCarView *volatile g_carView;
static CMatrix *volatile g_modeMat;
static const CVec4 *volatile g_modePts;
static __declspec(noinline) void ModeCall()
{
    CVec4 aligned = g_angA;
    g_modePts = &aligned;
    if (DebugCrashEffect(g_zeroA, g_modePts, g_modeObj, g_carView, g_modeMat))
        g_sink = 1;
}
extern "C" __declspec(dllexport) void HarnessEntry4()
{
    ModeCall();
}

// ---- p301_vehi: 0x10CD10 (caller 0x10D1C0: eax=index, push dt, push table, push edi) ----
float g_dt10CD10;
int g_idx10CD10;
extern "C" __declspec(dllexport) void HarnessEntry5(CB3CrashActionDirector *tbl)
{
    UpdateCrashingRaceCar(g_idx10CD10, tbl, 0, g_dt10CD10);
}

// ---- p313_vehi: 0x10D490 (caller 0x10D1C0: eax=car, edi=mark, push dt, push rng) and 0x10E690 (caller 0x111CD0: esi=g_crashActionDirector) ----
extern float g_flowTune[];     // 0x0041A4B0
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[64])  // 0x00647B70
void *volatile harness_escape_p313[] = { g_trafficCarIds };
static CPoolCar *volatile g_flowCar;
static SCrashedTrafficMark *volatile g_flowMark;
static CRandom *volatile g_flowRng;
static volatile float g_flowDt;
extern "C" __declspec(dllexport) void HarnessEntry6()
{
    UpdateCrashingTraffic(g_flowCar, g_flowMark, g_flowRng, g_flowDt);
}
static CSlotContact *volatile g_crashHit;
extern "C" __declspec(dllexport) void HarnessEntry7()
{
    HandleCrashingVehicleVehicleCollision((CRandom *)g_netSessionStorage, g_crashHit);
}

// ---- p349_vehi: 0x10C5F0 (caller 0x1AA33C: push &world->m_3c2e8, test al) ----
#include "core/valuedb.h"
extern CValueDB *g_valueDB;             // 0x004A1E94 (defined in crashdirector.vdbptr.nogl.cpp)
const char *g_cadCfgPath;            // 0x003EBDC8 (vehicle/entitytable.cpp)
// 0x1AEEB0 ValueDBMakeKey: name=EAX, group and cfg on the stack, caller pops.
unsigned ValueDBMakeKey(const char *name, const char *group, const char *cfg)
{
    CONV_STACK(group);
    CONV_STACK(cfg);
    g_sink = (int)name;
    g_fp();
    g_sink = (int)group + (int)cfg;
    return g_sink;
}
// g_valueDB not escaped (esc644): the game never takes its address; the escape had covered a per-call tag[16].
void *volatile harness_escape_p349[] = { &g_cadCfgPath };
static CB3CrashActionDirector *volatile g_crashTable;
extern "C" __declspec(dllexport) void HarnessEntry8()
{
    if (PrepareCrashDirector(g_crashTable))
        g_sink = 1;
}

// ---- p404_phys: 0x10C550/0x10C570/0x10C590 (callers test al) ----
#include "physics/carphyscallees.h"
static unsigned char *volatile g_crashBytes;
extern "C" __declspec(dllexport) void HarnessEntry9()
{
    if (CrashKindIsLow(g_crashBytes))
        g_sink = 1;
    if (HitSideOfHeavy((const SCrashRecord *)g_crashBytes))
        g_sink = 2;
    if (BothHitAtCorners((const SCrashRecord *)g_crashBytes))
        g_sink = 3;
}

// ---- p409_vehi: 0x10D1C0 (caller 0x110ECB: push dt, push g_crashActionDirector) ----
static volatile float g_dt10D1C0;
extern "C" __declspec(dllexport) void HarnessEntry10(CB3CrashActionDirector *tbl)
{
    UpdateCrashDirector(tbl, g_dt10D1C0);
}
