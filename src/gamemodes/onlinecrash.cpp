// An online race mode (CB3OnlineCoOpCrashLogic), like the one in onlinecrashtour.cpp but for a single event: after the results it goes back
// to the lobby.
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
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include "audio/musicplayer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"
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
bool CB3OnlineCoOpCrashLogic::Prepare()
{
    m_hudWasHidden = false;
    m_clearUpRequested = false;
    m_6e = false;
    m_guestsReady = false;
    m_restartOrdered = false;
    m_state = 1;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_frameTimerMode = 2;
    g_crashSceneActive = true;
    m_72 = false;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_numCrashes[0] = 0;
    m_numCrashes[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x000284e0
// The mode's state machine (per frame). The loops' player count `n` must stay read once, as in 0x27DE0. States: 0 start, 1 music up,
// 2 wait for the net clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready,
// 8 saved block, 10 owner tells the guests, 11 wait for every guest, 12 leave, 13 done.
void CB3OnlineCoOpCrashLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    if (m_state == 13)
        return;
    if (m_guestsReady)
        m_state = 12;
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        g_musicPlayer.SetModeOol(4);
        if (UpdateLaunch(true, true))
            m_state = 2;
        break;
    case 2:
        if (UpdateStartWait()) {
            BeginCountdownSync();
            m_state = g_netSession.IsGameOwner() ? 3 : 4;
        }
        break;
    case 3:
        if (UpdateWaitInitCountdownHost(this))
            m_state = 5;
        break;
    case 4:
        if (UpdateWaitInitCountdownClient(this))
            m_state = 5;
        break;
    case 5:
        UpdateWaitCountdown();
        break;
    case 6:
        g_musicPlayer.SetModeOol(5);
        if (m_hudWasHidden) {
            if (m_clearUpRequested)
                g_raceState.racerPool[0].Retire(6);
        } else if (g_hudHidden) {
            m_hudWasHidden = true;
        }
        if (UpdateRacing()) {
            if (g_localFinishState == 1) {
                CStateMachine &flow = g_playerFlows[0];
                flow.Notify(0x12, 0);
                *((char *)&g_raceState.racerPool[0] + 0x27D9) = 1;
            }
            ReturnToFrontEndIfNeeded();
            m_state = 7;
        } else {
            QuitIfRequested();
        }
        break;
    case 7:
        ClearOnlinePadShort();
        if (UpdateSendResults()) {
            m_72 = true;
            m_state = 8;
        }
        break;
    case 8:
        if (UpdateSyncResults())
            m_state = 10;
        break;
    case 10:
        if (g_netSession.IsGameOwner() && m_secondContinuePressed) {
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
        if (m_restartOrdered || all)
            m_state = 12;
        break;
    }
    case 12:
        g_netSession.PrepareSyncTime();
        g_feFade.CloseScreen();
        g_netSession.ResetNetworkTime();
        g_netSession.ClearPendingMessages(false);
        g_eventRequest.Start();
        m_state = 13;
        break;
    }
}

// FUNCTION: 0x000287a0
void CB3OnlineCoOpCrashLogic::OnQuit()
{
    LeaveMode();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->ClearPendingMessages();
    }
    g_netSession.ResetSlots();
    m_state = 6;
}

// FUNCTION: 0x000287f0
// Marks which local player's id was reported.
bool CModeCStates::ClearUpCrash(int id)
{
    int i = 0;
    CLocalSlot *a = i < g_localCountA ? &g_localSlotA + i : 0;
    CLocalSlot *b = i < g_localCountB ? &g_localSlotB + i : 0;
    if (a->m_id == id)
        m_clearUpRequested = true;
    if (b->m_id == id)
        m_6e = true;
    return false;
}

// FUNCTION: 0x00028840
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageDelivered(int, int)
{
    m_restartOrdered = true;
}

// FUNCTION: 0x00028850
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageArrived(int selected, unsigned char flags)
{
    if (flags & 1) {
        m_statusPlayer = selected;
        m_statusArrived = true;
    }
    if (flags & 2) {
        m_statusPlayer = -1;
        m_quitRequested = true;
    }
    if (flags & 4) {
        m_statusPlayer = -1;
        m_statusArrived = false;
    }
    if (flags & 8)
        m_guestsReady = true;
    if (flags & 0x10)
        m_messageDelivered = true;
}

// FUNCTION: 0x00028890
void CB3OnlineCoOpCrashLogic::LeaveLobby()
{
    m_numRoundsPlayed = 0;
    ResetState();
}

// FUNCTION: 0x000288a0
bool CB3OnlineCoOpCrashLogic::AllowRestartButton()
{
    if (LobbyIface().IsConnected() || g_modeOnlineStage) {
        if (IsSessionHost(&LobbyIface()) && m_state >= 10 && m_state <= 12)
            return true;
    }
    return false;
}

// FUNCTION: 0x00028900
// Slot 27 of 0x3A9280, 0x3A98A0 and 0x3A9EA0; the base's is 0x241E0.
void CModeCRacing::OnWorldPrepared()
{
    for (int i = 0; i < g_raceState.numRacers; i++)
        g_raceState.racers[i]->progress.startTimer = krStartCountdown;
    CB3StageLogic::OnWorldPrepared();
}

// FUNCTION: 0x00028940
bool CB3OnlineCoOpCrashLogic::IsAftermathPlaying()
{
    if (m_state == 9)
        return true;
    return false;
}
