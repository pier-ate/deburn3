// Race flow: per-player state machine helpers (config/tu_split.csv tu 450, 0x166F80-0x1682A0).
#include "race/playerflow.h"
#include "game/racers.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "core/conv.h"
#include "app/racetask.h"

// TODO(merge): CRaceObj +0x2E210 (include/game/raceobj.h).
extern float         g_raceFrameTime;   // 0x004D53B0
extern bool          g_camFlag1;        // 0x004D53BD
extern bool          g_camFlag2;        // 0x004D53BE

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

// FUNCTION: 0x00167040  (NONMATCHING: game keeps index in EBP and key pointer in ECX (cur/next computed once); ours uses ESI only; tried one shape)
// Steps the track: advances the time and enters the next key once it is reached (this=EAX).
void CFlowCamera::Update()
{
    CFlowCameraTrack *self = (CFlowCameraTrack *)this;
    if (mode == 3)
        return;
    int cur = self->index;
    if (!active)
        self->now = g_raceFrameTime + self->now;
    else if (mode == 0)
        self->now = self->flow->ProgressPercent();
    else
        self->now = self->flow->m_c28;
    CCamKey *keys = self->Keys();
    CCamKey *next = &keys[cur + 1];
    if ((next->flags & 0x80000000) == 0x80000000 && self->now >= next->time) {
        if (self->pending || (keys[cur].flags & 0xF0) == 0) {
            self->flow->m_ab8 = next;
            self->flow->Func_167CE0(0xB);
            self->pending = false;
        }
        self->index++;
        if (active) {
            unsigned int event = (self->Keys()[self->index].flags >> 8) & 3;
            if (event == 1)
                g_camFlag1 = true;
            else if (event == 2)
                g_camFlag2 = true;
        }
        if (mode == 1 && (self->Keys()[self->index].flags & 0xC00) == 0x800)
            self->flow->m_c47 = false;
        self->Advance();
    }
}

// FUNCTION: 0x00167150  (NONMATCHING: same logic, flags byte/keys pointer land in ECX/EDX swapped and len computed after the validity test; not iterated)
// Starts the move into the next key when the current one asks for it (this=EDI).
bool CFlowCameraTrack::Advance()
{
    CCamKey *cur = &Keys()[index];
    if (cur->flags & 0xF0) {
        CCamKey *next = cur + 1;
        float len;
        if ((next->flags & 0x80000000) != 0x80000000 || (len = next->time - cur->time) < 0.0f)
            return false;
        flow->m_ab8 = cur;
        flow->m_ac4 = &Keys()[index + 1];
        flow->Func_167CE0(0xB);
        flow->m_c46 = false;
        flow->m_timer.Start(active ? 0 : 2, 0xB, len, 0xC, (Keys()[index].flags & 0xF0) != 0x10);
    }
    return true;
}

// FUNCTION: 0x00167be0 ?Shutdown@CPlayerFlow@@
// A one-instruction thunk: the flow's Shutdown override only calls the base.
void CPlayerFlow::Shutdown()
{
    CStateMachine::Shutdown();
}

// FUNCTION: 0x00167bf0  (NONMATCHING: identical code, but the game lays the shared 'return ok' block last, after the early return-false block; tried: early-return form, else-return form)
// Whether the flow can go on: not while flags 0x10/0x20 are set, and, with flag 0x400, not once
// either timer is within 0.2 of its end.
bool CPlayerFlow::CanContinue()
{
    unsigned __int64 flags = m_flags;
    if (!(flags & 0x10) && !(flags & 0x20)) {
        bool ok = true;
        if (flags & PLAYERFLOW_FLAG_400) {
            float margin = 0.2f;
            if (m_timer.i170 == 5 || m_timer.i170 == 4) {
                if (m_timer.Elapsed() < margin)
                    ok = false;
            }
            if (m_timer.i174 == 5 || m_timer.i174 == 4) {
                if (m_timer.f168 - m_timer.Elapsed() < margin)
                    return false;
            }
        }
        return ok;
    }
    return false;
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
    return RaceDistance(p) * 0.01f;
}

// Placeholder names for the split-screen mode switch.
struct CModeObject { char pad[4]; };
extern CModeObject *g_activeMode;       // 0x004D5370
extern CModeObject  g_splitMode;        // 0x004D4798
extern int g_score0;                    // 0x00738748
extern int g_score1;                    // 0x00739798
struct CSplitView
{
    char  pad[0x10];
    void Apply(int lead);               // 0x0002F380 (this=EDI, lead on the stack, ret 4)
};
extern CSplitView g_splitView;          // 0x004D6170

// FUNCTION: 0x00167ec0
// Tells the two flows which player leads in split-screen (flow 0 gets message 0xC alone otherwise).
void NotifyLeader()
{
    if (g_activeMode && g_activeMode == &g_splitMode) {
        int lead = g_score0 <= g_score1;
        ((CStateMachine *)&g_playerFlows[lead])->Notify(0xC, 0);
        ((CStateMachine *)&g_playerFlows[lead != 1])->Notify(0xE, 0);
        g_splitView.Apply(lead);
        return;
    }
    ((CStateMachine *)&g_playerFlows[0])->Notify(0xC, 0);
}

extern int g_47A100;                    // 0x0047A100 camera mode (2/3 = the flow camera runs)
extern int g_47A134;                    // 0x0047A134 g_replayCameraBase
extern int g_47A10C, g_47A110, g_47A0D4, g_47A12C;

// I01 state installed by 0x15900 at owner+0x218 (vtable 0x3A94F8).
class C_vt_003A94F8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;                     // +0x18
};

