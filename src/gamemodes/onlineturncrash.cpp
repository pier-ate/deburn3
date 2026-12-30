// CB3OnlineTurnBasedCrashLogic, the online crash event in turns (Crash Party): its state machine from loading the track to the replays, the
// results and the next round. The base class it shares with the other online modes is in onlinemode.cpp.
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
#include "gamemodes/onlinemodeglobals.h"
#include "game/b3game.h"
#include "core/rdataconst.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/memoryblock.h"
#include "score/scoreprogress.h"
#include "core/conv.h"
#include "score/combo.h"
#include "cg1/netclock.h"
#include "core/maths.h"
#include "audio/soundmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "app/racetask.h"
#include "core/textbank.h"
#include "gamemodes/modetext.h"
#include "score/boostbar.h"
#include "audio/musicplayer.h"
#include "game/eventrequest.h"
#include "hud/hudplayer_min.h"
#include "gamemodes/memorymanagerxbox.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants51(float r) { return r * krStartCountdown; }

// Marks the accept button of player 1's pad as not held when the result is sent, probably meant to keep a press during the crash from
// counting as Continue. It changes nothing: the button has no auto-repeat, and a new press needs it to be up first (CPadRepeat, game/input.h).
static __forceinline void ReleaseAcceptButton()
{
    g_pads[g_padOfPlayer1].menu.rep[kMenuAccept].held = 0;
}
#include "frontend/frontendrequest.h"           // g_frontEndRequest
extern class CB3MenuFlowFSM g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "frontend/menustates.h"
#include "game/snapshotin.h"                    // g_snapshotIn (0x004D5144)
#include "gamemodes/gamemode.h"

// Takes one of three blocks of memory (each a CMemoryBlock, game/memoryblock.h), by what the memory is laid out for now: the menus, split screen or
// a race. Returns its address, 0 while it is taken. The mode takes the blocks of the car models 1 and 2 this way (in the menus the
// globe's instead of 2); nothing found uses them.
inline int AcquireForOwner(int *inMenus, int *inSplitScreen, int *inRace)
{
    int memoryMode = g_memoryManager.mode;
    if (memoryMode == MEMMODE_FRONT_END)
        return reinterpret_cast<CMemoryBlock *>(inMenus)->TryAcquire(memoryMode);
    if (memoryMode == MEMMODE_SPLIT_SCREEN)
        return reinterpret_cast<CMemoryBlock *>(inSplitScreen)->TryAcquire(memoryMode);
    return reinterpret_cast<CMemoryBlock *>(inRace)->TryAcquire(memoryMode);
}
#include "fx/fxtypes.h"                 // MultiplierKind / g_crashScore
#include "game/savegame.h"              // g_profile, ApplyProfile

#include "net/networkplayer.h"          // CB3NetworkPlayer: CNetPlayer with its virtual functions
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt);

// FUNCTION: 0x0002b5c0
void CB3OnlineTurnBasedCrashLogic::Construct()
{
    m_state = 0;
    ResetState();
    COnlineStateMode::m_state = 0;
    m_modelBuffer2 = 0;
}

