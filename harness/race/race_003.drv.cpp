// Harness driver for src/race/race_003.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "race/playerflow.h"
#include "gamemodes/statustable_aae48.h"
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8 (rdataconst.h)
#include "common/pin.h"
#include "common/conv.h"
#include "game/racers.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "app/racetask.h"

// g_playerFlows holds polymorphic objects: define raw storage so LTCG can't devirtualise the calls.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
static void (*volatile g_fp)();
volatile int g_sink;

bool FlowsPaused();
int NoFlowActive();
void CPlayerFlow_Stop(CPlayerFlow *f);
// Tick 0x167940 globals (owned by other TUs).
#define g_audio4D53AC IN_OBJECT(g_game, 0x2e20c, int *)  // 0x004D53AC
char *g_flow47A134;                     // 0x0047A134
extern bool g_flow47A105;                     // 0x0047A105
float g_tickDt;
// esc329: re-escaped g_flow47A105 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_tick[] = { &g_audio4D53AC, &g_flow47A105 };

// EntityMgr_LoadRaceFlow 0x167220: globals and callees owned by other TUs.
#include "game/locks.h"
#include "camera/cameratuning.h"
struct CRaceCamData;
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_statusTable@@3UC_vt_003AAE48@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_statusTable };
extern CKfsLoad g_raceKfsLoad;            // 0x0047A0D0
extern int g_raceCamStep;            // 0x0047A12C
extern bool g_raceAfterClip;          // 0x0047A130
extern bool g_raceCam47A131;          // 0x0047A131
extern bool g_replayCamera;           // 0x0047A132
void *volatile harness_escape_cam[] = { &g_statusTable.m_rec054, &g_raceKfsLoad };
bool EntityMgr_LoadRaceFlow();

// C_vt_003A9510::OnMessage 0x167F50: callees owned by other TUs.
#include "camera/flowblend.h"
class C_vt_003A9510 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};
C_vt_003A9510 g_raceStateDummy;
CState *volatile g_raceStatePtr = &g_raceStateDummy;
extern "C" char g_flowRecordsStorage[0x1050 * 2];
char g_flowRecordsStorage[0x1050 * 2];
#pragma comment(linker, "/alternatename:?g_flowRecords@@3PAUCFlowRecord@@A=_g_flowRecordsStorage")
static int g_shiftB;
// 0x166EB0 (race_002): this=ECX.
void CPlayerFlowPart::Reset() { g_shiftB = 1 << (int)this; g_fp(); }
// 0x1650D0: this=EDI.
static int *volatile g_clearPtr;
void CFlowRecord::Clear()
{
    int *q = g_clearPtr;
    g_fp();
    *q = *(int *)this;
    g_fp();
    q[1] = 1;
    q[2] = *(int *)((char *)this + 8);
    g_fp();
    q[3] = 2;
    *(int *)((char *)this + 4) = 0;
}
// 0x163F70: this=ECX, owner=EAX.
static void __fastcall FSinkBegin(int a, int b) { g_sink = a + b; g_fp(); }
void (__fastcall *volatile g_fsinkBegin)(int, int) = &FSinkBegin;
bool CFlowRecord::Begin(CFlowCar *owner)
{
    FSinkBegin((int)this, *(int *)owner);
    g_fp();
    return g_sink != 0;
}
// 0x165940: this=EAX, dt on the stack (ret 4).
void CFlowPartState::Update(float dt)
{
    CONV_STACK(dt);
    g_sink = *(int *)this;
    g_fp();
    g_sink = (int)dt;
}
// 0x1654C0: this=EAX, b on the stack (ret 4).
bool CFlowPartState::Start(bool b)
{
    CONV_STACK(b);
    g_sink = *(int *)this;
    g_fp();
    return b;
}
// 0x15B690: this=EAX, mode=ECX, a=EDX.
void C_vt_003AA118::Start(int mode, int a)
{
    *(int *)this = mode;
    *((int *)this + 1) = a;
    g_fp();
}
// 0x18BB0 (game/locks.cpp), this=ECX id=EDX.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}
// 0x160B90 (p=EAX, caller-pop; large).
void InitCamTuning(char *p) { *(int *)p = 0; *(int *)(p + 4) = 0; g_fp(); }
// 0x161DE0: mode=EAX, ld and buf on the stack (ret 8).
static void *volatile g_kfsBuf;
int __stdcall KfsLoadStep(CKfsLoad *ld, void *buf, int mode)
{
    g_sink = mode;
    CONV_STACK(ld); CONV_STACK(buf);
    g_kfsBuf = buf;
    g_fp();
    return ld->m_state;
}

