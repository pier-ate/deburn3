// Race flow: per-player state machine helpers (config/tu_split.csv tu 450, 0x166F80-0x1682A0).
#include "core/inobject.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"         // g_graphicsManager.SetView 0x2F380 (NotifyLeader)
#include "gamemodes/statustable_aae48.h"

// TODO(merge): CB3Game +0x2E210 (include/game/raceobj.h).
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
#define g_camFlag1 IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD
#define g_camFlag2 IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE

// FUNCTION: 0x00166f80
// Starts the track: positions it at the key for the current progress (this=EBX).
void CFlowCamera::Start()
{
    CFlowCameraTrack *self = (CFlowCameraTrack *)this;
    if (mode == 3) {
        if (self->flow->m_flags & PLAYERFLOW_FLAG_2000)
            self->flow->LeaveSubState(0xD);
        self->flow->m_c19 = true;
        self->flow->Func_167CE0(0xD);
        return;
    }
    if (active) {
        if (mode == 0)
            self->now = self->flow->ProgressPercent();
        else
            self->now = self->flow->m_c28;
        int i = 0;
        if (0 < time) {
            CCamKey *k = self->Keys();
            for (; i < time; i++, k++) {
                if ((k->flags & 0x80000000) != 0x80000000 || k->time >= self->now)
                    break;
            }
        }
        self->index = i - 1;
        self->pending = true;
    } else {
        self->index = -1;
        self->now = self->Keys()[0].time;
        self->pending = true;
    }
}

// FUNCTION: 0x00167040
// Steps the track: advances the time and enters the next key once it is reached (this=EAX).
void CFlowCamera::Update()
{
    CFlowCameraTrack *track = (CFlowCameraTrack *)this;
    if (mode == 3)
        return;
    int cur = track->index;
    int nxt = cur + 1;
    if (!active)
        track->now += g_raceFrameTime;
    else if (mode == 0)
        track->now = track->flow->ProgressPercent();
    else
        track->now = track->flow->m_c28;
    CCamKey *keys = track->Keys();
    if ((keys[nxt].flags & 0x80000000) == 0x80000000 && track->now >= keys[nxt].time) {
        if (track->pending || (keys[cur].flags & 0xF0) == 0) {
            track->flow->m_ab8 = &keys[nxt];
            track->flow->Func_167CE0(0xB);
            track->pending = false;
        }
        track->index++;
        if (active) {
            // Stores through a char pointer: the game reloads the index after them (a plain `= true`
            // store is known not to alias *track and scores 40; esc245).
            unsigned int keyEvent = (track->Keys()[track->index].flags >> 8) & 3;
            if (keyEvent == 1)
                *(char *)&g_camFlag1 = 1;
            else if (keyEvent == 2)
                *(char *)&g_camFlag2 = 1;
        }
        if (mode == 1 && (track->Keys()[track->index].flags & 0xC00) == 0x800)
            track->flow->m_c47 = false;
        track->Advance();
    }
}

// m5s (15 forms, 27 holds): 23 with equal arms on the timer's address, not used; both that and the arms on Keys() 37.
// FUNCTION: 0x00167150
// Matches since m8s: mode, key table and index read into locals before the call, each volatile, plus `start ? start : start`.
// The notes below are from before. (esc507 120 -> 70: Start's stand-in now clears `1ui64 << i170` (i170=ECX, conv SAME), the
// game's early `return false` blocks, the type test and len re-indexed through Keys()[index] (separate access paths keep the
// byte load / index re-read, esc505); esc663 70 -> 27: CFlowTimer::Start declared (i174, i180, i170, f168, mode), so the
// right-to-left argument evaluation computes mode first, then len, then the type flag as the game does (also fixes the
// m_ac4 load order), and the flag written in the argument (int `xor ecx,ecx; setne cl`, a bool local gives movzx: 26 but
// one more wrong row); left: the game loads Keys() before index for the flag and forms &flow->m_timer in ECX after
// the flag's push (ours in EDX before it); tried: keys local, (Keys() + index)->, timer pointer local: no change;
// a static Start(timer, ..) is caller-pop (the game's is ret 0xC): 32; best score 27; f11c: the flag's key byte
// through six TU-local inline helpers (key pointer / reference, (index, keys) and (keys, index) parameters, each
// returning the kind or the `!= 0x10` int): all build the same code (27); f38r (27 forms, all 27 but an if-set
// flag 64): key / keys locals, references, a walked pointer, `index + Keys()`, int arithmetic on `target` in both
// operand orders, an unsigned index, a `track` alias of this, int / ternary flag, mode local, timer pointer. A
// bit-field CCamKey (`move : 4` at bit 4, `valid : 1` at bit 31; `Keys()[index].move != 1`) builds the same code
// as these masks (27, Update 0x167040 stays MATCH): the header could say so, it does not move the load order)
// Starts the move into the next key when the current one asks for it (this=EDI).
bool CFlowCameraTrack::Advance()
{
    CCamKey *cur = &Keys()[index];
    if (Keys()[index].flags & 0xF0) {
        if ((cur[1].flags & 0x80000000) != 0x80000000)
            return false;
        float len = Keys()[index + 1].time - Keys()[index].time;
        if (len < 0.0f)
            return false;
        flow->m_ab8 = cur;
        flow->m_ac4 = &Keys()[index + 1];
        flow->Func_167CE0(0xB);
        flow->m_c46 = false;
        // m8s: the three members read once each through volatile keep the game's load order (active, keys, index); all three
        // are needed (8-21 with fewer). `start ? start : start` turns the timer's register to ECX (rule 76).
        int mode = *(MATCH_VOLATILE bool *)&active ? 0 : 2;
        const CCamKey *keys = *(CCamKey *MATCH_VOLATILE *)&target;
        int i = *(MATCH_VOLATILE int *)&index;
        int start = ((unsigned char)keys[i].flags & 0xF0) != 0x10;
        flow->m_timer.Start(0xC, start ? start : start, 0xB, len, mode);
    }
    return true;
}

