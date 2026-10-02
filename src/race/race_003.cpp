// Race flow: per-player state machine helpers (config/tu_split.csv tu 450, 0x166F80-0x1682A0).
#include "race/playerflow.h"
#include "game/racers.h"
#include "vehicle/entitytable.h"

// TODO(merge): CRaceObj +0x2E210 (include/game/raceobj.h).
extern float         g_raceFrameTime;   // 0x004D53B0
extern bool          g_camFlag1;        // 0x004D53BD
extern bool          g_camFlag2;        // 0x004D53BE

// FUNCTION: 0x00166f80  (NONMATCHING: identical code except the key count is kept in EAX instead of EDX in the scan loop setup; tried: guard shapes, active/else layout)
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
        if (time > 0) {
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
