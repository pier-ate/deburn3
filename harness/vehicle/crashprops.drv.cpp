// Harness driver for src/vehicle/crashprops.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/crashprops.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
#include "vehicle/entitytable.h"
#include "net/netsession_min.h"
#include "gamemodes/modes007.h"
#include "audio/sound3d.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "vehicle/netsnapshot.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#define g_carMgr g_carMgr_carview
#include "traffic/carview.h"
#undef g_carMgr

CEntityTable g_carMgr;                  // 0x0064B310
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];      // g_netSession (0x572980): CLobbyClient is polymorphic
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
static int g_s;
void __stdcall Func_114D10(CEntityTable *table, int index)
{
    CONV_STACK(table); CONV_STACK(index);
    g_s += (int)table + index;
}
int g_numFlowCars;                      // 0x00731F9C
float g_breakerRandScale;               // 0x0054F46C
CB3Game g_game;
char g_modeA[0x74];
CSnapSession *g_session;                // 0x004D5370
static void (*volatile g_fp)();
static int g_sink, g_sink2;
// 0x10DD20 (this=EBX, zeroA=EAX, slot=ECX, table and zeroB on the stack, ret 8).
// esc15 recipe: zeroA/slot used first (declaration order -> EAX, ECX); `this` used twice after a call and
// never inside the loop, whose two locals take ESI/EDI, so `this` gets EBX directly. The caller chain must not
// hold a CVec4 (a 16-class caller re-homes EBX parameters on the stack: e43_ebxaligned.cpp).
static int g_rdArr[8];
static volatile int g_rdN;
#ifndef B3_FINAL_DRAFTS
void CSlotCar::Func_10DD20(int zeroA, int slot, void *table, int zeroB)
{
    CONV_STACK(table); CONV_STACK(zeroB);
    g_sink = zeroA;
    g_sink2 = slot;
    g_fp();
    g_sink = *(int *)this;
    int *p = g_rdArr;
    for (int n = g_rdN; n; n--, p++) { g_fp(); *p = n; }
    g_sink = ((int *)this)[1] + zeroB;
    g_sink2 = ((int *)this)[2] + (int)table;
}
#endif
int g_zeroA, g_zeroB;
CSlotCar *volatile g_car;
float g_worldTime;                      // 0x0060EA20
CPartVec3 *volatile g_target;
CVehicle *volatile g_vehicle;
static CVec4 g_vecOut;
static CCrashState g_stateOut;
// esc339: re-escaped g_breakerRandScale (esc305 had un-escaped it as DIRECT-RW; escaped, harness --score all 0x10CD10 310 -> 309, nothing worse)
void *volatile harness_escape[] = { &g_vecOut, &g_stateOut, g_netSessionStorage, &g_carMgr, &g_game, g_modeA, &g_session, &g_worldTime, &g_numFlowCars, &g_breakerRandScale };

// The CVec4 temporaries live in their own helper so HarnessEntry stays unaligned (R7d / e43).
static __declspec(noinline) void VecCalls(CCrashProp *p, CCrashRecords *recs, int idx)
{
    CVec4 v = p->GetVec();
    g_vecOut = v;
    p->m_state.CopyTo(&g_stateOut);
}

static __declspec(noinline) void BoxCall(CCrashRecords *recs)
{
    CVec4 pt = g_vecOut;
    Func_10D9E0((const CVec4 *)recs, &g_zeroA, &g_zeroB, &pt);
}

extern "C" __declspec(dllexport) void HarnessEntry(CCrashProp *p, CCrashRecords *recs, int idx, unsigned char b, ICrashSlotOwner *owner, CRecordTable *tbl)
{
    BoxCall(recs);
    Func_10E580(idx, owner, tbl);
    VecCalls(p, recs, idx);
    Func_10DCA0(recs, g_car, idx, g_zeroB, g_zeroA);
    g_netSession.Func_10C5B0(b);
    ClearRecordSpeed(idx, recs);
    SetPartTarget(g_target, g_vehicle);
    Func_10ED30((CRecordTable *)&g_netSessionStorage[0], g_vehicle);
}

