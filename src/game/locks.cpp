// Status locks and the status table's per-frame update (config/tu_split.csv tu 14,
// 0x18B30-0x19460). The table's virtual SetDone/GetValue follow in game_007/game_008.
#include "game/locks.h"
#include "game/statustable.h"
#include "gamemodes/savestate.h"
#include "frontend/menuflow.h"

extern CStateMachine g_saveFlowMaster;  // 0x003F9A30 (vtable 0x3AAE00)

static const CgsID kStateMasterSaving = 0x93D12267C53B0B63ui64;   // "MCMASTSAVING"
static const CgsID kStateSlaveSaving  = 0x93CB4D00E7330B63ui64;   // "MCSLAVSAVING"

// FUNCTION: 0x00018b30
// Matches with the CurrentStateId header inline (cg1/statemachine.h): the open-coded test compared
// memory with the constant instead of loading the id into ECX/EAX.
// Hands an in-progress save from the slave flow to the master flow, or starts the slave flow.
void SwitchSaveFlow()
{
    if (CurrentStateId(&g_saveFlow) == kStateSlaveSaving)
        g_saveFlowMaster.SetState(kStateMasterSaving, 1);
    else
        g_saveFlow.SetState(kStateSlaveSaving, 1);
}

// FUNCTION: 0x00018b90
// CStateMachine::Notify on the front-end flow, inlined.
void NotifyMenuFlow(int a, int b)
{
    if (g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, a, b);
}

// FUNCTION: 0x00018bb0 ?TryAcquire@CLock@@
// Free (busy 0) and not owned by someone else: take it and return its value; otherwise 0.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    // k2x: volatile (needed for a match): the lock word is shared with the loader. The whole-program link then takes the
    // call as a possible write to every escaping object, which ReceiveSnapshot 0x2AEA0 needs (2 -> 0 there).
    *(volatile int *)&busy = -1;
    return value;
}

static inline void CountDown(int &n)
{
    if (n > 0)
        n--;
}

// FUNCTION: 0x00018bd0
// Virtual (slot 2/3 of CStatusTable, game/statustable.h).
// Per-frame: run down every record's busy count, and the mode hold time.
void CStatusTable::Update()
{
    if (m_988 > 0 && --m_988 == 0)
        mode = -1;
    CountDown(r050.state);
    CountDown(r060.state);
    CountDown(r070[0].state);
    CountDown(r070[1].state);
    CountDown(r070[2].state);
    CountDown(r070[3].state);
    CountDown(r070[4].state);
    CountDown(r070[5].state);
    CountDown(r070[6].state);
    CountDown(r070[7].state);
    CountDown(r0f0.state);
    CountDown(r010.state);
    CountDown(r020.state);
    CountDown(r030.state);
    CountDown(r340.state);
    CountDown(r170.state);
    CountDown(r160.state);
    CountDown(r350.state);
    CountDown(r180[0].state);
    CountDown(r180[1].state);
    CountDown(r180[2].state);
    CountDown(r180[3].state);
    CountDown(r180[4].state);
    CountDown(r180[5].state);
    CountDown(r180[6].state);
    CountDown(r180[7].state);
    CountDown(r180[8].state);
    CountDown(r180[9].state);
    for (int i = 0; i < 18; i++)
        CountDown(r220[i].state);
    CountDown(r800.state);
    CountDown(r490.state);
    CountDown(r480.state);
    CountDown(r810.state);
    for (int i = 0; i < 19; i++)
        CountDown(r4a0[i].state);
    for (int i = 0; i < 35; i++)
        CountDown(r5d0[i].state);
    CountDown(state004);
    CountDown(r040.state);
    for (int i = 0; i < 12; i++) {
        CountDown(r360[i].state);
        CountDown(r820[i].state);
    }
    CountDown(r100[0].state);
    CountDown(r420[0].state);
    CountDown(r100[1].state);
    CountDown(r420[1].state);
    CountDown(r100[2].state);
    CountDown(r420[2].state);
    CountDown(r100[3].state);
    CountDown(r420[3].state);
    CountDown(r100[4].state);
    CountDown(r420[4].state);
    CountDown(r100[5].state);
    CountDown(r420[5].state);
    CountDown(r8e0[0].state);
    CountDown(r8e0[1].state);
    CountDown(r920.state);
    CountDown(r910.state);
    CountDown(r930.state);
    CountDown(r940.state);
    CountDown(r960.state);
    CountDown(r970.state);
    CountDown(r900.state);
    CountDown(r950.state);
}

// FUNCTION: 0x000190f0
bool CStatusTable::SetMode(int newMode)
{
    if (m_988 > 0)
        return false;
    if (mode != newMode)
        mode = newMode;
    return true;
}

static inline CLock &Lock(CStatusRec &r)
{
    return *(CLock *)&r.state;
}

// FUNCTION: 0x00019110
// Virtual (slot 2/3 of CStatusTable, game/statustable.h).
// The lock of the record SetDone (0x19460) would mark, tried with the mode as owner.
int CStatusTable::TryLock(int type, int index)
{
    switch (type) {
    case 0:
        return Lock(r050).TryAcquire(mode);
    case 1:
        if (mode == 0)
            return Lock(r8e0[index]).TryAcquire(mode);
        else if (mode == 2)
            return Lock(r420[index]).TryAcquire(mode);
        else
            return Lock(r100[index]).TryAcquire(mode);
    case 2:
        if (mode == 2)
            return Lock(r820[index]).TryAcquire(mode);
        else
            return Lock(r360[index]).TryAcquire(mode);
    case 3:
        if (mode == 0)
            return Lock(r910).TryAcquire(mode);
        else if (mode == 2)
            return Lock(r480).TryAcquire(mode);
        else
            return Lock(r160).TryAcquire(mode);
    case 5:
        if (mode == 0)
            return Lock(r930).TryAcquire(mode);
        else if (mode == 2)
            return Lock(r490).TryAcquire(mode);
        else
            return Lock(r170).TryAcquire(mode);
    case 6:
        if (mode == 2)
            return Lock(r4a0[index]).TryAcquire(mode);
        else
            return Lock(r180[index]).TryAcquire(mode);
    case 7:
        if (mode == 2)
            return Lock(r5d0[index]).TryAcquire(mode);
        else
            return Lock(r220[index]).TryAcquire(mode);
    case 8:
        return Lock(r060).TryAcquire(mode);
    case 9:
        if (mode == 2)
            return Lock(r800).TryAcquire(mode);
        else
            return Lock(r340).TryAcquire(mode);
    case 10:
        return Lock(r010).TryAcquire(mode);
    case 11:
        return Lock(r020).TryAcquire(mode);
    case 13:
        if (mode == 2)
            return Lock(r810).TryAcquire(mode);
        else
            return Lock(r350).TryAcquire(mode);
    case 12:
        return Lock(r030).TryAcquire(mode);
    case 14:
        return ((CLock *)&state004)->TryAcquire(mode);
    case 15:
        return Lock(r040).TryAcquire(mode);
    case 16:
        return Lock(r940).TryAcquire(mode);
    case 17:
        return Lock(r960).TryAcquire(mode);
    case 18:
        return Lock(r970).TryAcquire(mode);
    case 19:
        return Lock(r900).TryAcquire(mode);
    case 20:
        return Lock(r950).TryAcquire(mode);
    case 21:
        return Lock(r070[index]).TryAcquire(mode);
    case 22:
        return Lock(r0f0).TryAcquire(mode);
    }
    return 0;
}
