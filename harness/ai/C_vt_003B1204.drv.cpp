// Harness driver for src/ai/C_vt_003B1204.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "ai/aidriver.h"
#include "ai/airoad.h"
#include "game/racers.h"
#include "common/conv.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "ai/aigaps.h"
#include "ai/aicar.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include "vehicle/vehiclesim.h"
#include "debug/entitymgr.h"
#include "common/pin.h"
#include "vehicle/vtcar.h"

CRaceState g_raceState;                 // 0x0073A184
float g_worldTime;                      // 0x0060EA20
float *volatile g_worldTimePin = &g_worldTime;
CSnapSession *g_session;                // 0x004D5370
extern "C" char g_trackerStorage[0x100];
char g_trackerStorage[0x100];
#pragma comment(linker, "/alternatename:?g_tracker@@3VCRaceSetup@@A=_g_trackerStorage")
extern "C" char g_feLoaderStorage[0x100];
char g_feLoaderStorage[0x100];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")
extern "C" char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
#pragma comment(linker, "/alternatename:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=_g_vehicleAudioMgrStorage")
void *volatile harness_escape7[] = { g_trackerStorage, g_feLoaderStorage, g_vehicleAudioMgrStorage, &g_session };
static void (*volatile g_fp)();
volatile int g_sink;

// Virtual slots (placeholders; the vtable must stay alive).
void CB3AICar::Slot3(int a) { g_fp(); g_sink = a; }
CVec4 CB3AICar::Slot5() { g_fp(); g_sink = 5; return m_19c0; }
int CB3AICar::Slot6() { g_fp(); g_sink = 2; return g_sink; }
// 0x18E6B0: this=ECX, one stack arg, ret 4 (called non-virtually from Slot8).
void C_vt_003B11C8::Slot8(bool restart) { CONV_STACK(restart); g_fp(); g_sink = restart; }
// 0xFFBF0: src=ECX, h=EDX.
static void __fastcall FSinkMM(int a, int b) { g_sink = a; g_sink = b; }
static void (__fastcall *volatile g_fsinkMM)(int, int) = FSinkMM;
void SetMasterMatrix(SMatHolder *h, const SMat4 *src) { g_fsinkMM((int)src, (int)h); g_fp(); }

// 0x18DD20: this=ECX, caller-pop (the family base's own slot 2, virtual: esc56).
void CModelBase::Slot2() { CB3AICar *d = (CB3AICar *)this; g_sink = d->m_2464; g_fp(); g_sink = d->m_2410; g_sink = d->m_2464; }

// 0x18E2F0 CRoadSeg::FindFreeRoadNode: node=ECX, this=EDX, self/flag/outSeg/outNode on the stack, ret 0x10.
// esc293: an unpinned member (`this` set up last, as at the game's 3 call sites); the pinned __fastcall sink homes
// node=ECX, this=EDX on entry. (esc291: a free __fastcall had to be pinned, and then set EDX up first.)
static void *volatile g_ffEsc[2];
static void __fastcall FindFreeRoadNodeRegs(int node, CRoadSeg *seg) { g_sink = node + (int)seg; }
PIN_FUNC(FindFreeRoadNodeRegs);
bool CRoadSeg::FindFreeRoadNode(int node, CRacer *self, bool flag, CRoadSeg **outSeg,
                                unsigned short *outNode)
{
    CONV_STACK(self); CONV_STACK(flag); CONV_STACK(outSeg); CONV_STACK(outNode);
    FindFreeRoadNodeRegs(node, this);
    g_ffEsc[0] = outSeg; g_ffEsc[1] = outNode;
    g_sink = (int)self + flag;
    g_fp();
    return g_sink != 0;
}
// 0x18E3E0: self on the stack, ret 4.
void __stdcall Func_18E3E0(CB3PlayerCar *self) { CONV_STACK(self); g_fp(); g_sink = (int)self; }
CRoadSeg g_roadSegs[256];               // 0x0060EA2C
void *volatile g_roadSegsEsc = g_roadSegs;
int g_pickupState[10];

// 0x179760 (ai_017), the real body (this=EAX); needs ResetLanes (ai_016 0x176090).
void CAIPlanner::ResetLanes()
{
    m_1f8 = 2;
    m_1fc = 2;
    m_node218 = m_node;
    m_node210 = m_node;
    m_1f4 = 5;
    m_1f3 = 0;
    m_214 = -1;
    m_216 = -1;
    m_2a4 = -1;
    m_2a6 = -1;
    m_220.v = _mm_setzero_ps();
    m_230.v = _mm_setzero_ps();
    m_240.v = _mm_setzero_ps();
    for (int i = 0; i < 3; i++) {
        m_260[i] = -1;
        m_264[i] = -1;
        m_26c[i] = 16;
    }
    m_250.v = _mm_setzero_ps();
}
#include "../../src/ai/ai_017.cpp"

