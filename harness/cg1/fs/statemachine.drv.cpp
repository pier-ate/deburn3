// Harness driver for src/cg1/fs/statemachine.cpp.
#include "cg1/statemachine.h"

// 0x15570: slot 2, shared by every F03 vtable (owned by the game-object TU).
void CStateMachine::Update()
{
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, m_context, 0, 0);
}

// 0x146E0 (owned by src/app): the only direct caller of FindState besides the derived Inits.
void CStateMachine::SetState(CgsID id, int arg)
{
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

class CTestState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

int g_sink;
void CTestState::OnMessage(int msg, int context, int a, int b)
{
    g_sink += msg + context + a + b;
}

// An owner like 0x567170: two states and a derived Init that tail-jumps to the base (0x64470).
class CTestOwner : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);
    CTestState m_a;
    CTestState m_b;
    int        m_extra;
};

void CTestOwner::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    m_extra = 0;
    CStateMachine::Init(context, table, clock);
}

// A static owner like 0x22660: base Init followed by FindState (this in EBX).
class CTestOwner2 : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);
    CTestState m_a;
};

void CTestOwner2::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
    m_current = FindState(0x889D607F93D12267ui64);
}

CStateEntry g_table[3] = {
    { 0x94413FC178615E97ui64, 0x18 },
    { 0x94413FC035B0F871ui64, 0x30 },
    { 0, 0 },
};
CStateClock g_clock;
CTestOwner  g_owner;
CTestOwner2 g_owner2;

extern "C" __declspec(dllexport) void HarnessEntry(CStateMachine *sm, int i)
{
    g_owner.CStateMachine::Init(i, g_table, &g_clock);      // 0x15CB9: direct thiscall
    g_owner2.Init(i, g_table, &g_clock);
    sm->Init(i, g_table, &g_clock);
    sm->Shutdown();
    sm->Update();
    sm->Notify(i, 1);
    g_owner.SetState(0x94413FC178615E97ui64, 0);
    g_owner.SetState(0x94413FC035B0F871ui64, i);
    sm->SetState(0x94413FC035B0F871ui64, 1);
}
