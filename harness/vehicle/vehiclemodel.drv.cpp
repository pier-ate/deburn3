// Harness driver for src/vehicle/vehiclemodel.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include <string.h>
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "gamemodes/modec.h"

static void (*volatile g_fp)();
volatile int g_sink;
bool g_752D80;                          // 0x00752D80
CRaceState g_raceState;                 // 0x0073A184
CB3HUDManager g_hudManager;                             // 0x0054F900
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
extern const int g_vehicleCategory[0x43];
const int g_vehicleCategory[0x43] = { 1, 2, 3, 4, 5, 6 };   // 0x0039FEA8

extern const CgsID g_trafficIds[NUM_TRAFFIC_IDS];
// 0x158A60 (camera_005), cdecl.
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_trafficIds[i] == id)
            return i;
    }
    return -1;
}
const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };

// 0x53D20: state=EAX, this=EDI.
void CB3HUD::SetState(int s)
{
    g_sink = s;
    __asm xor esi, esi
    g_fp();
    *(int *)(pad + 4) = g_sink;
    *(int *)(pad + 8) = g_sink;
    g_fp();
    *(int *)(pad + 0xC) = *(int *)(pad + 4);
}

// Virtual slots that are not under test (vtables must stay alive).
void CB3PlayerCar::Slot8(int a) { CONV_STACK(a); g_fp(); g_sink = a + 8; }
bool CB3AICar::Slot0() { g_fp(); return g_sink != 0; }
void CB3AICar::Slot1() { g_fp(); g_sink = 1; }   // esc357 tried `g_sink = (int)this` first (game ECX): neutral (0x18C510 15)
void CB3AICar::Slot2() { g_fp(); g_sink = 2; }
void CB3AICar::Slot4() { g_fp(); g_sink = 4; }
bool CB3AICar::Slot7() { g_fp(); g_sink = 7; return true; }
void CB3AICar::Slot8(bool a) { CONV_STACK(a); g_fp(); g_sink = a + 8; }

// ---- p90_veh: callees and globals of 0x18DD20 / 0x18C2C0 ----
#include "ai/airoad.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "gamemodes/carparts.h"
struct CSlotState16 { int m_state; char pad[12]; };
CSlotState16 g_slotStateA[8];           // 0x003FA5A4
CSlotState16 g_slotStateB[8];           // 0x003FA0E4
CSlotState16 g_slotStateC[8];           // 0x003F9DC4
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4 g_vecOrigin;                      // 0x004A1F70
CRoadSeg g_roadSegs[256];               // 0x0060EA2C
int g_localOwnerId;                     // 0x003FA644
extern "C" char g_loadQueueStorage[0x800];
char g_loadQueueStorage[0x800];
#pragma comment(linker, "/alternatename:?g_loadQueue@@3VCLoadQueue@@A=_g_loadQueueStorage")
void *volatile harness_escape3[] = { g_loadQueueStorage, g_slotStateA, g_slotStateB, g_slotStateC, g_roadSegs };
// 0x113F0 CLoadQueue::Cancel: this=ESI, id=EDI (both kept), calls out.
bool CLoadQueue::Cancel(int id)
{
    g_fp();
    g_sink = id + m_head;
    g_fp();
    g_sink = id + m_tail;
    g_sink = m_nextId;
    return m_finished;
}
// 0x12FEE0: this=EAX, two stack arguments, ret 8.
void CPartEffects::Func_12FEE0(CCarDef *def, CCarDamage *damage)
{
    CONV_STACK(def); CONV_STACK(damage);
    g_sink = (int)this;
    g_fp();
}
// 0x18D0E0 is defined by src/vehicle/vehiclemodel.cpp (p349_vehi); pinned for its caller 0x18C2C0 / 0x1706A0.
typedef bool (C_vt_003B11C8::*PFN_18D0E0)();
PIN_METHOD(C_vt_003B11C8, Func_18D0E0, PFN_18D0E0);
// 0x1709F0 (both on the stack, ret 8): the AI driver's own copy of the road-position reset.
void __stdcall CB3AICar::Func_1709F0(CB3AICar *d, bool toPoint) { CONV_STACK(d); CONV_STACK(toPoint); g_sink = (int)d - toPoint; g_fp(); }   // '-': distinct from the 0x18C940 stand-in (ICF)
bool g_752D33;                          // 0x00752D33
// 0x18E2F0 CRoadSeg::FindFreeRoadNode: unpinned (esc293), LTCG-custom node=ECX, this=EDX + 4 stack dwords.
// 0x18DD20 needs no pin: it is CModelBase::Slot2, virtual (esc56).