// Slot1 (0x170820) callees.
float g_frameTime;                      // 0x0060EA1C
CAITuning g_aiTuning;                   // 0x0047A140
void *volatile harness_escape8[] = { &g_frameTime };
class CModelSlot1 { public: void Func_18D790(); };
void CModelSlot1::Func_18D790() { g_sink = (int)this; g_fp(); }
typedef void (CModelSlot1::*PFN_18D790)();
PIN_METHOD(CModelSlot1, Func_18D790, PFN_18D790);
volatile int g_sinkUpd;
void CB3AIDriver::Update() { g_sinkUpd = (int)this; g_fp(); }
static CVec4 *volatile g_fwdEsc;
static float g_fwdRet;
float CAIPlanner::DistanceToCarSegFwd() { g_sink = (int)this; CVec4 v; g_fwdEsc = &v; g_fp(); return g_fwdRet; }
bool CAIDriver::IsCarFlag1550() { g_sink = (int)this; return g_sink != 0; }
static float g_t1204;
void CVehicle::Func_1204C0(float t) { g_sink = (int)this; g_t1204 = t; }   // m30: ASM_OPAQUE() here loses 0x170820 (the original 0x1204C0 is NOT opaque to it; R6f)

// 0x10A960 (car=EAX; a leaf that touches ECX, XMM0, XMM1)
void Func_10A960(CPlayerCar *car) { g_sink = (int)car; g_fp(); }

CB3AICar g_driver;

// 0x1708e4: `call 0x1714c0` with this=ECX.
extern "C" __declspec(dllexport) void HarnessEntry(CB3AICar *d)
{
    d->Update1714C0();
}
extern "C" __declspec(dllexport) void HarnessEntry2(CB3AICar *d) { d->Slot2(); }
extern "C" __declspec(dllexport) void HarnessEntry3(CB3AICar *d) { d->Slot4(); }
extern "C" __declspec(dllexport) bool HarnessEntry4(CB3AICar *d, CSnapSession *sess)
{
    g_session = sess;
    return d->Slot7();
}

// 0x16a7df: mov eax,[esi+0x44]; call (b in ECX).
extern "C" __declspec(dllexport) float HarnessEntry5(CCarEntity *a, CCarEntity *b)
{
    return CarGapOther(a, b);
}

// 0x1708e9 (Slot1): this=ECX.
extern "C" __declspec(dllexport) void HarnessEntry6(CB3AICar *d)
{
    d->Func_1711B0();
}

// 0x2561c / 0x170906: value=EAX, carField=ECX, driver=ESI.
#include "gamemodes/modes007.h"
extern "C" __declspec(dllexport) void HarnessEntry7(CRacer *d, int v, void *f)
{
    Func_1714F0(v, f, d);
}

// 0x18c54a: virtual call of slot 1 (this=ECX).
extern "C" __declspec(dllexport) void HarnessEntry8(CB3AICar *d) { d->Slot1(); }

// Slot0 (0x1706A0) callees: 0x18D0E0 (this=ECX, bool in AL) and 0x1718A0 (this=ESI, bool in AL).
bool C_vt_003B11C8::Func_18D0E0() { g_sink = (int)this; g_fp(); return g_sink != 0; }
typedef bool (C_vt_003B11C8::*PFN_18D0E0)();
PIN_METHOD(C_vt_003B11C8, Func_18D0E0, PFN_18D0E0);
static void *volatile g_prepEsc;
// this=ESI: kept live over the opaque call.
bool CB3AIDriver::Prepare() { g_fp(); g_prepEsc = this; g_sink = (int)this; return g_sink != 0; }
extern "C" __declspec(dllexport) bool HarnessEntry40(CB3AICar *d) { return d->Slot0(); }

CVec4 g_vecUp;                          // 0x0040A8C0
// Func_170B30 (slot 9): this=ECX; callees 0xFF160 (a=EAX, b=ECX), 0xFF270 (matrix=ESI), 0x10A440 (m=EAX, car=EDX).
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }
void CMatrix::Orthonormalise()          // 0xFF270 (this=ESI; esc564: a CMatrix member)
{
    CMatrix *m = this;
    g_fp();
    m->row[0].x = 1.0f;
    g_fp();
    m->row[1].y = 1.0f;
}
static CMatrix g_matCopy170;
static void __fastcall FSinkMat170(int a, int b) { g_sink += a ^ b; }
static void (__fastcall *volatile g_fsinkMat170)(int, int) = FSinkMat170;
// esc362: the real body (src/vehicle/C_vt_003B1108.cpp) + a NormaliseLook stand-in (0x40AE0, stdcall ret 4);
// the old copy/fastcall-sink form had m=EAX only and car on the stack.
void __stdcall NormaliseLook(CMatrix *m)
{
    CONV_STACK(m);
    g_fp();
    m->row[0].x = 1.0f;
}
void SetCarMatrix(CVtCar *car, const CMatrix *m)
{
    *car->m_matrix = *m;
    car->m_70 = *m;
    NormaliseLook(&car->m_70);
}
extern "C" __declspec(dllexport) void HarnessEntry41(CB3AICar *d) { d->Func_170B30(); }
typedef void (CB3AICar::*PFN_170B30)();
PIN_METHOD(CB3AICar, Func_170B30, PFN_170B30);