// FUNCTION: 0x00167be0 ?Shutdown@CPlayerFlow@@
// A one-instruction thunk: the flow's Shutdown override only calls the base.
void CPlayerFlow::Shutdown()
{
    CStateMachine::Shutdown();
}

// FUNCTION: 0x00167bf0 ?CanContinue@CPlayerFlow@@QAE_NXZ
// f38j: one result variable and one `return ok`: `ok = false` in both timer arms AND in an `else` arm of the flag
// test (each alone scored 26 / 20; `return false` anywhere puts the outer false block after the `return ok` tail,
// 19 in 34 earlier forms).
// Whether the flow can go on: not while flags 0x10/0x20 are set, and, with flag 0x400, not once
// either timer is within 0.2 of its end.
bool CPlayerFlow::CanContinue()
{
    unsigned __int64 flags = m_flags;
    bool ok;
    if (!(flags & 0x10) && !(flags & 0x20)) {
        ok = true;
        if (flags & PLAYERFLOW_FLAG_400) {
            float margin = 0.2f;
            if (m_timer.i170 == 5 || m_timer.i170 == 4) {
                if (m_timer.Elapsed() < margin)
                    ok = false;
            }
            if (m_timer.i174 == 5 || m_timer.i174 == 4) {
                if (m_timer.f168 - m_timer.Elapsed() < margin)
                    ok = false;
            }
        }
    } else {
        ok = false;
    }
    return ok;
}

// FUNCTION: 0x00167c90
// Leaves sub-state `index` and clears its flag. this=ESI, index=EDI.
void CPlayerFlow::LeaveSubState(int index)
{
    if (m_c44)
        m_states[index]->Leave(0);
    m_flags &= ~(1ULL << index);
}

// FUNCTION: 0x00167ce0
// Switches to sub-state `what`: leaves every active one, enters the new one and sets its flag.
void CPlayerFlow::Func_167CE0(int what)
{
    for (int i = 0; i < kPlayerFlowNumStates; i++) {
        unsigned __int64 bit = 1ULL << i;
        if (m_flags & bit) {
            if (m_c44)
                m_states[i]->Leave(0);
            m_flags &= ~bit;
        }
    }
    if (m_c44)
        m_states[what]->Enter(m_context);
    m_flags |= 1ULL << what;
    m_c40 = what;
    m_c46 = true;
}

// FUNCTION: 0x00167dc0
bool FlowsPaused()
{
    if (g_playerFlows[0].m_flags & PLAYERFLOW_FLAG_2000)
        return g_playerFlows[0].m_c18;
    return (g_playerFlows[1].m_flags & PLAYERFLOW_FLAG_2000) ? g_playerFlows[1].m_c18 : true;
}

// FUNCTION: 0x00167df0
int NoFlowActive()
{
    if (!g_playerFlows[0].m_c47 && !g_playerFlows[1].m_c47)
        return 1;
    return 0;
}

// Distance the racer has covered, in game units: through the current split, plus the laps done.
static inline float RaceDistance(CRaceProgress *p)
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *splits = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = splits[p->split - 1].distance;
    float len = splits[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * len + start;
    int lapsDone = *(int *)((char *)p + 0x350);
    return (float)(lapsDone + 1) * splits[g_raceState.numSplits - 1].distance + (p->splitFrac * len + start);
}

// FUNCTION: 0x00167e10
// How far the flow's racer is through the race, in percent: the distance within the current split
// plus, for a circuit, the laps already completed.
float CPlayerFlow::ProgressPercent()
{
    CRaceProgress *p = &g_entitySlots[m_racer].obj->racer->progress;
    return RaceDistance(p) * 0.01f;   // game loads 0x3A7ED8; referencing it made the final link differ (p576)
}

// Placeholder names for the split-screen mode switch.
struct CModeObject { char pad[4]; };
#define g_activeMode IN_OBJECT(g_game, 0x2e1d0, CModeObject **)  // 0x004D5370
#define g_splitMode IN_OBJECT(g_game, 0x2d5f8, CModeObject *)  // 0x004D4798
#define g_score0 IN_OBJECT(g_world, 0x129d48, int *)  // 0x00738748
#define g_score1 IN_OBJECT(g_world, 0x12ad98, int *)  // 0x00739798

// FUNCTION: 0x00167ec0
// Tells the two flows which player leads in split-screen (flow 0 gets message 0xC alone otherwise).
void NotifyLeader()
{
    if (g_activeMode && g_activeMode == &g_splitMode) {
        int lead = g_score0 <= g_score1;
        ((CStateMachine *)&g_playerFlows[lead])->Notify(0xC, 0);
        ((CStateMachine *)&g_playerFlows[lead != 1])->Notify(0xE, 0);
        g_graphicsManager.SetView(lead);    // 0x2F380 (this=EDI, lead on the stack, ret 4)
        return;
    }
    ((CStateMachine *)&g_playerFlows[0])->Notify(0xC, 0);
}

