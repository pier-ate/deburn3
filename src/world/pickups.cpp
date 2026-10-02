// Pickups and environment state changes (config/tu_split.csv tu 487, 0x18B250-0x18BF70,
// .CRT$XCU segment 468). 0x18B250 (the 2.5 KB state machine) is not decompiled.
// Placeholder names.
#include "world/worldenv.h"
#include "game/statustable.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_worldTime

extern CStatusTable g_statusTable;      // 0x003F9CC0

static inline void ClearTimer(CEnvTimer *t)
{
    t->m_04 = 0;
    t->m_00 = 0;
    t->m_08 = 0;
    t->m_0C = false;
}

// FUNCTION: 0x0018bc90
// Per-frame update: the slots get the world time, the channels the racer count.
void CWorldEnv::Update()
{
    if (!Data())
        return;
    int numRacers = g_raceState.numRacers;
    float b = 20.0f;
    float a = 20.0f;
    float time = g_worldTime;
    for (int i = 0; i < m_numSlots; i++)
        m_slots[i].Update(time);
    // Two counters set through a pointer (direct member stores let the next load move above them).
    int *counts = &Field428();
    counts[0] = 4;
    counts[1] = 4;
    for (int i = 0; i < Data()->m_numChannels; i++)
        m_channels[i].Update(&b, &a, numRacers);
}

// FUNCTION: 0x0018bd60 ?Shutdown@CWorldEnv@@
// Once both halves have finished, clear everything and release the environment's lock.
void CWorldEnv::Shutdown()
{
    if (!m_589 || !m_58A)
        return;
    m_560 = 0;
    m_mode = 0x18;
    m_589 = false;
    m_58A = false;
    g_pickupState[0] = 0;
    g_pickupState[4] = 0;
    g_pickupState[1] = 0;
    g_pickupState[2] = 0;
    g_pickupState[8] = 0;
    g_pickupState[3] = 0;
    g_pickupState[5] = 0;
    g_pickupState[6] = 0;
    g_pickupState[9] = 0;
    g_pickupState[7] = 0;
    m_370[0] = 0;
    m_370[1] = 0;
    m_370[2] = 0;
    m_370[3] = 0;
    m_370[4] = 0;
    m_370[5] = 0;
    for (int i = 0; i < 4; i++)
        ClearTimer(&m_timers[i]);
    for (int i = 0; i < 12; i++) {
        m_pairs[i].m_04 = 0;
        m_pairs[i].m_00 = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_slots[i].m_00 = 0;
        m_slots[i].m_08 = 0;
        m_slots[i].m_09 = 0;
        m_slots[i].m_0A = -1;
    }
    for (int i = 0; i < 5; i++)
        m_channels[i].m_60 = 0;
    if (g_statusTable.mode == kStatusDone)
        g_statusTable.r800.state = kStatusDone;
    else
        g_statusTable.r340.state = kStatusDone;
}

// FUNCTION: 0x0018bed0 ?Configure@CWorldEnv@@
void CWorldEnv::Configure(int kind, int value, bool flag)
{
    m_580 = value;
    m_58B = flag;
    switch (kind) {
    case 0:
        m_kind = 1;
        return;
    case 1:
        m_kind = 4;
        return;
    case 2:
        m_kind = 3;
        return;
    case 3:
        m_kind = 2;
        return;
    case 4:
        m_kind = 5;
        return;
    default:
        m_kind = 0;
        return;
    }
}

// FUNCTION: 0x0018bf50 ?IsIdle@CWorldEnv@@
bool CWorldEnv::IsIdle()
{
    switch (m_file->Poll()) {
    case 1:
        return true;
    default:
        return false;
    }
}
