// Group C mode 0x3A9EA0: its overrides 0x28450-0x28900 (config/tu_split.csv tu 43). The sibling
// of 0x3A9280 (gamemodes_009) with another set of flags; slots 0, 4, 5 are shared with it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"

const float krStartCountdown = 30.0f;

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include "audio/musicplayer.h"
#include "app/racetask.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "gamemodes/gamemode.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"

// Online lobby/race bookkeeping shared by the three state machines (0x27DE0, 0x284E0, 0x2B690).
// The online pad record's short at +0x42 (g_onlinePlayers[active], stride 0x188) is cleared on entry to state 7.
static __forceinline void ClearOnlinePadShort()
{
    *(short *)((char *)&g_onlinePlayers[g_onlineActivePlayer] + 0x42) = 0;
}

// FUNCTION: 0x00028450
// (formerly not matching: formerly not matching only the schedule of the two global stores around the Notify argument pushes; same as 0x27D50)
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

// FUNCTION: 0x000284e0
// f13b 125 -> MATCH: the player count read once into a local in both loops (as 0x27DE0); the "hoisted
// constants" of the old note were a consequence (EBX free function-wide), not a source difference.
// The mode's state machine (per frame): the online flow of a group C race. States: 0 start, 1 music up,
// 2 wait for the net clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready,
// 8 saved block, 10 owner tells the guests, 11 wait for every guest, 12 leave, 13 done.
void C_vt_003A9EA0::V02()
{
    g_netSession.Func_FCE80(0);
    if (m_state == 13)
        return;
    if (m_6f)
        m_state = 12;
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        g_musicPlayer.SetModeOol(4);
        if (Func_2A060(true, true))
            m_state = 2;
        break;
    case 2:
        if (Func_2A140()) {
            Func_2A160();
            m_state = g_netSession.IsGameOwner() ? 3 : 4;
        }
        break;
    case 3:
        if (Func_2A180(this))
            m_state = 5;
        break;
    case 4:
        if (Func_2A440(this))
            m_state = 5;
        break;
    case 5:
        Func_2A580();
        break;
    case 6:
        g_musicPlayer.SetModeOol(5);
        if (m_6c) {
            if (m_6d)
                g_raceState.racerPool[0].Retire(6);
        } else if (g_hudHidden) {
            m_6c = true;
        }
        if (Func_2A5D0()) {
            if (g_73B8A8 == 1) {
                CStateMachine &flow = g_playerFlows[0];
                flow.Notify(0x12, 0);
                *((char *)&g_raceState.racerPool[0] + 0x27D9) = 1;
            }
            ReturnToFrontEndIfNeeded();
            m_state = 7;
        } else {
            Func_2B2B0();
        }
        break;
    case 7:
        ClearOnlinePadShort();
        if (Func_2A720()) {
            m_72 = true;
            m_state = 8;
        }
        break;
    case 8:
        if (Func_2AB80())
            m_state = 10;
        break;
    case 10:
        if (g_netSession.IsGameOwner() && m_4a) {
            int n = g_netSession.m_numPlayers;
            for (int i = 0; i < n; i++) {
                CNetPlayer *p = g_netSession.m_players[i];
                if (p)
                    ((CNetMsgCarEvent *)((char *)p + 0x1640))->Post(8);
            }
            m_state = 11;
        }
        break;
    case 11: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_70 || all)
            m_state = 12;
        break;
    }
    case 12:
        g_netSession.Func_FCB90();
        g_feFade.CloseScreen();
        g_netSession.Func_FE410();
        g_netSession.Func_FE4D0(false);
        g_eventRequest.Start();
        m_state = 13;
        break;
    }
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

// FUNCTION: 0x000287f0
// Marks which local player's id was reported.
bool C_vt_003A9EA0::V33(int id)
{
    int i = 0;
    CLocalSlot *a = i < g_localCountA ? &g_localSlotA + i : 0;
    CLocalSlot *b = i < g_localCountB ? &g_localSlotB + i : 0;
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

// FUNCTION: 0x000288a0
bool C_vt_003A9EA0::V52()
{
    if (LobbyIface().IsConnected() || g_5A3759) {
        if (IsSessionHost(&LobbyIface()) && m_state >= 10 && m_state <= 12)
            return true;
    }
    return false;
}

// ---- gamemodes_012.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x00028900
// Slot 27 of 0x3A9280, 0x3A98A0 and 0x3A9EA0; tail-calls the base (0x241E0).
void CGameModeC::ResetForRace()
{
    for (int i = 0; i < g_raceState.numRacers; i++)
        g_raceState.racers[i]->progress.startTimer = krStartCountdown;
    CB3GameMode::ResetForRace();
}

// FUNCTION: 0x00028940
bool C_vt_003A9EA0::Slot63()
{
    if (m_state == 9)
        return true;
    return false;
}