extern int g_47A100;                    // 0x0047A100 camera mode (2/3 = the flow camera runs)
extern int g_replayCameraBase;  // 0x0047A134
#define g_47A134 IN_OBJECT(g_replayCameraBase, 0, int *)  // 0x0047A134 g_replayCameraBase
extern int g_47A10C, g_47A110, g_47A0D4;
extern int g_raceCamStep;               // 0x0047A12C 0 intro clip, 1 after clip, 2 done, 3 idle

// I01 state installed by 0x15900 at owner+0x218 (vtable 0x3A94F8).
class C_vt_003A94F8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;                     // +0x18
};

extern const CStateEntry g_flowStateTable[];    // 0x003A1C68
extern CB3World g_world;                  // 0x0060EA00

// FUNCTION: 0x00168260
void C_vt_003A94F8::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        return;
    case STATEMSG_UPDATE:
        if (g_47A100 == 2 || g_47A100 == 3)
            ((CPlayerFlow *)context)->m_camera.Update();
        return;
    case STATEMSG_ENTER:
        m_prevId = ((CState *)a)->m_id;
        return;
    }
}

// FUNCTION: 0x001673e0
// Sets up a player flow for record `index` and enters its default state (this=ECX, index=EAX).
void CPlayerFlow::Setup(int index)
{
    m_index = index;
    m_c28 = 0.0f;
    CStateMachine::Init((int)this, g_flowStateTable, (CStateClock *)&g_world);
    ((CFlowPartState *)&m_part)->Init(this);
    m_c44 = false;
    m_padC45 = 0;
    m_c47 = false;
    m_flags = 0;
    if (m_index == 0) {
        g_47A134 = 0;
        g_47A10C = 0;
        g_47A110 = 0;
        g_47A0D4 = 1;
        g_raceCamStep = 0;
    }
    ((CFlowCameraTrack *)&m_camera)->flow = this;
    ChangeState(this, 0xBA38E6DC828A38A1ui64, 0);
}

// The flow's context object at +0x250 (placeholder interface; only slots 1 and 3 are called here).
class CFlowContext
{
public:
    virtual void v0();
    virtual void Release();             // +0x04
    virtual void v2();
    virtual void Stop();                // +0x0C
};

// CStateMachine::FindState (0x1B4260) written out: CPlayerFlow_Stop has the table walk expanded.
static inline CState *FlowFindState(CStateMachine *sm, CgsID id)
{
    for (const CStateEntry *e = sm->m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(sm) + e->m_offset);
    }
    return 0;
}

// FUNCTION: 0x00167aa0
// Stops the flow (CB3World::Release, per player): leaves every live sub-state, releases the sub-states and
// the context, clears the flags and goes back to the default state (f=ESI).
void CPlayerFlow_Stop(CPlayerFlow *f)
{
    for (int i = 0; i < kPlayerFlowNumStates; i++) {
        unsigned __int64 bit = (unsigned __int64)1 << i;
        if (f->m_flags & bit) {
            if (f->m_c44)
                f->m_states[i]->Leave(0);
            f->m_flags &= ~bit;
        }
    }
    CFlowContext *ctx = (CFlowContext *)f->m_context;
    ctx->Stop();
    for (int i = 0; i < kPlayerFlowNumStates; i++)
        f->m_states[i]->v1();
    ctx->Release();
    f->m_c44 = false;
    f->m_flags = 0;
    // The game expands the state lookup here (0x167B54), unlike ChangeState's call to FindState 0x1B4260.
    CState *next = FlowFindState(f, 0xBA38E6DC828A38A1ui64);
    if (f->m_current != next) {
        f->OnLeave(next, 0);
        CState *prev = f->m_current;
        f->m_current = next;
        if (f->m_clock) {
            f->m_enterTime = f->m_clock->m_time;
            if (next)
                next->m_enterTime = f->m_clock->m_time;
        }
        f->OnEnter(prev, 0);
    }
}

#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_statusTable.mode
#include "core/vec4.h"
#include <string.h>

// The race camera data block (0x47A134 points at it; a CLock-managed buffer): the intro clip's camera
// points, then the two .kfs clip buffers and the camera tuning block.
struct CRaceCamData
{
    int           m_count;            // +0x0 intro clip points
    char          pad04[0xC];
    CVec4         m_points[0x32];     // +0x10
    int           m_introClip[400];   // +0x330 Data\Intro.kfs clip
    char          pad970[0x10];
    int           m_afterClip[2000];  // +0x980 Data\After.kfs clip (+4 count, +0x14 points stride 0x20)
    char          pad28C0[0xB0];
    int           m_2970, m_2974;     // +0x2970
    char          pad2978[0x1A8];
    int           m_2B20, m_2B24;     // +0x2B20
    char          pad2B28[0x108];
    char          m_tuning[4];        // +0x2C30 camera tuning (InitCamTuning)
};
#define g_raceCamData IN_OBJECT(g_replayCameraBase, 0, CRaceCamData **)  // 0x0047A134 (= g_47A134 / g_replayCameraBase)
extern CKfsLoad      g_raceKfsLoad;   // 0x0047A0D0
extern bool          g_raceAfterClip; // 0x0047A130 the after clip loaded
extern bool          g_raceCam47A131; // 0x0047A131
extern bool          g_replayCamera;  // 0x0047A132 the intro clip loaded