// FUNCTION: 0x0002b5e0
bool CB3OnlineTurnBasedCrashLogic::Prepare()
{
    m_state = MODE_STATE_LAUNCH;
    // The base's field is no state here but the address of the memory for a car model, 0 = none yet; m_state is the state.
    if (!COnlineStateMode::m_state)
        COnlineStateMode::m_state = AcquireForOwner(&g_memoryManager.m_menuCarModels[1].busy, &g_memoryManager.m_splitCarModels[1].busy, &g_memoryManager.m_raceCarModels[1].busy);
    if (m_modelBuffer2 == 0)
        m_modelBuffer2 = AcquireForOwner(&g_memoryManager.m_globeData.busy, &g_memoryManager.m_splitCarModels[2].busy, &g_memoryManager.m_raceCarModels[2].busy);
    ClearFlags();
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(CAMEVENT_INTRO, 0);
    m_crashNode[0] = 0;
    m_crashNode[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x0002b690
// The mode's state machine (per frame; this class keeps its state at +0x68). Up to the run as in CB3OnlineCompCrashLogic::Update
// (onlinecompcrash.cpp). Then the player sees the recording of his crash (g_snapshot) and the results. The first Continue passes
// round the recording of the player with the best score and plays that one; the second leaves for the menus when all
// rounds are played, and before that, on the console that owns the game, orders the next round.
void CB3OnlineTurnBasedCrashLogic::Update()
{
    // Must stay one local for two things: the number of rounds played, and the score at the end of the run.
    int value;
    g_netSession.UpdateHostKeepAlive(0);
    if (m_state == STATE_OVER) {
        return;
    }
    if (UpdateSyncResults()) {
        m_allResultsAreIn = true;
    }
    // What goes before the state: the owner's order for the next round; the first Continue, once all results are in (on to the best
    // player's replay); the second Continue (leave after the last round; before it the owner sends the order). In
    // STATE_WAIT_REPLAY, while a replay is being loaded, both wait.
    if (m_nextRoundOrdered) {
        m_state = STATE_START_ROUND;
    } else if (m_firstContinuePressed && !m_firstContinueDone && m_state != STATE_WAIT_REPLAY && m_allResultsAreIn) {
        m_firstContinueDone = true;
        PrepareToSyncReplay();
        m_state = STATE_SYNC_REPLAY;
    } else if (m_secondContinuePressed && !m_secondContinueDone) {
        if (m_state != STATE_WAIT_REPLAY) {
            m_secondContinueDone = true;
            CStageBase *mode = g_game.current;
            // ONLY-MATCHING: the first half (GetNumLaps is slot 6 of the vtable). The #else is the meaning.
#if defined(_M_IX86) && _MSC_VER < 1400
            int reached = GetNumRoundsPlayed();
            void **vt = *(void ***)mode;
            value = reached;
            int laps = ((int (__fastcall *)(CStageBase *))vt[6])(mode);
            int stored = *(MATCH_VOLATILE int *)&value;
            BLOCK_BORDER(laps_read)
            if (stored >= laps) {
#else
            value = GetNumRoundsPlayed();
            if (value >= mode->GetNumLaps()) {
#endif
                m_state = STATE_LEAVE;
            } else if (g_netSession.IsGameOwner()) {
                int n = g_netSession.m_numPlayers;
                for (int i = 0; i < n; i++) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p) {
                        ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(8);
                    }
                }
                m_state = STATE_WAIT_ORDER_SENT;
                return;
            }
        }
    }
    switch (m_state) {
    // Load the track, greet the others, agree on the start time, count down; a replay does not count as a round.
    // OnIntroFinished sets MODE_STATE_RACING.
    case MODE_STATE_START :
        m_state = MODE_STATE_LAUNCH;
        break;
    case MODE_STATE_LAUNCH :
        g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
        if (UpdateLaunch(false, true)) {
            m_crashBegan = false;
            m_clearUpRequested = false;
            m_state = MODE_STATE_PREPARE_COUNTDOWN;
        }
        break;
    case MODE_STATE_PREPARE_COUNTDOWN :
        g_musicPlayer.SetModeOol(MUSICMODE_RACE);
        if (UpdateStartWait()) {
            if (!g_replayPlaying) {
                ++m_numRoundsPlayed;
            }
            BeginCountdownSync();
            m_state = g_netSession.IsGameOwner() ? MODE_STATE_WAIT_INIT_HOST : MODE_STATE_WAIT_INIT_CLIENT;
        }
        break;
    case MODE_STATE_WAIT_INIT_HOST :
        if (UpdateWaitInitCountdownHost(this)) {
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        }
        break;
    case MODE_STATE_WAIT_INIT_CLIENT :
        if (UpdateWaitInitCountdownClient(this)) {
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        }
        break;
    case MODE_STATE_WAIT_COUNTDOWN :
        UpdateWaitCountdown();
        break;
    // The run, or a replay of one. It is over when the player's crash has ended (m_crashBegan: the crash has begun), a replay also
    // when its recording is nearly used up. The score is added to the total, but not a second time for a replay.
    case MODE_STATE_RACING :
        {
            if (m_crashBegan) {
                if (m_clearUpRequested) {
                    g_raceState.racerPool[0].Retire(FINISH_CRASHED);
                }
            } else if (g_player1Crashing) {
                m_crashBegan = true;
            }
            // ONLY-MATCHING: both arms of ?: do the same.
            bool snapshotDone = g_replayPlaying && (this ? g_snapshot.packetsRead : g_snapshot.packetsRead) + 4 >= g_snapshot.packetsWritten;
            if (!UpdateRacing() && !snapshotDone) {
                QuitIfRequested();
                return;
            }
            if (!g_replayPlaying) {
                GetGameModeScore(g_netSession.m_localPlayerId, (const CB3FinishedScore *) & g_localFinishedScore, &value);
                IncrementTotalScore(value);
            }
            if (g_localFinishState == FINISH_FINISHED) {
                CStateMachine &flow = g_playerFlows[0];
                flow.Notify(CAMEVENT_OUTRO, 0);
                g_raceState.racerPool[0].progress.watching = true;
            }
            ReturnToFrontEndIfNeeded();
            m_state = STATE_SEND_RESULT;
            break;
        }
    // Send the result, then play a recording: the player's own, or after the first Continue the best player's, which has to be
    // passed round first. SyncSnapshotToSession starts it, and StartReplay below then puts the state back to MODE_STATE_RACING; at its
    // end it comes through here again and starts anew.
    case STATE_SEND_RESULT :
        ReleaseAcceptButton();
        if (g_replayPlaying || UpdateSendResults()) {
            m_state = STATE_OWN_REPLAY;
        }
        break;
    case STATE_OWN_REPLAY :
        g_snapshot.FillHeader();
        SyncSnapshotToSession();
        m_state = STATE_WAIT_REPLAY;
        m_crashBegan = false;
        m_clearUpRequested = false;
        break;
    case STATE_SYNC_REPLAY :
        if (UpdateSyncReplay(this)) {
            SyncSnapshotToSession();
            m_state = STATE_WAIT_REPLAY;
            m_crashBegan = false;
            m_clearUpRequested = false;
        }
        break;
    // The owner waits until each player who is still there has the order (m_deliveredIds).
    case STATE_WAIT_ORDER_SENT :
        {
            {
                bool all = true;
                for (int i = 0; i < g_netSession.m_numPlayers; ++i) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p) {
                        if (!p->m_dropped) {
                            bool found = false;
                            for (int k = 0; 8 > k; k++) {
                                if (m_deliveredIds[k] == p->id) {
                                    found = true;
                                    break;
                                }
                                if (m_deliveredIds[k] == -1) {
                                    break;
                                }
                            }
                            if (!found) {
                                all = false;
                            }
                        }
                    }
                }
                if (all) {
                    m_state = GetNumRoundsPlayed() >= g_game.current->GetNumLaps() ? STATE_LEAVE : STATE_START_ROUND;
                }
            }
            break;
        }
    // Start the event again, or go back to the menus; this mode has nothing more to do until then.
    case STATE_START_ROUND :
        g_netSession.PrepareSyncTime();
        g_frontEndShared.CloseScreen();
        g_netSession.ResetForNewEvent();
        g_netSession.ClearPendingMessages(false);
        g_eventRequest.Start();
        m_state = STATE_OVER;
        break;
    case STATE_LEAVE :
        g_frontEndShared.CloseScreen();
        g_game.LeaveFor(&g_frontEnd);
        g_frontEndFlow.SetState(kMenuStateLoading, 0);
        m_state = STATE_OVER;
        break;
    }
}

