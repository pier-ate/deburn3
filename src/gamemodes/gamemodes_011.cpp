// Group C mode 0x3A9EA0: its overrides 0x28450-0x28900 (config/tu_split.csv tu 43). The sibling
// of 0x3A9280 (gamemodes_009) with another set of flags; slots 0, 4, 5 are shared with it.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modec.h"
#include "game/raceobj.h"

// FUNCTION: 0x00028450 (NONMATCHING only the schedule of the two global stores around the Notify argument pushes; same as 0x27D50)
bool C_vt_003A9EA0::V01()
{
    m_6c = false;
    m_6d = false;
    m_6e = false;
    m_6f = false;
    m_70 = false;
    m_state = 1;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_race2E1F0 = 2;
    g_752D80 = true;
    m_72 = false;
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

// FUNCTION: 0x000287a0
void C_vt_003A9EA0::OnQuit()
{
    Func_29BF0();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->Func_1002F0();
    }
    g_netSession.ResetSlots();
    m_state = 6;
}

// FUNCTION: 0x000287f0 (NONMATCHING the game evaluates the two masked pointers in another register order; tried: inline, b-first, < 1)
// Marks which local player's id was reported.
bool C_vt_003A9EA0::V33(int id)
{
    CLocalSlot *a = g_localCountA > 0 ? &g_localSlotA : 0;
    CLocalSlot *b = g_localCountB > 0 ? &g_localSlotB : 0;
    if (a->m_id == id)
        m_6d = true;
    if (b->m_id == id)
        m_6e = true;
    return false;
}

// FUNCTION: 0x00028840
void C_vt_003A9EA0::V49(int, int)
{
    m_70 = true;
}

// FUNCTION: 0x00028850
void C_vt_003A9EA0::V50(int selected, unsigned char flags)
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
        m_6f = true;
    if (flags & 0x10)
        m_71 = true;
}

// FUNCTION: 0x00028890
void C_vt_003A9EA0::V51()
{
    m_64 = 0;
    ResetState();
}

// FUNCTION: 0x000288a0 (NONMATCHING block layout; same as 0x28310)
bool C_vt_003A9EA0::V52()
{
    if (LobbyIface().IsConnected() || g_5A3759) {
        if (!g_5A375A) {
            if (g_netSession.m_hostPlayerId != g_netSession.m_localPlayerId)
                return false;
        } else {
            if (!LobbyIface().IsGameOwner())
                return false;
        }
        if (m_state >= 10 && m_state <= 12)
            return true;
    }
    return false;
}