// esc65: the body below holds a CVec4 (and esp): called directly from it, InitCamTuning 0x160B90 took EBX away
// from CValueRegistry::Register 0x1AEDB0 below it in the final link (esc57). A wrapper with no aligned object.
static __forceinline void LoadRaceFlow_InitCamTuning(char *tuning) { InitCamTuning(tuning); }

// FUNCTION: 0x00167220
// The race camera load step (polled by EntityMgr_LoadStep): takes the camera data block, then loads the
// intro clip (Data\Intro.kfs) and the after clip (Data\After.kfs). Returns true when there is nothing to do.
bool EntityMgr_LoadRaceFlow()
{
    if (!g_raceCamData) {
        CRaceCamData *d = (CRaceCamData *)g_statusTable.m_rec054.TryAcquire(g_statusTable.mode);
        g_raceCamData = d;
        if (!d)
            return false;
        memset(d->m_afterClip, 0, sizeof(d->m_afterClip));
        memset(d->m_introClip, 0, sizeof(d->m_introClip));
        d->m_2970 = 0;
        d->m_2974 = 0;
        d->m_2B20 = 0;
        d->m_2B24 = 0;
        LoadRaceFlow_InitCamTuning(d->m_tuning);
    }
    switch (g_raceCamStep) {
    case 0: {
        int r = KfsLoadStep(&g_raceKfsLoad, g_raceCamData->m_introClip, 1);
        if (r == 0) {
            g_replayCamera = false;
            g_raceCamStep = 1;
        } else if (r == 2) {
            g_replayCamera = true;
            g_raceCamStep = 1;
        }
        return false;
    }
    case 1: {
        int r = KfsLoadStep(&g_raceKfsLoad, g_raceCamData->m_afterClip, 3);
        if (r == 0) {
            g_raceAfterClip = false;
            g_raceCamStep = 2;
            return false;
        }
        if (r != 2)
            return false;
        CRaceCamData *d = g_raceCamData;
        d->m_count = d->m_afterClip[1];
        int i = 0;
        if (d->m_count > 0) {
            CVec4 *dst = d->m_points;
            const float *src = (const float *)&d->m_afterClip[6];   // the clip's points (y): +0x18, stride 0x20
            do {
                CVec4 p;
                p.x = src[-1];
                p.y = src[0];
                p.z = src[1];
                *dst = p;
                i++;
                src += 8;
                dst++;
            } while (i < d->m_count);
        }
        memset(d->m_afterClip, 0, sizeof(d->m_afterClip));
        g_raceAfterClip = true;
        g_raceCamStep = 2;
        return false;
    }
    case 2:
        g_raceCamStep = 3;
        g_raceCam47A131 = false;
        return true;
    }
    return true;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_47A0D4;                                            // 0x0047a0d4
int g_47A10C;                                            // 0x0047a10c
int g_47A100;                                            // 0x0047a100
// ==== end datadefs ====

// A flow state (vtable 0x003AA0D8): remembers the state to return to and answers a few notifications.
class C_vt_003AA0D8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;                     // +0x18
};

// FUNCTION: 0x00168170
void C_vt_003AA0D8::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        m_prevId = ((CState *)a)->m_id;
        ((CPlayerFlow *)context)->Func_167CE0(0);
        return;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 7:
            ((CStateMachine *)context)->Notify(13, 0);
            return;
        case 13:
            ((CStateMachine *)context)->SetState(m_prevId, 0);
            return;
        case 15:
            m_prevId = 0xBA38E6DCF8C737FFui64;
            return;
        case 17:
            m_prevId = 0xBA38E6DCA6D42A7Fui64;
            return;
        case 24:
            ((CPlayerFlow *)context)->m_f9 = true;
            ((CPlayerFlow *)context)->m_c8 = 0.0f;
            return;
        }
        return;
    }
}

// (Round 72 held this behind B3_MVP_R72 for a CB3HUD::Update widget-walk fault, m_next == 1. Round 76: the
// fault does not reproduce on the current tree with this body linked in (mvploop76 r1-r6: 6 crashes, write
// watchpoints on every registered widget's m_next stayed silent), so the gate is gone.)
#include "camera/flowblend.h"           // C_vt_003AA118::Start 0x15B690

// The racing state of a player flow (vtable 0x003A9510, installed by 0x15900 at owner+0x200). Its
// notifications move the flow into the crash / takedown / finish presentation states (CStateMachine::SetState
// with the state ids below); as a trap the flow stayed in the race state at a crash and the crash HUD's
// reason bar never faded in (mvploop72).
class C_vt_003A9510 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

template <class T> static inline T &FlowAt(int base, int off) { return *(T *)((char *)base + off); }

// Re-arms the flow's part state (CPlayerFlow+0x18): clears its counters and clocks and marks it live (+0x33).
static inline void FlowPartArm(CPlayerFlowPart *part)
{
    int p = (int)part;
    FlowAt<int>(p, 0x20) = 0;
    FlowAt<int>(p, 0x2C) = 0;
    FlowAt<char>(p, 0x30) = 0;
    FlowAt<char>(p, 0x31) = 0;
    FlowAt<float>(p, 0x18) = 0.0f;
    FlowAt<float>(p, 0x1C) = 0.0f;
    part->m_33 = true;
}

