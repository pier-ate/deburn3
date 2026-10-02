// Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
// online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
// gamemodes_009 (0x3A9280), gamemodes_011 (0x3A9EA0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modec.h"
#include "game/raceobj.h"

// FUNCTION: 0x00028940
bool C_vt_003A9EA0::Slot63()
{
    if (m_state == 9)
        return true;
    return false;
}

// FUNCTION: 0x00028950
bool C_vt_003AA240::V01()
{
    m_state = 1;
    g_race2E1F0 = 2;
    for (int i = 0; i < 6; i++)
        m_64[i] = 100.0f;
    m_7c = 0;
    m_80 = 0;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_4c[0] = 0;
    m_4c[1] = 0;
    m_5c = false;
    m_5d = false;
    m_05 = true;
    m_selected = -1;
    return true;
}

// FUNCTION: 0x00028e30
void CModeCStated::OnQuit()
{
    Func_29BF0();
    m_state = 6;
}

// FUNCTION: 0x00028fd0
void C_vt_003AA240::V30(CRacer *racer)
{
    if (!racer->progress.retired)
        racer->progress.retired = true;
}

// FUNCTION: 0x000297e0
int C_vt_003AA240::V10()
{
    return 9;
}

// FUNCTION: 0x000297f0
int C_vt_003AA240::Slot11()
{
    return 5;
}

// FUNCTION: 0x00029800
// ICF'd body of every `return true` override (slots 1, 35, 38-40, 42, 44-46, 48 of sixteen modes).
bool ModeReturnTrue()
{
    return true;
}

// FUNCTION: 0x00029810
// Boost drain: nothing while the racer has finished.
void C_vt_003AA240::DrainBoost(CRacer *racer, int unused, int reason)
{
    if (!racer->progress.finished)
        CGameMode::DrainBoost(racer, unused, reason);
}

// FUNCTION: 0x00029b20
int CNetSession::GetHostId()
{
    if (m_isHost)
        return m_hostPlayerId;
    return m_lobby.GetHostPlayerId();
}

// FUNCTION: 0x00029b40
void CModeCOnline::ResetState()
{
    m_54 = -1.0f;
    m_58 = -1.0f;
    m_04 = false;
    m_50 = false;
    m_51 = false;
    m_slot[0] = -1;
    for (int i = 0; i < 8; i++) {
        m_slot[i + 1] = -1;
        g_playerOrder[i] = (unsigned char)i;
        g_playerScore[i] = 0;
    }
    m_48 = false;
    m_49 = false;
    m_4a = false;
    m_05 = false;
}

// FUNCTION: 0x00029d10
void CModeCOnline::V19(CCarEntity *car)
{
    void *effect = RacerEffect(car->m_racer);
    if (effect)
        Func_17ACE0(effect);
}

// FUNCTION: 0x0002a040
void CModeCOnline::V28()
{
    g_netSession.Func_FCE80(1);
}

// FUNCTION: 0x0002a050
void CModeCStated::V51()
{
    ResetState();
}

// FUNCTION: 0x0002a140
bool CModeCOnline::Func_2A140()
{
    m_54 = g_timeNow;
    g_netSession.Func_FCE80(1);
    return true;
}

// FUNCTION: 0x0002a160
void CModeCOnline::Func_2A160()
{
    m_51 = false;
    g_netSession.Func_FCE80(1);
}

// FUNCTION: 0x0002b0c0
// Default of slot 33 (shared by six modes): accept.
bool CGameMode::V33(int)
{
    return true;
}

// FUNCTION: 0x0002b0d0
void CModeCStated::V50(int selected, unsigned char flags)
{
    if (flags & 1) {
        m_selected = selected;
        m_5c = true;
    }
    if (flags & 2) {
        m_selected = -1;
        m_5d = true;
    }
    if (flags & 4) {
        m_selected = -1;
        m_5c = false;
    }
}

// FUNCTION: 0x0002b330
// qsort-style comparator: descending key, then descending tie-breaker.
int CompareRankEntries(const SRankEntry *a, const SRankEntry *b)
{
    if (a->m_key < b->m_key)
        return 1;
    else if (a->m_key > b->m_key)
        return -1;
    else if (a->m_tie < b->m_tie)
        return -1;
    else
        return a->m_tie > b->m_tie ? 1 : 0;
}

// FUNCTION: 0x0002b5c0
void C_vt_003A98A0::V00()
{
    m_state = 0;
    ResetState();
    m_60 = 0;
    m_64 = 0;
}

// FUNCTION: 0x0002bc30
void C_vt_003A98A0::V05()
{
    m_state = 0;
    V00();
}

// FUNCTION: 0x0002bc90
// Slot 8 of most modes: whether the mode is armed.
bool CGameMode::V08()
{
    return m_04;
}

// FUNCTION: 0x0002bca0
int C_vt_003A98A0::V10()
{
    return 11;
}

// FUNCTION: 0x0002bf70
void CModeCOnline::GetQueryValue(int, const CModeQuery *query, int *out)
{
    *out = query->m_98;
}

// FUNCTION: 0x0002bf90
void C_vt_003A98A0::ClearFlags()
{
    m_11c = false;
    m_11d = false;
    m_11e = false;
    m_11f = false;
    m_120 = false;
    m_121 = false;
    for (int i = 0; i < 8; i++) {
        m_f4[i] = -1;
        m_114[i] = false;
    }
}

// FUNCTION: 0x0002bfe0
// A racer's result arrives: forward it to the opponent's progress and remember its value per slot.
void CModeCOnline::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    m_4c[racer->progress.opponent->progress.slot] = RacerPoints(racer->progress.opponent);
}

// FUNCTION: 0x0002be10
bool C_vt_003A98A0::V09()
{
    m_state = 6;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0x14, 0);
    m_04 = false;
    return true;
}

// FUNCTION: 0x0002be40
bool C_vt_003A98A0::V33(int)
{
    m_11c = true;
    return false;
}

// FUNCTION: 0x0002be50
void C_vt_003A98A0::V50(int selected, unsigned char flags)
{
    if (flags & 1) {
        m_selected = selected;
        m_5c = true;
    }
    if (flags & 2) {
        m_selected = -1;
        m_5d = true;
    }
    if (flags & 4) {
        m_selected = -1;
        m_5c = false;
    }
    if (flags & 8)
        m_11f = true;
}

// FUNCTION: 0x0002be90
void C_vt_003A98A0::V49(int, int id)
{
    for (int i = 0; i < 8; i++) {
        if (m_f4[i] == id)
            break;
        if (m_f4[i] == -1) {
            m_f4[i] = id;
            m_114[i] = true;
        }
    }
}

// FUNCTION: 0x0002bed0
void C_vt_003A98A0::V51()
{
    m_6c = 0;
    m_70 = 0;
    ResetState();
}

// FUNCTION: 0x0002c020
void C_vt_003A98A0::V32(int, int selected)
{
    switch (m_state) {
    case 3:
        m_state = 4;
        break;
    case 4:
        if (g_netSession.Func_FD660())
            m_state = 3;
        break;
    }
    m_51 = false;
    if (selected != m_selected)
        m_5c = false;
}