extern const CStateEntry g_flowStateTable[];    // 0x003A1C68
extern CEntityMgr g_entityMgr;                  // 0x0060EA00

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
    CStateMachine::Init((int)this, g_flowStateTable, (CStateClock *)&g_entityMgr);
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
        g_47A12C = 0;
    }
    ((CFlowCameraTrack *)&m_camera)->flow = this;
    ChangeState(this, 0xBA38E6DC828A38A1ui64, 0);
}

#ifdef B3_MVP   // the harness driver has no stand-ins for the lock/clip loader/tuning callees
#include "game/locks.h"
#include "camera/cameratuning.h"
#include "audio/musicstream.h"  // g_localOwnerId
#include <string.h>

// The race camera data block (0x47A134 points at it; a CLock-managed buffer): the intro clip's camera
// points, then the two .kfs clip buffers and the camera tuning block.
struct CRaceCamPoint { float x, y, z, w; };
struct CRaceCamData
{
    int           m_count;            // +0x0 intro clip points
    char          pad04[0xC];
    CRaceCamPoint m_points[0x32];     // +0x10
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
extern CRaceCamData *g_raceCamData;   // 0x0047A134 (= g_47A134 / g_replayCameraBase)
extern CLock         g_raceCamLock;   // 0x003F9D14
extern CKfsLoad      g_raceKfsLoad;   // 0x0047A0D0
extern int           g_raceCamStep;   // 0x0047A12C 0 intro clip, 1 after clip, 2 done, 3 idle
extern bool          g_raceAfterClip; // 0x0047A130 the after clip loaded
extern bool          g_raceCam47A131; // 0x0047A131
extern bool          g_replayCamera;  // 0x0047A132 the intro clip loaded

// The flow's context object at +0x250 (placeholder interface; only slots 1 and 3 are called here).
class CFlowContext
{
public:
    virtual void v0();
    virtual void Release();             // +0x04
    virtual void v2();
    virtual void Stop();                // +0x0C
};

// FUNCTION: 0x00167aa0 (NONMATCHING MVP draft from the disassembly; this=ESI; not tried for a match)
// Stops the flow (CB3World::Release, per player): leaves every live sub-state, releases the sub-states and
// the context, clears the flags and goes back to the default state.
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
    ChangeState(f, 0xBA38E6DC828A38A1ui64, 0);
}

// FUNCTION: 0x00167220 (NONMATCHING MVP draft from the disassembly; not tried for a match)
// The race camera load step (polled by EntityMgr_LoadStep): takes the camera data block, then loads the
// intro clip (Data\Intro.kfs) and the after clip (Data\After.kfs). Returns true when there is nothing to do.
bool EntityMgr_LoadRaceFlow()
{
    if (!g_raceCamData) {
        CRaceCamData *d = (CRaceCamData *)g_raceCamLock.TryAcquire(g_localOwnerId);
        g_raceCamData = d;
        if (!d)
            return false;
        memset(d->m_afterClip, 0, sizeof(d->m_afterClip));
        memset(d->m_introClip, 0, sizeof(d->m_introClip));
        d->m_2970 = 0;
        d->m_2974 = 0;
        d->m_2B20 = 0;
        d->m_2B24 = 0;
        InitCamTuning(d->m_tuning);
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
        const float *src = (const float *)&d->m_afterClip[6];
        for (int i = 0; i < d->m_count; i++, src += 8) {
            CRaceCamPoint p;
            p.x = src[-1];
            p.y = src[0];
            p.z = src[1];
            d->m_points[i] = p;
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
#endif // B3_MVP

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

#ifdef B3_MVP
#include "game/raceobj.h"       // g_paused (0x4A4B90)
#include "game/input.h"         // g_timeStep (0x4AE1FC)

extern int   g_audio4D53AC;     // 0x004D53AC (frame count of the last step)
extern char *g_flow47A134;      // 0x0047A134 (record table: per key +0x990 time, +0x9A4 flags, stride 0x20)
extern bool  g_flow47A105;      // 0x0047A105

// Views of the virtual calls Tick makes (the shared headers don't declare these slots yet).
struct CFlowStateTickView { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
                            virtual void Tick(void *context, float dt); };          // slot 4 (+0x10)
struct CFlowContextView   { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
                            virtual void Tick(float dt); };                         // slot 4 (+0x10)
struct CFlowMessageView   { virtual void OnMessage(int msg, int context, int a, int b); };   // slot 0

// FUNCTION: 0x00167940 (NONMATCHING MVP draft from the disassembly; this=ESI, dt on the stack, ret 4; not tried for a match)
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
            float t = (i == 0xE || i == 0) ? g_timeStep : dt;
            ((CFlowStateTickView *)m_states[i])->Tick(m_context, t);
        }
    }
    if (m_current)
        ((CFlowMessageView *)m_current)->OnMessage(4, CStateMachine::m_context, 0, 0);
    if (p[0xC45])
        *(float *)(p + 0x260) = 90.0f;
    ((CFlowContextView *)m_context)->Tick(dt);
    if (m_index == 0) {
        int &key = *(int *)(p + 0xC38);
        char *rec = g_flow47A134 + key * 0x20;
        unsigned flags = *(unsigned *)(rec + 0x9A4);
        if ((flags & 0x80000000) && m_c28 >= *(float *)(rec + 0x990)) {
            unsigned mode = flags >> 10 & 3;
            if (mode == 1)
                g_flow47A105 = true;
            else if (mode == 2)
                g_flow47A105 = false;
            key++;
        }
    }
    if (g_paused) {
        *(float *)(p + 0xC2C) += (float)g_audio4D53AC * g_timeStep;
        m_c28 += dt;
    }
}
#endif