// FUNCTION: 0x00167f50
void C_vt_003A9510::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    CStateMachine *sm = (CStateMachine *)context;
    switch (msg) {
    case STATEMSG_ENTER:
        FlowPartArm(&flow->m_part);
        g_flowRecords[flow->m_index].Begin((CFlowCar *)b);
        return;
    case STATEMSG_UPDATE:
        if (FlowAt<char>(context, 0x4B))
            ((CFlowPartState *)&flow->m_part)->Update(g_raceFrameTime);
        return;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0xE:
            sm->SetState(0xBA38E6DC828A38A1ui64, 0);
            return;
        case 0x11:
            sm->SetState(0xBA38E6DCA6D42A7Fui64, 0);
            return;
        case 0x12:
            sm->SetState(0xBA38E7C8878337FFui64, 0);
            return;
        case 0x14:
            sm->SetState(0xBA38E82B9CC11F7Fui64, 0);
            return;
        case 0x16:
            sm->SetState(0xBA38E63A96099FBFui64, b);
            return;
        case 0xC:
            if (g_raceAfterClip) {
                flow->Func_167CE0(0xD);
                flow->m_part.Reset();
            }
            return;
        case 0xF:
            sm->SetState(0xBA38E6DCF8C737FFui64, b);
            return;
        case 0x19:
            ((CFlowPartState *)&flow->m_part)->Start(true);
            return;
        case 6:
            ((C_vt_003AA118 *)((char *)context + 0x500))->Start(0, 1);
            return;
        }
        return;
    case STATEMSG_LEAVE:
        FlowAt<int>(context, 0xC20) = 0;
        FlowAt<int>(context, 0xC24) = 0;
        flow->m_part.Reset();
        g_flowRecords[flow->m_index].Clear();
        return;
    }
}

#include "game/raceobj.h"       // g_paused (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)

#define g_audio4D53AC IN_OBJECT(g_game, 0x2e20c, int *)  // 0x004D53AC (frame count of the last step)
extern char *g_flow47A134;      // 0x0047A134 (record table: per key +0x990 time, +0x9A4 flags, stride 0x20)
extern bool  g_flow47A105;      // 0x0047A105

// Link-only (RULES p572, esc227): CPlayerFlow::Tick 0x167940 increments +0xC38 in memory after storing
// g_flow47A105 (a store LTCG must assume may alias the flow object); the harness escapes both globals
// (harness_escape_tick), in the final link LTCG kept +0xC38 in a register. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeFlowTick[] = { &g_flow47A105, &g_audio4D53AC };

// Views of the virtual calls Tick makes (the shared headers don't declare these slots yet).
struct CFlowStateTickView { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
                            virtual void Tick(void *context, float dt); };          // slot 4 (+0x10)
struct CFlowContextView   { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
                            virtual void Tick(float dt); };                         // slot 4 (+0x10)
struct CFlowMessageView   { virtual void OnMessage(int msg, int context, int a, int b); };   // slot 0
// The record table g_flow47A134 points at (the race camera data block): the keys at +0x990.
struct CFlowKeyTable { char pad[0x990]; CCamKey m_keys[1]; };

// FUNCTION: 0x00167940
// Per-frame update while the sub-states are live: ticks every sub-state whose bit is set in m_flags (states 0 and
// 0xE get the global frame time), sends message 4 to the current state, ticks the context object, steps the
// record table cursor (+0xC38) and advances the two clocks unless paused.
void CPlayerFlow::Tick(float dt)
{
    char *p = (char *)this;
    if (!m_c44)
        return;
    for (int i = 0; i < kPlayerFlowNumStates; i++) {
        if (m_flags & ((unsigned __int64)1 << i)) {
            if (i == 0xE || i == 0)
                ((CFlowStateTickView *)m_states[i])->Tick(m_context, g_timeStep);
            else
                ((CFlowStateTickView *)m_states[i])->Tick(m_context, dt);
        }
    }
    if (m_current)
        ((CFlowMessageView *)m_current)->OnMessage(4, CStateMachine::m_context, 0, 0);
    if (p[0xC45])
        *(float *)(p + 0x260) = 90.0f;
    ((CFlowContextView *)m_context)->Tick(dt);
    if (m_index == 0) {
        unsigned flags = ((CFlowKeyTable *)g_flow47A134)->m_keys[*(int *)(p + 0xC38)].flags;
        if ((flags & 0x80000000) == 0x80000000
            && m_c28 >= ((CFlowKeyTable *)g_flow47A134)->m_keys[*(int *)(p + 0xC38)].time) {
            unsigned mode = flags >> 10 & 3;
            if (mode == 1)
                g_flow47A105 = true;
            else if (mode == 2)
                g_flow47A105 = false;
            (*(int *)(p + 0xC38))++;
        }
    }
    if (g_paused) {
        *(float *)(p + 0xC2C) += (float)g_audio4D53AC * g_timeStep;
        m_c28 += dt;
    }
}

// mvploop20: the race start of a player flow. It was a trap, so m_c44 stayed 0 (Tick 0x167940 returned at once:
// no camera sub-state ever ran) and g_viewCamera.m_target (0x4D6268) kept the front end's car-show target: the
// race view never followed the car.
#include "camera/cameratuning.h"    // AcquireSlot 0x160690
#include "camera/players.h"         // C_vt_003A9514::Init 0x15BFF0
#include "cg1/viewcamera.h"         // CViewCamera::m_target