static volatile float g_fret;
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
#define g_camFlag2 IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE
static unsigned __int64 (*volatile g_fp64)();
// 0x15D090: this and two more on the stack (ret 0xC), mode in EAX, i170 in ECX, f168 in XMM0.
void CFlowTimer::Start(int i174, int i180, int i170, float f168, int mode)
{
    // esc358: the game body stores all five fields, then keeps `this` in ESI across a call (0x245EE0):
    // `this` read after g_fp() frees EAX for mode (was mode=ECX, i170=EDX); the switch on mode copies the game's
    // opening. i170 still lands in EDX (game ECX): an edx:eax-returning call and `__asm mov edx` dead asm were
    // neutral (0x167150 125 -> 120).
    // esc663: declared (i174, i180, i170, f168, mode): right-to-left evaluation gives the game's order in
    // 0x167150 (mode, len, flag), 70 -> 26; a static member (timer first) is caller-pop, the game's is ret 0xC.
    CONV_STACK_THIS();
    CONV_STACK(i174); CONV_STACK(i180);
    this->i174 = i174;
    this->mode = mode;
    this->i170 = i170;
    this->i180 = i180;
    this->f168 = f168;
    switch (mode)
    {
    case 0: this->f164 = *(float *)(this->owner + 0xC28); break;
    case 1: this->f164 = *(float *)(this->owner + 0xC2C); break;
    case 2: this->f164 = 0.0f; this->f16C = 0.0f; break;
    }
    // esc507: the real body clears bit i170 (`1ui64 << i170` needs CL: the game's i170=ECX), then calls on
    // through m_states[10] (kept opaque here).
    char *o = this->owner;
    unsigned __int64 m = 1ui64 << i170;
    *(unsigned *)(o + 0xC20) &= ~(unsigned)m;
    *(unsigned *)(o + 0xC24) &= ~(unsigned)(m >> 32);
    g_fp();
    g_sink = (int)this->owner;
}
// Another owner that overrides Notify, so LTCG can't devirtualise the calls through CStateMachine.
struct CDummyOwner : CStateMachine
{
    virtual void Notify(int a, int b) { g_sink = a * b; g_fp(); }
};
CDummyOwner g_dummyOwner;
void CPlayerFlow::Init(int c, const CStateEntry *, CStateClock *) { g_sink = c; g_fp(); }   // 0x15560 (game/gameobj.cpp)
CPlayerFlow g_flowDummy;   // keeps the vtable (and Shutdown) alive
struct CModeObject { char pad[4]; };
#define g_score1 IN_OBJECT(g_world, 0x12ad98, int *)  // 0x00739798
#include "render/graphicsmgr.h"
char g_graphicsManagerStorage[sizeof(CGraphicsManager)];
#pragma comment(linker, "/alternatename:?g_graphicsManager@@3VCGraphicsManager@@A=?g_graphicsManagerStorage@@3PADA")
void *volatile g_pinGraphicsManager = g_graphicsManagerStorage;
void NotifyLeader();
// 0x2F380 CGraphicsManager::SetView: this=EDI (live across two calls), lead on the stack, ret 4.
void CGraphicsManager::SetView(int lead)
{
    CONV_STACK(lead);
    g_fp();
    g_sink = ((char *)this)[0] + lead;
    g_fp();
    g_sink = ((char *)this)[1] + lead;
}
// 0x15D6C0: this=ECX, result in XMM0.
static int g_shift;
float CFlowTimer::Elapsed()
{
    // esc372: a store-free ECX pin (`if ((1 << (int)this) == 0x40000) return g_fret;`, read-only like the game's)
    // was neutral for 0x167BF0 (19); kept the store.
    g_shift = 1 << (int)this;   // pins `this` to ECX (shift count)
    switch (mode) {
    case 0:  return *(float *)(owner + 0xC28) - f164;
    case 1:  return *(float *)(owner + 0xC2C) - f164;
    case 2:  return f16C - f164;
    default: return g_fret - f164;
    }
}