// ---- p22_veh: globals and callees of the added functions ----
CSnapSession *g_session;                // 0x004D5370
bool g_64B30C;                          // 0x0064B30C
CRacerSlotRec g_slotCars[6];            // 0x0064B380
CStreamPool g_streamPool;               // 0x00739B60
int g_localCountA;                      // 0x00731F90
CWorldStream g_worldStreams[2];         // 0x007397C8
extern "C" char g_localSlotAStorage[0x4AD0 * 3];
char g_localSlotAStorage[0x4AD0 * 3];
#pragma comment(linker, "/alternatename:?g_localSlotA@@3UCLocalSlot@@A=_g_localSlotAStorage")
extern "C" char g_trackerStorage[0x100];
char g_trackerStorage[0x100];
#pragma comment(linker, "/alternatename:?g_tracker@@3VCRaceSetup@@A=_g_trackerStorage")
extern "C" char g_feLoaderStorage[0x100];
char g_feLoaderStorage[0x100];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")
extern "C" char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
#pragma comment(linker, "/alternatename:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=_g_vehicleAudioMgrStorage")

// 0x179760 (CAIPlanner::Reset, this=EAX)
void CAIPlanner::Reset() { g_sink = m_170; g_fp(); }
// 0x17A8B0 (fx=EAX)
struct CModelFx;
void Func_17A8B0(CModelFx *fx) { g_sink = (int)fx; g_fp(); }
// 0x1706A0 (this=ECX, flag in AL): CB3AICar::Slot0 stand-in above.
// 0x10A960 (car=EAX; a leaf that touches ECX, XMM0, XMM1)
void Func_10A960(CPlayerCar *car)
{
    car->m_D0 = CVec4(_mm_setzero_ps());
    car->m_E0 = CVec4(_mm_setzero_ps());
    car->m_B0 = 0.0f;
    car->m_C0 = *(CVec4 *)((char *)car->m_matrix + 0x20);
}
// 0x104840 (car=EDX): the real header inline (vehicle/playercar.h), an out-of-line COMDAT (esc227).
// 0x1986A0 (this=ESI, reason on the stack, ret 4)
void CRaceProgress::Func_1986A0(int reason)
{
    CONV_STACK(reason);
    g_fp();
    g_sink = ((int *)this)[0];
    g_sink = ((int *)this)[1] + reason;
}
// 0x1AD4A0 (stdcall)
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream); CONV_STACK(pos);
    g_sink = (int)stream + (int)pos;
    g_fp();
    return g_sink;
}
// ---- p63_hot: callees of CB3PlayerCar::Slot1 (0x18C510) ----
#include "debug/entitymgr.h"
extern "C" char g_carMgrStorage[0xE6C90];
char g_carMgrStorage[0xE6C90];
#pragma comment(linker, "/alternatename:?g_carMgr@@3UCCarMgr@@A=_g_carMgrStorage")
float g_frameTime;
// 0x17AF50 (fx=EDI)
void Func_17AF50(char *fx)
{
    int t = g_sink;
    g_fp();
    g_sink = t + fx[0x11A];
    g_sink = t + *(int *)(fx + 0x30);
    g_sink = t;
}
// 0x18C940 (stdcall, both on the stack)
#ifndef B3_FINAL_DRAFTS
void __stdcall Func_18C940(CB3PlayerCar *self, bool p2p) { CONV_STACK(self); CONV_STACK(p2p); g_sink = (int)self + p2p; g_fp(); }
#endif
// 0x11F890 (a, b on the stack, this=EDI, ret 8)
bool CVehicle::Func_11F890(int a, int b)
{
    CONV_STACK(a); CONV_STACK(b);
    ALIGN_NEED();
    int t = g_sink;
    g_fp();
    ((int *)this)[0] = t;
    ((int *)this)[1] = t + 1;
    g_sink = a + b + t;
    g_sink = t;
    return t != 0;
}
struct CModelSlot1 { void Func_18D790(); };
// 0x1711B0 (this=ECX)
#include "common/leafclob.h"
void CB3AICar::Func_1711B0() { g_sink = g_sink >> (int)this; LEAF_CLOBBER(); }   // esc186: a leaf in the game (was g_fp())
// C_vt_003B11C8's other slots (the vtable must stay alive).
void C_vt_003B11C8::Slot3(int a) { CONV_STACK(a); g_fp(); g_sink = a + 3; }
CVec4 C_vt_003B11C8::Slot5() { g_fp(); return CVec4(_mm_setzero_ps()); }
void C_vt_003B11C8::Slot6() { g_fp(); g_sink = 6; }
C_vt_003B11C8 g_c;
void *volatile harness_escape2[] = { &g_c, &g_slotCars, &g_streamPool, &g_worldStreams, g_trackerStorage, g_feLoaderStorage, g_vehicleAudioMgrStorage };