// FUNCTION: 0x0002bb30
void CB3OnlineTurnBasedCrashLogic::UpdateCameras()
{
    if (!g_frontEndShared.m_inGameMenu && m_state == MODE_STATE_RACING && !g_replayPlaying) {
        CPad &pad = g_game.input.pads[g_game.input.padOfPlayer[0]];
        if (pad.ButtonX() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(CAMEVENT_LOOK_BACK, 0);
            return;
        }
        if (pad.ButtonYPress() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(CAMEVENT_CHANGE_VIEW, 0);
        }
    }
}

// FUNCTION: 0x0002bbb0
void CB3OnlineTurnBasedCrashLogic::Release()
{
    if (g_memoryManager.mode == MEMMODE_FRONT_END) {
        g_memoryManager.m_menuCarModels[1].busy = kBlockGivenBack;
        g_memoryManager.m_globeData.busy = kBlockGivenBack;
    } else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN) {
        g_memoryManager.m_splitCarModels[1].busy = kBlockGivenBack;
        g_memoryManager.m_splitCarModels[2].busy = kBlockGivenBack;
    } else {
        g_memoryManager.m_raceCarModels[1].busy = kBlockGivenBack;
        g_memoryManager.m_raceCarModels[2].busy = kBlockGivenBack;
    }
    COnlineStateMode::m_state = 0;
    m_modelBuffer2 = 0;
    m_state = 0;
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    Construct();
}

