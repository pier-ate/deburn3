// The online race (CB3OnlineCompCrashLogic): its state machine (m_state) from the start line to the results and the way back to the lobby
// or on to the next event. Net session 0x572980.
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
#include "core/inobject.h"
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include "audio/musicplayer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "cg1/statemachine.h"
#include "gamemodes/gamemode.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants46(float r) { return r * krStartCountdown; }

struct CFrontEndRequest;
extern class CB3MenuFlowFSM g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;

// The online pad record's short at +0x42 (g_onlinePlayers[active], stride 0x188), cleared on entry to the
// "front end ready" state of the online state machines.
static __forceinline void ClearOnlinePadShort()
{
    *(short *)((char *)&g_onlinePlayers[g_onlineActivePlayer] + 0x42) = 0;
}

// FUNCTION: 0x00027d20
// Closes the front end's current screen, if one is up.
bool CFeFade::CloseScreen()
{
    if (m_screen) {
        Reset();
        return true;
    }
    return false;
}

// FUNCTION: 0x00027d40
void CModeCRun::V00()
{
    m_state = 0;
    ResetState();
}

// FUNCTION: 0x00027d50
// The mode starts: clears the per-race flags, enters state 1 and tells player flow 0 (0xF).
bool CB3OnlineCompCrashLogic::V01()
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

// FUNCTION: 0x00027de0
// The mode's state machine (per frame): the online flow of 0x3A9280. States: 0 start, 1 music up, 2 net
// clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready, 9 saved block, 10 owner tells the
// guests, 11 wait for every guest, 12 lap check, 13 wait again, 15 leave, 16 load the next screen, 17 done.
// The loops' player count `n` must stay read once.
void CB3OnlineCompCrashLogic::V02()
{
    g_netSession.Func_FCE80(0);
    if (m_state == 17)
        return;
    if (m_70)
        m_state = 15;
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
            if (!g_noFrontEndReturn) {
                int out;
                GetQueryValue(g_netSession.m_localPlayerId, (const CModeQuery *)&g_block73B8A0, &out);
                ModeIface(this).Slot59(out);
            }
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
        if (UpdateOnlineCrashResults()) {
            m_73 = true;
            m_state = 9;
        }
        break;
    case 9:
        if (Func_2AB80())
            m_state = 10;
        break;
    case 10: {
        int n = g_netSession.m_numPlayers;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p)
                ((CNetMsgCarEvent *)((char *)p + 0x1640))->Post(8);
        }
        m_state = 11;
        break;
    }
    case 11: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_6f || all)
            m_state = g_netSession.IsGameOwner() ? 12 : 14;
        break;
    }
    case 12:
        if (m_4a) {
            CLink *cur = g_game.current;   // must stay read before the V62 call
            int lap = V62();
            if (lap < cur->GetLapCount()) {
                int n = g_netSession.m_numPlayers;
                for (int i = 0; i < n; i++) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p)
                        ((CNetMsgCarEvent *)((char *)p + 0x1640))->Post(0x10);
                }
                m_state = 13;
            }
        }
        break;
    case 13: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_71 || all)
            m_state = 15;
        break;
    }
    case 16:
        g_game.Set2f0(&g_frontEnd);
        g_frontEndFlow.SetState(kFrontEndReturnState2, 0);
        break;
    case 15:
        g_netSession.Func_FCB90();
        g_feFade.CloseScreen();
        g_netSession.Func_FE410();
        g_netSession.Func_FE4D0(false);
        g_eventRequest.Start();
        m_state = 17;
        break;
    }
}

// FUNCTION: 0x000281c0
void CModeCStates::V04()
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

// FUNCTION: 0x00028240
void CModeCRun::V05()
{
    m_state = 0;
    V00();
}

// FUNCTION: 0x00028250
void CB3OnlineCompCrashLogic::OnQuit()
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
void CB3OnlineCompCrashLogic::V50(int selected, unsigned char flags)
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
void CB3OnlineCompCrashLogic::V49(int, int)
{
    m_71 = true;
}

// FUNCTION: 0x00028300
void CB3OnlineCompCrashLogic::V51()
{
    m_64 = 0;
    m_68 = 0;
    ResetState();
}

// FUNCTION: 0x00028310
// True when this player may end the session: connected (or in a game), the host or the game's
// owner, and either the lap target is reached or the mode is in its finish states (12, 13, 15).
bool CB3OnlineCompCrashLogic::V52()
{
    if (LobbyIface().IsConnected() || g_5A3759) {
        if (IsSessionHost(&LobbyIface())) {
            if (V62() >= g_game.current->GetLapCount())
                return true;
            if (m_state >= 12 && (m_state <= 13 || m_state == 15))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x000283a0
void CB3OnlineCompCrashLogic::V32(int, int selected)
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

// FUNCTION: 0x00028440
// Slot 63.
bool CB3OnlineCompCrashLogic::Slot63()
{
    if (m_state == 8)
        return true;
    return false;
}