CB3PlayerCar g_a;
CB3AICar g_b;
void *volatile harness_escape[] = { &g_a, &g_b, &g_hudManager, &g_raceState, g_carMgrStorage };
static CVec4 g_out;
static int g_ints[4];

// esc10: the CVec4 results are taken in their own helper so HarnessEntry stays unaligned; an aligned HarnessEntry
// re-homes IsRacerIdFree's EBX id on the stack (R7a/R7d).
// Retire (0x18E050) is the reverse case: the game re-homes its EBX reason on the stack, so it is called from here.
void __stdcall Func_18E3E0(CB3PlayerCar *self);   // 0x18E3E0 (ret 4)
static __declspec(noinline) void Slot5Calls(CB3PlayerCar *a, CB3AICar *b, CRacer *r, int id)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    g_out = a->Slot5();
    g_sink = a->Slot6();
    g_out = b->Slot5();
    r->Retire(id);
}
// esc407: the game calls FindFreeRoadNode from 3 sites (0x1709F0 twice, 0x18C940); a single harness call site
// let LTCG specialise it (this=EAX, node on the stack, ret 0x14).
static __declspec(noinline) void FindFreeCalls(CRoadSeg *seg, int node, CRacer *r, bool flag, CRoadSeg **os, unsigned short *on)
{
    if (seg->FindFreeRoadNode((unsigned short)node, r, flag, os, on))
        return;
    g_sink = seg->FindFreeRoadNode((unsigned short)(node + 1), r, flag, os, on);
}
extern "C" __declspec(dllexport) void HarnessEntry(CB3PlayerCar *a,CB3AICar *b, CRacer *r, int id, short stamp, CgsID cid, C_vt_003B11C8 *c, bool flag, CSnapSession *sess)
{
    g_session = sess;
    g_64B30C = flag;
    g_localCountA = id;
    a->Slot2();
    a->Slot3(0);
    Slot5Calls(a, b, r, id);
    b->Slot3(0);
    g_sink = IsRacerIdFree(r, id, stamp);
    a->SetCar(cid);
    a->Slot0();
    SetAIControlled(b, flag);
    ResetModelState(b);
    g_sink = RacerSection(r);
    g_sink = c->Slot7();
    c->C_vt_003B11C8::Slot8(flag);
    a->Slot1();
    c->Slot0();
    c->Slot1();
    Func_18E3E0(a);
    Func_18DA00(r);
    CRoadSeg *os;
    unsigned short on;
    g_sink = g_roadSegs->FindFreeRoadNode((unsigned short)id, r, flag, &os, &on);
    g_sink = (int)os + on;
    FindFreeCalls(g_roadSegs + 1, id, r, flag, &os, &on);
}

// 0x18D790 calls 0x18E710 (this=EAX): mov eax,ebx; call.
struct CModelSpeedView;
void UpdateSpeedSpread(CModelSpeedView *m);
extern "C" __declspec(dllexport) void HarnessEntrySpread(CModelSpeedView *m)
{
    UpdateSpeedSpread(m);
}

// 0x18D980: push ebx; call
void __stdcall UpdateRacerGaps(CRacer *me);
extern "C" __declspec(dllexport) void HarnessEntryGaps(CRacer *me)
{
    UpdateRacerGaps(me);
}

// 0x1AB17A / 0x1AE928: mov esi,eax; call (this=ESI)
struct CModelDrawView;
void DrawModel(CModelDrawView *m);
extern "C" __declspec(dllexport) void HarnessEntryDraw(CModelDrawView *m)
{
    DrawModel(m);
}

// 0x18D790 keeps this=ECX in the game (its other caller, 0x170820 in the AI driver, is outside this TU).
typedef void (CModelSlot1::*PFN_18D790)();
PIN_METHOD(CModelSlot1, Func_18D790, PFN_18D790);

// 0x18CBC0: lea eax,[ebp+0x128c74]; call (this-like block in EAX); result tested (test al,al).
struct SStreamCopy;
bool Func_18CBC0(SStreamCopy *self);
extern "C" __declspec(dllexport) void HarnessEntryArena(SStreamCopy *self)
{
    g_sink = Func_18CBC0(self);
}
