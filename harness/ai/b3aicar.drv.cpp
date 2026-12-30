// Harness driver for src/ai/b3aicar.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "ai/b3aicar.h"
extern const float g_k3A2928;
extern const float g_k3A2928 = 100.0f;      // 0x003A2928 (ai/aituning.cpp's)
#include "ai/airoad.h"
#include "game/racers.h"
#include "common/conv.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "ai/aigaps.h"
#include "ai/cargap.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include "vehicle/vehiclesim.h"
#include "world/entitymgr.h"
#include "common/pin.h"
#include "vehicle/collidingbody.h"

float *volatile g_worldTimePin = &g_worldTime;
extern "C" char g_trackerStorage[0x100];
char g_trackerStorage[0x100];
#pragma comment(linker, "/alternatename:?g_carViewer@@3VCRaceSetup@@A=_g_trackerStorage")
extern "C" char g_feLoaderStorage[0x100];
char g_feLoaderStorage[0x100];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")
extern "C" char g_soundMgrStorage[0x6B70];      // g_vehicleAudioMgr lies in it (+0x2E10)
char g_soundMgrStorage[0x6B70];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
void *volatile harness_escape7[] = { g_trackerStorage, g_feLoaderStorage, g_soundMgrStorage, &g_session };
static void (*volatile g_fp)();
volatile int g_sink;

// Virtual slots (placeholders; the vtable must stay alive).
void CB3RaceCar::StartCrashing(int a) { g_fp(); g_sink = a; }
CVec4 CB3RaceCar::GetPosition() { g_fp(); g_sink = 5; return ((CB3AICar *)this)->m_driveDir; }
int CB3RaceCar::GetSlice() { g_fp(); g_sink = 2; return g_sink; }
// 0x18E6B0: this=ECX, one stack arg, ret 4 (called non-virtually from OnSetActive).
void CB3NetworkCar::OnSetActive(bool restart) { CONV_STACK(restart); g_fp(); g_sink = restart; }
// 0xFFBF0: src=ECX, h=EDX.
static void __fastcall FSinkMM(int a, int b) { g_sink = a; g_sink = b; }
static void (__fastcall *volatile g_fsinkMM)(int, int) = FSinkMM;
void SetMasterMatrix(SMatHolder *h, const SMat4 *src) { g_fsinkMM((int)src, (int)h); g_fp(); }

// 0x18DD20: this=ECX, caller-pop (the family base's own slot 2, virtual: esc56).
void CB3RaceCar::Release() { CB3AICar *d = (CB3AICar *)this; g_sink = d->m_loadState; g_fp(); g_sink = d->m_checkpoint; g_sink = d->m_loadState; }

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
void __stdcall RepositionCarInLane(CB3PlayerCar *self) { CONV_STACK(self); g_fp(); g_sink = (int)self; }
void *volatile g_roadSegsEsc = g_roadSegs;

// 0x179760 (ai/aiplannerreset), the real body (this=EAX); needs ResetLanes (ai/aiplanner 0x176090).
void CAIPlanner::ResetLanes()
{
    m_cornerStage = 2;
    m_cornerKind = 2;
    m_cornerEndNode = m_node;
    m_targetNode = m_node;
    m_cornerSide = 5;
    m_wideApex = 0;
    m_cornerStartNode = -1;
    m_cornerApexNode = -1;
    m_unusedCornerNode = -1;
    m_cornerSearchNode = -1;
    m_cornerStart.v = _mm_setzero_ps();
    m_cornerApex.v = _mm_setzero_ps();
    m_cornerExit.v = _mm_setzero_ps();
    for (int i = 0; i < 3; i++) {
        m_edgeSegs[i] = -1;
        m_edgeNodes[i] = -1;
        m_edgeSides[i] = 16;
    }
    m_exitDir.v = _mm_setzero_ps();
}
#include "../../src/ai/aiplannerreset.cpp"

