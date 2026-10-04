// Group C mode 0x3A9280, part 1: its virtual overrides 0x27D40-0x28440 (config/tu_split.csv tu 41).
// This is the online race flow (net session 0x572980): a state machine in m_state (0..0x11).
#include "core/hconst.h"                // H1 H2 H3 H5 H4 H6 H7
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "gamemodes/modec.h"
#include "game/raceobj.h"

// FUNCTION: 0x00027d20
// Closes the front end's current screen, if one is up.
bool CFeObject::CloseScreen()
{
    if (m_screen) {
        Reset();
        return true;
    }
    return false;
}

// FUNCTION: 0x00027d40
void C_vt_003A9280::V00()
{
    m_state = 0;
    ResetState();
}

// FUNCTION: 0x00028240
void C_vt_003A9280::V05()
{
    m_state = 0;
    V00();                              // tail call through slot 0
}

// FUNCTION: 0x00027d50 (NONMATCHING only the schedule of the two global stores around the Notify argument pushes; tried: m_73 earlier, base reference, pointer local)
// The mode starts: clears the per-race flags, enters state 1 and tells player flow 0 (0xF).
bool C_vt_003A9280::V01()
{
    m_6d = false;
    m_6e = false;
    m_6c = false;
    m_6f = false;
    m_70 = false;
    m_71 = false;
    m_state = 1;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_race2E1F0 = 2;
    g_752D80 = true;
    m_73 = false;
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

// FUNCTION: 0x000281c0
void C_vt_003A9280::V04()
{
    m_state = 0;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_race2E1F0 = 1;
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    V00();
}

// FUNCTION: 0x00028250
void C_vt_003A9280::OnQuit()
{
    Func_29BF0();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->Func_1002F0();
    }
    g_netSession.ResetSlots();
    m_state = 6;
    m_64++;
}

// FUNCTION: 0x000282a0
// Request flags: 1 select, 2 deselect + mark, 4 clear, 8/0x10/0x20 set the 0x6F/0x70/0x72 flags.
void C_vt_003A9280::V50(int selected, unsigned char flags)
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
        m_70 = true;
    if (flags & 0x20)
        m_72 = true;
}

// FUNCTION: 0x000282f0
void C_vt_003A9280::V49(int, int)
{
    m_71 = true;
}

// FUNCTION: 0x00028300
void C_vt_003A9280::V51()
{
    m_64 = 0;
    m_68 = 0;
    ResetState();
}

// FUNCTION: 0x00028310 (NONMATCHING block layout: the game keeps the lobby-owner path inline and the host-id compare out of line; tried: nested, bool ok, conditional)
// True when this player may end the session: connected (or in a game), the host or the game's
// owner, and either the lap target is reached or the mode is in its finish states (12, 13, 15).
bool C_vt_003A9280::V52()
{
    if (LobbyIface().IsConnected() || g_5A3759) {
        if (g_5A375A) {
            if (!LobbyIface().IsGameOwner())
                return false;
        } else if (g_netSession.m_hostPlayerId != g_netSession.m_localPlayerId) {
            return false;
        }
        int laps = g_race.current->GetLapCount();
        if (V62() >= laps)
            return true;
        if (m_state >= 12 && (m_state <= 13 || m_state == 15))
            return true;
    }
    return false;
}

// FUNCTION: 0x000283a0
void C_vt_003A9280::V32(int, int selected)
{
    switch (m_state) {
    case 3:
        m_state = 4;
        break;
    case 4:
        if (g_netSession.IsGameOwner())
            m_state = 3;
        break;
    case 12:
        m_state = 14;
        break;
    case 14:
        if (g_netSession.IsGameOwner())
            m_state = 12;
        break;
    default:
        break;
    }
    m_51 = false;
    if (selected != m_selected)
        m_5c = false;
}