// FUNCTION: 0x0002bc30
void CB3OnlineTurnBasedCrashLogic::Destruct()
{
    m_state = 0;
    Construct();
}

// FUNCTION: 0x0002bc40
void CB3OnlineTurnBasedCrashLogic::OnIntroFinished()
{
    LeaveMode();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->ClearPendingMessages();
    }
    g_netSession.ResetResults();
    m_state = MODE_STATE_RACING;
}

// FUNCTION: 0x0002bc90
// Slot 8 of most modes: whether the event is over. The offline stages then go on to the replay, the online stage back to the menus.
bool CB3StageLogic::HasStageFinished()
{
    return m_finished;
}

// FUNCTION: 0x0002bca0
int CB3OnlineTurnBasedCrashLogic::GetHUDType()
{
    return HUDTYPE_ONLINE_CRASH_TURNS;
}

// FUNCTION: 0x0002bcb0 ?GetResultsPageString@CB3OnlineTurnBasedCrashLogic@@UAEPBGXZ
// Slot 17: the text of the help bar below the results. First "SYNCHRONIZING SCORE" (text 0x428); then "SYNCHRONIZING REPLAY" (0x429) or
// "WAITING FOR OTHER PLAYERS" (0x546); after that "LOADING REPLAY" (0x42A) until the world is there, then "YOUR REPLAY" (0x254),
// and once the first page is confirmed "<name> - WINNING REPLAY" (0x2EE), written into the mode's text buffer (+0x74).
const UTF16 *CB3OnlineTurnBasedCrashLogic::GetResultsPageString()
{
    switch (m_state) {
    case STATE_OWN_REPLAY:
        return g_textBank->strings[TEXT_SYNCHRONIZING_SCORE];
    case STATE_SYNC_REPLAY: {
        CNetPlayer *player = g_netSession.FindPlayer(m_replayPlayers[0]);
        bool allReady;
        if (player) {
            allReady = (bool &)player->m_snapHeaderReceived;
        } else {
            allReady = true;
            for (int i = 0; i < g_netSession.m_numPlayers; i++) {
                CNetPlayer *other = g_netSession.m_players[i];
                if (other && !other->m_snapHeaderAcked)
                    allReady = false;
            }
        }
        if (allReady)
            return g_textBank->strings[TEXT_SYNCHRONIZING_REPLAY];
        return g_textBank->strings[TEXT_WAITING_FOR_PLAYERS_SPACED];
    }
    default:
        if (!g_worldReady)
            return g_textBank->strings[TEXT_LOADING_REPLAY];
        if (m_firstContinueDone) {
            CUtf8Text playerName;
            if (m_replayPlayers[0] == g_netSession.m_localPlayerId) {
                const UTF16 *format = g_textBank->strings[TEXT_WINNING_REPLAY];
                playerName.text = (const char *)&g_localPlayerKey;
                FormatWithText(playerName, (UTF16 *)&m_resultsText, format);
            } else {
                CNetPlayer *player = g_netSession.FindPlayer(m_replayPlayers[0]);
                if (player) {
                    playerName.text = ((CB3NetworkPlayer *)player)->GetName();
                    FormatWithText(playerName, (UTF16 *)&m_resultsText, g_textBank->strings[TEXT_WINNING_REPLAY]);
                } else {
                    *(UTF16 *)&m_resultsText = 0;
                }
            }
            return (UTF16 *)&m_resultsText;
        }
        return g_textBank->strings[TEXT_YOUR_REPLAY];
    }
}

// FUNCTION: 0x0002be10
bool CB3OnlineTurnBasedCrashLogic::StartReplay()
{
    m_state = MODE_STATE_RACING;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(CAMEVENT_REPLAY, 0);
    m_finished = false;
    return true;
}

// FUNCTION: 0x0002be40
bool CB3OnlineTurnBasedCrashLogic::ClearUpCrash(int)
{
    m_clearUpRequested = true;
    return false;
}

// The status bits 1, 2 and 4 are those of every online mode (COnlineRaceMode's version, onlinemode.cpp). 8: the owner's order for
// the next round.
// FUNCTION: 0x0002be50
void CB3OnlineTurnBasedCrashLogic::SetGameModeStatusMessageArrived(int playerId, unsigned char status)
{
    if (status & 1) {
        m_statusPlayer = playerId;
        m_statusArrived = true;
    }
    if (status & 2) {
        m_statusPlayer = -1;
        m_quitRequested = true;
    }
    if (status & 4) {
        m_statusPlayer = -1;
        m_statusArrived = false;
    }
    if (status & 8)
        m_nextRoundOrdered = true;
}