// Slot views for the virtual calls below (no bodies anywhere, so LTCG keeps the calls virtual: round 19 rule).
struct CMvpFlowContext                  // +0x250: slots 0, 2
{
    virtual void Start();
    virtual void v1();
    virtual void Begin();
    char         m_pad04[0x10 - 4];
    float        m_fov;                 // +0x10 (flow +0x260) 90 at the start and while m_c45 is set (Tick)
    char         m_pad14[0x40 - 0x14];
    CViewCamera *m_camera;              // +0x40 the view camera that follows this context

    void Attach(CViewCamera *camera)
    {
        camera->m_target = (CViewTarget *)this;
        m_camera = camera;
    }
};

#define g_raceRec737710 IN_OBJECT(g_world, 0x128d10, char (*)[])  // 0x00737710 per player records (stride 0x1050)
extern bool  g_flow47A104;              // 0x0047A104

static inline unsigned __int64 MvpRacerId(int racer)
{
    return *(unsigned __int64 *)&g_raceState.racers[racer]->progress.snapA;    // +0x1970 (a CgsID)
}

// Sub-states of the flow that follow one racer (placeholder views; the classes live in the camera TUs).
// The chase shots at CPlayerFlow+0x370 and +0x398 (0x28 bytes each).
struct CFlowChaseShot : CFlowState
{
    char            *m_08;              // +0x08 the racer's replay slot, +0x60
    unsigned __int64 m_id;              // +0x10
    char             m_pad18[8];
    int              m_racer;           // +0x20
    bool             m_24;
    bool             m_25;              // +0x25
    bool             m_26;              // +0x26 the second shot of the pair

    void Setup(int racer, bool second)
    {
        m_04 = false;
        m_racer = racer;
        m_id = MvpRacerId(racer);
        CReplaySlot *slot = AcquireSlot(m_id);
        m_25 = false;
        m_26 = second;
        m_08 = (char *)slot + 0x60;
    }
};

// The replay shots at +0x3C0, +0x4C0, +0x400, +0x440 and +0x480: kinds 0 and 1 read the racer's replay slot.
struct CFlowReplayShot : CFlowState
{
    char             m_pad08[4];
    char            *m_0c;              // +0x0C
    char             m_pad10[0x10];
    unsigned __int64 m_id;              // +0x20
    int              m_racer;           // +0x28
    int              m_kind;            // +0x2C

    void Setup(int racer, int kind)
    {
        m_racer = racer;
        m_id = MvpRacerId(racer);
        m_kind = kind;
        switch (kind) {
        case 0:
            m_0c = (char *)AcquireSlot(m_id) + 0x30;
            break;
        case 1:
            m_0c = (char *)AcquireSlot(m_id);
            break;
        default:
            m_0c = 0;
            break;
        }
    }
};

// The timer state at +0x920 (CFlowTimer's layout: owner at +0x160, a velocity at +0x150).
struct CFlowTimerState : CFlowState
{
    char         m_pad08[0x150 - 8];
    float        m_vel[3];              // +0x150
    char         m_pad15c[4];
    CPlayerFlow *m_owner;               // +0x160

    void Attach(CPlayerFlow *owner)
    {
        m_04 = false;
        m_owner = owner;
        m_vel[0] = 0.0f;
        m_vel[1] = 0.0f;
        m_vel[2] = 0.0f;
    }
};

// The state at +0x500.
struct CFlowOwnedState : CFlowState
{
    CPlayerFlow *m_owner;               // +0x08

    void Attach(CPlayerFlow *owner)
    {
        m_04 = false;
        m_owner = owner;
    }
};

// The state at +0xB60: the player's index.
struct CFlowIndexState : CFlowState
{
    char  m_pad08[0x14 - 8];
    int   m_index;                      // +0x14 (flow +0xB74)
};

// The state at +0xBD0: the player's race record (0x737710, stride 0x1050) and the camera data block's table at
// +0x2F70. CPlayerFlow::m_c18 / m_c19 are its +0x48 / +0x49.
struct CFlowKeyState : CFlowState
{
    char *m_table;                      // +0x08 (flow +0xBD8)
    char  m_pad0c[0x30 - 0x0C];
    char *m_record;                     // +0x30 (flow +0xC00)
    char  m_pad34[0x48 - 0x34];
    bool  m_48;                         // +0x48 (flow +0xC18)
    bool  m_49;                         // +0x49 (flow +0xC19)

    void Attach(int index, char *table)
    {
        m_record = g_raceRec737710 + index * 0x1050;
        m_04 = false;
        m_49 = false;
        m_table = table;
    }
};