// Update (0x170820) callees.
CAITuning g_aiTuning;                   // 0x0047A140
void *volatile harness_escape8[] = { &g_frameTime };
// esc680: 0x18D790 is the family base's own slot 1 (virtual, so thiscall without a pin).
void CB3RaceCar::Update() { g_sink = (int)this; g_fp(); }
volatile int g_sinkUpd;
void CB3AIDriver::Update() { g_sinkUpd = (int)this; g_fp(); }
static CVec4 *volatile g_fwdEsc;
static float g_fwdRet;
float CAIPlanner::CarAcrossShare() { g_sink = (int)this; CVec4 v; g_fwdEsc = &v; g_fp(); return g_fwdRet; }
bool CRacer::HasFullPhysics() { g_sink = (int)this; return g_sink != 0; }
static float g_t1204;
void CVehicle::SetForwardSpeed(float t) { g_sink = (int)this; g_t1204 = t; }   // m30: ASM_OPAQUE() here loses 0x170820 (the original 0x1204C0 is NOT opaque to it; R6f)

// 0x10A960 (car=EAX; a leaf that touches ECX, XMM0, XMM1)
void StopImmediately(CPlayerCar *car) { g_sink = (int)car; g_fp(); }

CB3AICar g_driver;

// 0x1708e4: `call 0x1714c0` with this=ECX.
extern "C" __declspec(dllexport) void HarnessEntry(CB3AICar *d)
{
    d->UpdateDead();
}
extern "C" __declspec(dllexport) void HarnessEntry2(CB3AICar *d) { d->Release(); }
extern "C" __declspec(dllexport) void HarnessEntry3(CB3AICar *d) { d->StopCrashing(); }
extern "C" __declspec(dllexport) bool HarnessEntry4(CB3AICar *d, CStageBase *sess)
{
    g_session = sess;
    return d->PrepareSound();
}

// 0x16a7df: mov eax,[esi+0x44]; call (b in ECX).
extern "C" __declspec(dllexport) float HarnessEntry5(CRacer *a, CRacer *b)
{
    return CarGapOther(a, b);
}

// 0x1708e9 (Update): this=ECX.
extern "C" __declspec(dllexport) void HarnessEntry6(CB3AICar *d)
{
    d->UpdateAICheckpoint();
}

// 0x2561c / 0x170906: value=EAX, carField=ECX, driver=ESI.
#include "gamemodes/offlinemodes.h"
extern "C" __declspec(dllexport) void HarnessEntry7(CRacer *d, int v, void *f)
{
    ResetCarInSlice(v, f, d);
}

// 0x18c54a: virtual call of slot 1 (this=ECX).
extern "C" __declspec(dllexport) void HarnessEntry8(CB3AICar *d) { d->Update(); }

// Prepare (0x1706A0) callees: 0x18D0E0 (this=ECX, bool in AL) and 0x1718A0 (this=ESI, bool in AL).
// esc680: 0x18D0E0 is CB3RaceCar::Prepare (virtual: no pin needed).
bool CB3RaceCar::Prepare() { g_sink = (int)this; g_fp(); return g_sink != 0; }
static void *volatile g_prepEsc;
// this=ESI: kept live over the opaque call.
bool CB3AIDriver::Prepare() { g_fp(); g_prepEsc = this; g_sink = (int)this; return g_sink != 0; }
extern "C" __declspec(dllexport) bool HarnessEntry40(CB3AICar *d) { return d->Prepare(); }

CVec4F g_vecUp(0.0f, 1.0f, 0.0f, 0.0f); // 0x0040A8C0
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
// esc362: the real body (src/vehicle/rigidbody.cpp) + a InvertRigid stand-in (0x40AE0, stdcall ret 4);
// the old copy/fastcall-sink form had m=EAX only and car on the stack.
void __stdcall InvertRigid(CMatrix *m)
{
    CONV_STACK(m);
    g_fp();
    m->row[0].x = 1.0f;
}
void SetCarMatrix(CB3CollidingBody *car, const CMatrix *m)
{
    *car->m_matrix = *m;
    car->m_invMatrix = *m;
    InvertRigid(&car->m_invMatrix);
}
extern "C" __declspec(dllexport) void HarnessEntry41(CB3AICar *d) { d->CPlannedCar::UpdateOutOfRange(); }        // q30x: virtual, no pin
