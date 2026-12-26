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
    if (m_modeHold > 0 && --m_modeHold == 0)
        mode = -1;
    CountDown(m_rec054.busy);
    CountDown(m_rec064.busy);
    CountDown(m_rec074[0].busy);
    CountDown(m_rec074[1].busy);
    CountDown(m_rec074[2].busy);
    CountDown(m_rec074[3].busy);
    CountDown(m_rec074[4].busy);
    CountDown(m_rec074[5].busy);
    CountDown(m_rec074[6].busy);
    CountDown(m_rec074[7].busy);
    CountDown(m_rec074[8].busy);
    CountDown(m_rec014.busy);
    CountDown(m_rec024.busy);
    CountDown(m_rec034.busy);
    CountDown(m_rec344.busy);
    CountDown(m_rec174.busy);
    CountDown(m_rec164.busy);
    CountDown(m_rec354.busy);
    CountDown(m_rec184[0].busy);
    CountDown(m_rec184[1].busy);
    CountDown(m_rec184[2].busy);
    CountDown(m_rec184[3].busy);
    CountDown(m_rec184[4].busy);
    CountDown(m_rec184[5].busy);
    CountDown(m_rec184[6].busy);
    CountDown(m_rec184[7].busy);
    CountDown(m_rec184[8].busy);
    CountDown(m_rec184[9].busy);
    for (int i = 0; i < 18; i++)
        CountDown(m_rec224[i].busy);
    CountDown(m_rec804.busy);
    CountDown(m_rec494.busy);
    CountDown(m_rec484.busy);
    CountDown(m_rec814.busy);
    for (int i = 0; i < 19; i++)
        CountDown(m_rec4a4[i].busy);
    for (int i = 0; i < 35; i++)
        CountDown(m_rec5d4[i].busy);
    CountDown(m_rec004.busy);
    CountDown(m_rec044.busy);
    for (int i = 0; i < 12; i++) {
        CountDown(m_rec364[i].busy);
        CountDown(m_rec824[i].busy);
    }
    CountDown(m_rec104[0].busy);
    CountDown(m_rec424[0].busy);
    CountDown(m_rec104[1].busy);
    CountDown(m_rec424[1].busy);
    CountDown(m_rec104[2].busy);
    CountDown(m_rec424[2].busy);
    CountDown(m_rec104[3].busy);
    CountDown(m_rec424[3].busy);
    CountDown(m_rec104[4].busy);
    CountDown(m_rec424[4].busy);
    CountDown(m_rec104[5].busy);
    CountDown(m_rec424[5].busy);
    CountDown(m_rec8e4[0].busy);
    CountDown(m_rec8e4[1].busy);
    CountDown(m_rec924.busy);
    CountDown(m_rec914.busy);
    CountDown(m_rec934.busy);
    CountDown(m_rec944.busy);
    CountDown(m_rec964.busy);
    CountDown(m_rec974.busy);
    CountDown(m_rec904.busy);
    CountDown(m_rec954.busy);
}

// FUNCTION: 0x000190f0
bool CStatusTable::SetMode(int newMode)
{
    if (m_modeHold > 0)
        return false;
    if (mode != newMode)
        mode = newMode;
    return true;
}

// FUNCTION: 0x00019110
// Virtual (slot 2/3 of CStatusTable, game/statustable.h).
// The lock of the record SetDone (0x19460) would mark, tried with the mode as owner.
int CStatusTable::TryLock(int type, int index)
{
    switch (type) {
    case 0:
        return m_rec054.TryAcquire(mode);
    case 1:
        if (mode == 0)
            return m_rec8e4[index].TryAcquire(mode);
        else if (mode == 2)
            return m_rec424[index].TryAcquire(mode);
        else
            return m_rec104[index].TryAcquire(mode);
    case 2:
        if (mode == 2)
            return m_rec824[index].TryAcquire(mode);
        else
            return m_rec364[index].TryAcquire(mode);
    case 3:
        if (mode == 0)
            return m_rec914.TryAcquire(mode);
        else if (mode == 2)
            return m_rec484.TryAcquire(mode);
        else
            return m_rec164.TryAcquire(mode);
    case 5:
        if (mode == 0)
            return m_rec934.TryAcquire(mode);
        else if (mode == 2)
            return m_rec494.TryAcquire(mode);
        else
            return m_rec174.TryAcquire(mode);
    case 6:
        if (mode == 2)
            return m_rec4a4[index].TryAcquire(mode);
        else
            return m_rec184[index].TryAcquire(mode);
    case 7:
        if (mode == 2)
            return m_rec5d4[index].TryAcquire(mode);
        else
            return m_rec224[index].TryAcquire(mode);
    case 8:
        return m_rec064.TryAcquire(mode);
    case 9:
        if (mode == 2)
            return m_rec804.TryAcquire(mode);
        else
            return m_rec344.TryAcquire(mode);
    case 10:
        return m_rec014.TryAcquire(mode);
    case 11:
        return m_rec024.TryAcquire(mode);
    case 13:
        if (mode == 2)
            return m_rec814.TryAcquire(mode);
        else
            return m_rec354.TryAcquire(mode);
    case 12:
        return m_rec034.TryAcquire(mode);
    case 14:
        return ((CLock *)&m_rec004.busy)->TryAcquire(mode);
    case 15:
        return m_rec044.TryAcquire(mode);
    case 16:
        return m_rec944.TryAcquire(mode);
    case 17:
        return m_rec964.TryAcquire(mode);
    case 18:
        return m_rec974.TryAcquire(mode);
    case 19:
        return m_rec904.TryAcquire(mode);
    case 20:
        return m_rec954.TryAcquire(mode);
    case 21:
        return m_rec074[index].TryAcquire(mode);
    case 22:
        return m_rec074[8].TryAcquire(mode);
    }
    return 0;
}