// CPlayerFlow with its sub-states as members (merge item w27c: fold into include/race/playerflow.h). The members
// matter for matching: with the sub-states reached as `(char *)flow + offset` casts, LTCG cannot tell a sub-state's
// vtable load from a store to another member and orders them differently from the game.
struct CPlayerFlowMembers : CStateMachine
{
    char             m_pad18[0x50 - 0x18];
    CFlowCamera      m_camera;          // +0x50
    char             m_pad60[0x70 - 0x60];
    C_vt_003A9514    m_playerCam;       // +0x70  state 0
    char             m_pad70[0x250 - 0x70 - sizeof(C_vt_003A9514)];
    CMvpFlowContext  m_context;         // +0x250
    char             m_pad294[0x2A0 - 0x294];
    CFlowState      *m_states[kPlayerFlowNumStates];   // +0x2A0
    CFlowState       m_2f0;             // +0x2F0 state 1
    char             m_pad2F8[0x370 - 0x2F8];
    CFlowChaseShot   m_chaseA;          // +0x370 state 2
    CFlowChaseShot   m_chaseB;          // +0x398 state 3
    CFlowReplayShot  m_replay0;         // +0x3C0 state 5
    char             m_pad3F0[0x10];
    CFlowReplayShot  m_replay5;         // +0x400 state 17
    char             m_pad430[0x10];
    CFlowReplayShot  m_replay6;         // +0x440 state 18
    char             m_pad470[0x10];
    CFlowReplayShot  m_replay7;         // +0x480 state 19
    char             m_pad4B0[0x10];
    CFlowReplayShot  m_replay1;         // +0x4C0 state 4
    char             m_pad4F0[0x10];
    CFlowOwnedState  m_500;             // +0x500 state 15
    char             m_pad50C[0x520 - 0x50C];
    CFlowState       m_520;             // +0x520 state 16
    char             m_pad528[0x540 - 0x528];
    CFlowState       m_540;             // +0x540 state 6
    char             m_pad548[0x730 - 0x548];
    CFlowState       m_730;             // +0x730 state 7
    char             m_pad738[0x920 - 0x738];
    CFlowTimerState  m_timer;           // +0x920 state 10
    char             m_padA84[0xAB0 - 0xA84];
    CFlowState       m_ab0;             // +0xAB0 state 11
    char             m_padAB8[0xABC - 0xAB8];
    CFlowState       m_abc;             // +0xABC state 12
    char             m_padAC4[0xAD0 - 0xAC4];
    C_vt_003A9514    m_playerCam2;      // +0xAD0 state 14
    char             m_padAD0[0xB60 - 0xAD0 - sizeof(C_vt_003A9514)];
    CFlowIndexState  m_b60;             // +0xB60 state 8
    char             m_padB78[0xB90 - 0xB78];
    CFlowState       m_b90;             // +0xB90 state 9
    char             m_padB98[0xBD0 - 0xB98];
    CFlowKeyState    m_bd0;             // +0xBD0 state 13
    char             m_padC1C[0xC20 - 0xC1C];
    unsigned __int64 m_flags;           // +0xC20
    float            m_c28;             // +0xC28
    float            m_c2c;             // +0xC2C
    int              m_index;           // +0xC30
    int              m_racer;           // +0xC34
    int              m_c38;             // +0xC38 cursor into the record table's keys
    char             m_padC3C[4];
    int              m_c40;             // +0xC40
    bool             m_c44;             // +0xC44
    char             m_padC45;
    bool             m_c46;             // +0xC46
    bool             m_c47;             // +0xC47
    char             m_padC48[0xC50 - 0xC48];
};
typedef char CheckSize_CPlayerFlowMembers[sizeof(CPlayerFlowMembers) == 0xC50 ? 1 : -1];
typedef char CheckOfs_CPlayerFlowMembers[offsetof(CPlayerFlowMembers, m_bd0) == 0xBD0
                                         && offsetof(CPlayerFlowMembers, m_timer) == 0x920
                                         && offsetof(CPlayerFlowMembers, m_states) == 0x2A0 ? 1 : -1];

// Link-only, as g_linkEscapeFlowTick above: g_flow47A104 is the byte before g_flow47A105 (one object whose
// address the game takes). Unescaped, LTCG sinks its store in 0x1674B0 down to the first virtual call (f14).
__declspec(selectany) void *volatile g_linkEscapeFlowReset[] = { &g_flow47A104 };