// 0x10EC10: vel=EAX, car=EBX; callers 0x10EB18 / 0x101790.
bool g_fe_5A3759;                       // 0x005A3759
CVec4 g_40ADF0;                         // 0x0040ADF0
CPartVec3 *volatile g_velArg;
float g_limitArg;
extern "C" __declspec(dllexport) void HarnessEntry2(SCrashCar *car, int u, bool noNet)
{
    car->Func_10EC10(g_velArg, u, g_limitArg, noNet);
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
static SCrashModeObj *volatile g_modeObj;
static CCarView *volatile g_carView;
static CMatrix *volatile g_modeMat;
static const CVec4 *volatile g_modePts;
static __declspec(noinline) void ModeCall()
{
    CVec4 aligned = g_angA;
    g_modePts = &aligned;
    if (Func_10DAC0(g_zeroA, g_modePts, g_modeObj, g_carView, g_modeMat))
        g_sink = 1;
}
extern "C" __declspec(dllexport) void HarnessEntry4()
{
    ModeCall();
}

// ---- p301_vehi: 0x10CD10 (caller 0x10D1C0: eax=index, push dt, push table, push edi) ----
float g_dt10CD10;
int g_idx10CD10;
extern "C" __declspec(dllexport) void HarnessEntry5(CRecordTable *tbl)
{
    Func_10CD10(g_idx10CD10, tbl, 0, g_dt10CD10);
}

// ---- p313_vehi: 0x10D490 (caller 0x10D1C0: eax=car, edi=mark, push dt, push rng) and 0x10E690 (caller 0x111CD0: esi=g_64ACE8) ----
float g_flowTune[4] = { 40.0f, 1.0f, 0.5f, 10.0f };     // 0x0041A4B0
CgsID g_trafficCarIds[64];                              // 0x00647B70
void *volatile harness_escape_p313[] = { g_trafficCarIds };
static CFlowCarView *volatile g_flowCar;
static CFlowMark *volatile g_flowMark;
static CRandom *volatile g_flowRng;
static volatile float g_flowDt;
extern "C" __declspec(dllexport) void HarnessEntry6()
{
    Func_10D490(g_flowCar, g_flowMark, g_flowRng, g_flowDt);
}
static SCrashHit *volatile g_crashHit;
extern "C" __declspec(dllexport) void HarnessEntry7()
{
    Func_10E690((CRandom *)g_netSessionStorage, g_crashHit);
}

// ---- p349_vehi: 0x10C5F0 (caller 0x1AA33C: push &world->m_3c2e8, test al) ----
#include "core/valuedb.h"
CValueDB *g_valueDB;                    // 0x004A1E94
const char *g_cadCfgPath = "../Export/ValueDB/Physics/cad.cfg";     // 0x003EBDC8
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
static SCrashTableInit *volatile g_crashTable;
extern "C" __declspec(dllexport) void HarnessEntry8()
{
    if (Func_10C5F0(g_crashTable))
        g_sink = 1;
}

// ---- p404_phys: 0x10C550/0x10C570/0x10C590 (callers test al) ----
#include "physics/carphyscallees.h"
static unsigned char *volatile g_crashBytes;
extern "C" __declspec(dllexport) void HarnessEntry9()
{
    if (CrashKindIsLow(g_crashBytes))
        g_sink = 1;
    if (CrashPairBytesSet(g_crashBytes))
        g_sink = 2;
    if (CrashPairPtrsSet((const int *)g_crashBytes))
        g_sink = 3;
}

// ---- p409_vehi: 0x10D1C0 (caller 0x110ECB: push dt, push g_64ACE8) ----
static volatile float g_dt10D1C0;
extern "C" __declspec(dllexport) void HarnessEntry10(CRecordTable *tbl)
{
    Func_10D1C0(tbl, g_dt10D1C0);
}