// 0x1B4260: this in EBX, callee-pop.
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}
// 0x1B41F0 CStateMachine::Shutdown (virtual, this in ECX): stand-in.
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_sink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_sink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_sink = b * 3; g_fp(); }

class C_vt_003A94F8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;
};
C_vt_003A94F8 g_stateDummy;
extern int g_47A110;  // 0x47A12C is g_raceCamStep (above)  // g_47A100: defined in src/race/race_003.cpp (tools/datadefs.py)  // g_47A10C: defined in src/race/race_003.cpp (tools/datadefs.py)  // g_47A0D4: defined in src/race/race_003.cpp (tools/datadefs.py)
extern const CStateEntry g_flowStateTable[1];
extern const CStateEntry g_flowStateTable[];
CB3World g_world;
class C_vt_003AA0D8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;
};
C_vt_003AA0D8 g_stateDummy3;
CState *volatile g_stateDummy3Ptr = &g_stateDummy3;
// 0x146E0 CStateMachine::SetState (this and the id on the stack, arg in EDI, ret 0xC).
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    CState *next = FindState(id);
    if (m_current == next)
        return;
    OnLeave(next, arg);
    CState *prev = m_current;
    m_current = next;
    if (m_clock) {
        m_enterTime = m_clock->m_time;
        if (next)
            next->m_enterTime = m_clock->m_time;
    }
    OnEnter(prev, arg);
}
// 0x165460: this=EAX, flow=ECX (matched in race_001).
void CFlowPartState::Init(CPlayerFlow *flow)
{
    g_sink = (int)this;
    g_sink = (int)flow;
    g_fp();
}
bool EntityMgr_ResetPlayerFlow(void *flow);      // 0x1674B0 (flow=ESI): EntityMgr 0x1AA640 per flow
extern "C" __declspec(dllexport) void HarnessEntry(CPlayerFlow *flow, int idx)
{
    EntityMgr_ResetPlayerFlow(flow);
    g_stateDummy.OnMessage(idx, (int)flow, idx + 1, idx + 2);
    g_stateDummy3Ptr->OnMessage(idx, (int)flow, idx + 1, idx + 2);
    flow->Setup(idx);
    NotifyLeader();
    flow->m_camera.Start();
    flow->m_camera.Update();
    ((CFlowCameraTrack *)&flow->m_camera)->Advance();
    g_sink = flow->CanContinue();
    g_fret = flow->ProgressPercent();
    flow->Shutdown();
    // 0x15b7d0 etc.: mov edi, idx; call 0x167c90 (esi = flow)
    flow->LeaveSubState(idx);
    flow->Func_167CE0(idx);
    g_sink = FlowsPaused();
    g_sink = NoFlowActive();
    // 0x1AAA40: mov esi, 0x4cfb20; call 0x167aa0 (per flow)
    for (int i = 0; i < 2; i++)
        CPlayerFlow_Stop(&g_playerFlows[i]);
    // 0x1717A / 0x1718C: lea esi, [edi + 0x28980]; push dt; call 0x167940
    g_playerFlows[0].Tick(g_raceFrameTime);
    g_playerFlows[1].Tick(g_tickDt);
    // EntityMgr_LoadStep 0x1AA..: if (!EntityMgr_LoadRaceFlow()) ...
    if (!EntityMgr_LoadRaceFlow())
        g_sink = 5;
    g_raceStatePtr->OnMessage(idx, (int)flow, idx + 1, idx + 2);
}