// FUNCTION: 0x001674b0 (MATCH after f14's 39 -> 4 plus the bool return (`mov al,1`, coordinator merge). History: w27c 491 -> 39: rewritten from the p556 offset-table draft. The levers: the
// sub-states as MEMBERS of a flow struct (CPlayerFlowMembers), each set up by its own inline member (Setup / Attach)
// with the racer re-read from m_racer per call; the three pointer locals the game keeps in EDI/EBP/EBX/EAX for the
// state table; the table stores in the game's order; CurrentStateId() for the two id tests.
// f14 39 -> 4, three causes: (1) g_flow47A104 escaped (g_linkEscapeFlowReset): unescaped, LTCG proves it cannot
// alias the flow object and sinks its store to the first call (39 -> 31); (2) the virtual calls that follow a
// store are made on the member's address itself, `(&flow->m_ab0)->v0()`, `(&flow->m_context)->Start()` /
// `->Begin()`, not through a pointer variable (the MvpResetState(CFlowState *) inline helper, the `ctx` local):
// a vtable load through a pointer variable may alias the store before it and stays below it, through the member
// expression it is disjoint and the scheduler hoists it, sinking the store as the game does (31 -> 12; a
// reference parameter 31, a `(void *)` cast the same as the plain `&`); (3) m_states[8] is stored BEFORE
// m_states[17..19] in source (it is emitted last only because it is the store that sinks): the `lea` of m_b60 then
// sits before the [18] / [19] stores (12 -> 4; [17],[8],[18],[19] also 4, [17],[18],[8],[19] 10).
// Left (4): the game returns true (`mov al,1` before the last pop). With `bool` + `return true;` here and in the
// driver the function MATCHES (scratch build under build/, not applied: the declaration in
// src/debug/entitymgr.cpp:1777 and the stand-in in harness/debug/entitymgr.prepare.cpp:154 must change with it,
// merge item in docs/research/batches/f14.md).)
// Per-player race start (EntityMgr 0x1AA640 for each flow): clears the clocks, resets the sub-states, points the
// camera-shot requests at the player's racer, wires the sub-state table m_states[0..19], starts the camera context
// at +0x250 and makes it the view camera's target, then marks the sub-states live (+0xC44).
bool EntityMgr_ResetPlayerFlow(void *flowp)
{
    CPlayerFlowMembers *flow = (CPlayerFlowMembers *)flowp;
    flow->m_c2c = 0.0f;
    flow->m_c28 = 0.0f;
    flow->m_c38 = 0;
    g_flow47A104 = false;
    g_flow47A105 = false;
    flow->m_racer = g_raceState.racerPool[flow->m_index].progress.slot;
    // Slot 0 (reset) of each plain sub-state, called through the member's address so that it stays a
    // virtual call (`m_ab0.v0()` would be bound statically) without a pointer variable in between.
    (&flow->m_ab0)->v0();
    (&flow->m_abc)->v0();
    (&flow->m_2f0)->v0();
    (&flow->m_540)->v0();
    (&flow->m_730)->v0();
    (&flow->m_b90)->v0();
    (&flow->m_520)->v0();
    flow->m_timer.Attach((CPlayerFlow *)flow);
    flow->m_500.Attach((CPlayerFlow *)flow);
    flow->m_b60.m_index = flow->m_index;
    flow->m_bd0.Attach(flow->m_index, g_flow47A134 + 0x2F70);

    CFlowChaseShot *chaseA = &flow->m_chaseA;
    chaseA->Setup(flow->m_racer, false);
    CFlowChaseShot *chaseB = &flow->m_chaseB;
    chaseB->Setup(flow->m_racer, true);
    CFlowReplayShot *replay0 = &flow->m_replay0;
    replay0->Setup(flow->m_racer, 0);
    flow->m_replay1.Setup(flow->m_racer, 1);

    flow->m_playerCam.Init(flow->m_index, 0);
    flow->m_playerCam2.Init(flow->m_index, 1);

    flow->m_replay5.Setup(flow->m_racer, 5);
    flow->m_replay6.Setup(flow->m_racer, 6);
    CFlowReplayShot *replay7 = &flow->m_replay7;
    replay7->Setup(flow->m_racer, 7);

    // The sub-state table (in the game's store order).
    flow->m_states[1] = &flow->m_2f0;
    flow->m_states[15] = &flow->m_500;
    flow->m_states[16] = &flow->m_520;
    flow->m_states[5] = replay0;
    flow->m_states[4] = &flow->m_replay1;
    flow->m_states[3] = chaseB;
    flow->m_states[2] = chaseA;
    flow->m_states[0] = (CFlowState *)&flow->m_playerCam;
    flow->m_states[14] = (CFlowState *)&flow->m_playerCam2;
    flow->m_states[6] = &flow->m_540;
    flow->m_states[7] = &flow->m_730;
    flow->m_states[10] = &flow->m_timer;
    flow->m_states[11] = &flow->m_ab0;
    flow->m_states[12] = &flow->m_abc;
    flow->m_states[9] = &flow->m_b90;
    flow->m_states[13] = &flow->m_bd0;
    flow->m_states[8] = &flow->m_b60;   // emitted last: this store sinks below the vtable load of Start()
    flow->m_states[17] = &flow->m_replay5;
    flow->m_states[18] = &flow->m_replay6;
    flow->m_states[19] = replay7;

    CMvpFlowContext *ctx = &flow->m_context;
    (&flow->m_context)->Start();
    if (flow->m_index == 0)             // the context becomes the view camera's target (0x4D6268 / 0x4D6308)
        ctx->Attach(&g_viewCamera);
    else
        ctx->Attach(&g_viewCamera2);
    flow->m_context.m_fov = 90.0f;      // 0x3B1850
    (&flow->m_context)->Begin();
    flow->m_c46 = true;
    flow->m_c44 = true;
    if (CurrentStateId(flow) == 0xBA38E6DC828A38A1ui64)
        flow->Notify(0x17, 0);
    if (CurrentStateId(flow) == 0xBA38E63A96099FBFui64 && g_47A100 == 2)
        flow->m_camera.Start();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CStateEntry g_flowStateTable[12] = {        // 0x003A1C68
    { 0xBA38E6DC828A38A1ui64, 256 }, { 0xBA38E6DCF8C737FFui64, 288 }, { 0xBA38E8350DC6A797ui64, 312 },
    { 0xBA38E6DCA6D42A7Fui64, 344 }, { 0xBA38E7C8878337FFui64, 400 }, { 0xBA38E61539F397FFui64, 424 },
    { 0xBA38E5FB73BFF1FFui64, 456 }, { 0xBA38E82B9CC11F7Fui64, 480 }, { 0xBA38E5FB73BF9888ui64, 512 },
    { 0xBA38E63A96099FBFui64, 536 }, { 0xBA38E7E5A4EF2BBFui64, 568 }, { 0x0000000000000000ui64, 0 },
};
CKfsLoad g_raceKfsLoad;                                  // 0x0047A0D0
bool g_flow47A105;                                       // 0x0047A105
int g_47A110;                                            // 0x0047A110
int g_raceCamStep;                                       // 0x0047A12C
bool g_raceAfterClip;                                    // 0x0047A130
bool g_raceCam47A131;                                    // 0x0047A131
bool g_replayCamera;                                     // 0x0047A132
int g_replayCameraBase;                                  // 0x0047A134
// ==== end of data ====