// Slot 49: player `playerId` has got a status message of ours (any one; the owner waits here for the order for the next round).
// GAME BUG (0x2BE90, kept for matching): the loop goes on after it has written the id, so the first player fills all free entries
// and no other one is noted. It does no harm: nobody has a car for the others in this mode, so their m_dropped stays set
// (net/networkplayer.cpp) and STATE_WAIT_ORDER_SENT ends at once, as a test with three players in the PC version showed.
// FUNCTION: 0x0002be90
void CB3OnlineTurnBasedCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int playerId)
{
    for (int i = 0; i < 8; i++) {
        if (m_deliveredIds[i] == playerId)
            break;
        if (m_deliveredIds[i] == -1) {
            m_deliveredIds[i] = playerId;
            m_delivered[i] = true;
        }
    }
}

// FUNCTION: 0x0002bed0
void CB3OnlineTurnBasedCrashLogic::LeaveLobby()
{
    m_numRoundsPlayed = 0;
    m_totalScore = 0;
    ResetState();
}

// FUNCTION: 0x0002bee0 ?AllowRestartButton@CB3OnlineTurnBasedCrashLogic@@
// Slot 52: true on the console of the host or the game's owner while it is in an online game or an online event runs, when
// all rounds are played, the next one is being ordered or started, or a replay runs.
bool CB3OnlineTurnBasedCrashLogic::AllowRestartButton()
{
    if (LobbyIface().AmIInGame() || g_modeOnlineStage) {
        if (g_onlineMenus) {
            if (!LobbyIface().IsGameOwner())
                return false;
        } else if (g_netSession.m_hostPlayerId != g_netSession.m_localPlayerId) {
            return false;
        }
        int laps = g_game.current->GetNumLaps();
        if (GetNumRoundsPlayed() >= laps)
            return true;
        if (m_state >= STATE_WAIT_ORDER_SENT && m_state <= STATE_START_ROUND)
            return true;
        if (g_replayPlaying)
            return true;
        return false;
    }
    return false;
}

// FUNCTION: 0x0002bf70
void COnlineCrashMode::GetGameModeScore(int, const CB3FinishedScore *score, int *out)
{
    *out = score->crashTotal;
}

// FUNCTION: 0x0002bf90
void CB3OnlineTurnBasedCrashLogic::ClearFlags()
{
    m_clearUpRequested = false;
    m_crashBegan = false;
    m_allResultsAreIn = false;
    m_nextRoundOrdered = false;
    m_firstContinueDone = false;
    m_secondContinueDone = false;
    for (int i = 0; i < 8; i++) {
        m_deliveredIds[i] = -1;
        m_delivered[i] = false;
    }
}

// FUNCTION: 0x0002bfe0
// A car's crash starts: the score of the racer who drives it notes the crash and its cause (`result`), and the road
// node where they are is remembered per slot.
void COnlineCrashMode::OnCrashStart(CCarEntity *car, const CRaceResult *result)
{
    HandleCrashStart(result, &car->m_racer->progress);
    m_crashNode[car->m_racer->progress.slot] = car->m_racer->progress.roadNode;
}

// FUNCTION: 0x0002c020
void CB3OnlineTurnBasedCrashLogic::OnGameOwnerChanged(int, int newOwner)
{
    switch (m_state) {
    case MODE_STATE_WAIT_INIT_HOST:
        m_state = MODE_STATE_WAIT_INIT_CLIENT;
        break;
    case MODE_STATE_WAIT_INIT_CLIENT:
        if (g_netSession.IsGameOwner())
            m_state = MODE_STATE_WAIT_INIT_HOST;
        break;
    }
    m_helloSent = false;
    if (newOwner != m_statusPlayer)
        m_statusArrived = false;
}

// FUNCTION: 0x0002c070
// Slot 63. This mode never gets into that state, so always false.
bool CB3OnlineTurnBasedCrashLogic::IsAftermathPlaying()
{
    if (m_state == STATE_AFTERMATH)
        return true;
    return false;
}

// FUNCTION: 0x0002c080
// Writes `name` into the text `fmt`.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CWideText text(name);
    WStrFormat(dst, fmt, text.Get(), 0, 0, 0);
}
