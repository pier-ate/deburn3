// Menu-flow state of the time after a race (CB3OnlineEndOfRaceState, g_menuFlow+0x178): opens the result screens, hands them each
// racer's and online player's result as it arrives, and leads on or back to the front-end.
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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/rdataconst.h"
#include "frontend/afterrace.h"
#include "frontend/femode.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "frontend/posteventpage.h"
#include "frontend/flow.h"
#include "frontend/online/crashboard.h"
#include "frontend/menuflow.h"
#include "app/feloader.h"
#include "core/conv.h"
#include "net/netsession_min.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"

// The file's own constants, in the game's order.
const float krPlayersReadyWaitSeconds = 60.0f;
const float krResultsWaitSeconds      = 120.0f;

#include "net/networkplayer.h"          // CB3NetworkPlayer: CNetPlayer with its virtual functions

// The packed peer message for the session's player objects (0x102B80).
struct SResultMsg;
struct SResultRec;
void PackResult(SResultMsg *m, const SResultRec *r);
extern const char g_cpuNames[][10];             // 0x0039213C ("CPU 1" ...; stride 10)

// The 14-word packed peer message (a session slot keeps one at +0x14).
struct SPeerMsgWords
{
    int w[14];
};
class CB3OnlineTurnBasedCrashLogic;
#define g_onlineTurnCrash IN_OBJECT(g_game, 0x2df44, CB3OnlineTurnBasedCrashLogic *)    // 0x004D50E4

// The body of RefreshLateResults (reset of the results widgets). Must stay a copy here.
static __forceinline void ResetResultWidgets()
{
    RefreshMissingResults(&g_widgetMgr.m_postEvent);
    FillOnlineTeamResult(&g_frontEndRequest);
    ShowWinnerCaption(g_frontEndRequest.m_titleStyle, &g_widgetMgr.m_heading);
}

// The session slot that belongs to a player, 0 if it has none. Must stay this helper, with its own `id` local.
static __forceinline SNetSlot *FindSlotOf(CNetPlayer *player)
{
    int id = player->id;
    for (int n = 0; n < g_netSession.m_numSlots; n++) {
        if (id == g_netSession.m_slots[n].id)
            return &g_netSession.m_slots[n];
    }
    return 0;
}

// FUNCTION: 0x0006a130 ?AddRaceTimesToSecondResultsPage@CB3OnlineEndOfRaceState@@
// Posts the session's peers to the results widgets once each (m_sent). turnBased: the local player's record
// (g_localFinishedScore), else the race's racers followed by the session's player slots. The sibling 0x6A480 posts to a
// screen object instead.
// ONLY-MATCHING: the player loops, one in each arm, count in the parameter's stack slot (`value`); the second racer arm reads
// the racer's kind again; each racer arm has its own tail.
#define LOCAL_SCORE ((const CB3FinishedScore *)&g_localFinishedScore)
#define POST_SLOT_PEERS(BLK)                                                                   \
    for (value = 0; value < g_netSession.m_numPlayers; value++) {                               \
        CNetPlayer *pl = g_netSession.m_players[value];                                         \
        if (pl == 0)                                                                            \
            continue;                                                                           \
        SNetSlot *slot = FindSlotOf(pl);                                                        \
        if (slot && slot->hasResult && !slot->resultShown) {                                                \
            int out2;                                                                           \
            mode->GetGameModeScore(slot->id, BLK, &out2);                                       \
            ResetResultWidgets();                                                               \
            slot->resultShown = 1;                                                                     \
        }                                                                                       \
    }
void CB3OnlineEndOfRaceState::AddRaceTimesToSecondResultsPage(CB3PostEventPage *screen, bool turnBased)
{
    CONV_STACK_THIS();      // ONLY-MATCHING, all three
    CONV_STACK(screen);
    CONV_STACK(turnBased);
    int &value = *(int *)&turnBased;
    CB3StageLogic *mode = g_game.current->mode;
    const CB3FinishedScore *blk;
    int msg[14];
    if (turnBased) {
        int local = g_raceState.racerPool[0].progress.slot;
        if (g_localFinishState && !m_sent[local]) {
            int out;
            mode->GetGameModeScore(g_netSession.m_localPlayerId, LOCAL_SCORE, &out);
            mode->GetTotalScore();
            RefreshLateResults();
            m_sent[local] = 1;
        }
        POST_SLOT_PEERS(LOCAL_SCORE)
    } else {
        int numRacers = g_raceState.numRacers;
        for (int i = 0; i < numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            CRacerEndBlock *peer = &racer->progress.finalScore;
            bool has = peer->finishReason != 0;
            int kind = racer->progress.kind;
            blk = peer;
            if (kind == 0 && has && !m_sent[i]) {
                int outA;
                if (peer->bestLapTime > 10000.0f)
                    *(int *)&peer->bestLapTime = *(int *)&peer->time;   // copied as a word
                PackResult((SResultMsg *)msg, (const SResultRec *)peer);
                mode->GetGameModeScore(g_netSession.m_localPlayerId, peer, &outA);
                msg[13] = (int)&g_localPlayerKey;
                msg[11] = outA;
                msg[12] = mode->GetTotalScore();
                ResetResultWidgets();
                m_sent[i] = 1;
            } else if (racer->progress.kind == 1 && has && !m_sent[i]) {
                int outB;
                PackResult((SResultMsg *)msg, (const SResultRec *)peer);
                mode->GetGameModeScore(0, peer, &outB);
                msg[13] = (int)g_cpuNames[i - 1];
                msg[11] = outB;
                msg[12] = mode->GetTotalScore();
                ResetResultWidgets();
                m_sent[i] = 1;
            }
        }
        POST_SLOT_PEERS(blk)
    }
}
#undef POST_SLOT_PEERS

// FUNCTION: 0x0006a480 ?AddRaceTimes@CB3OnlineEndOfRaceState@@
// Posts the peers of the online session to the results screen once each: every player slot that
// is ready and not yet sent, and (flag clear) the racers of the race. m_sent[n] says who was sent. As in 0x6A130, each racer
// arm must have its own tail and the second one read the kind again.
__declspec(noinline) void CB3OnlineEndOfRaceState::AddRaceTimes(CScreenItemI14 *screen, bool flag)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    CB3StageLogic *mode = g_game.current->mode;
    int msg[14];
    int out;
    const CB3FinishedScore *blk;
    if (flag) {
        int local = g_raceState.racerPool[0].progress.slot;
        if (g_localFinishState && !m_sent[local]) {
            int out1;
            PackResult((SResultMsg *)msg, (const SResultRec *)&g_localFinishedScore);
            mode->GetGameModeScore(g_netSession.m_localPlayerId, LOCAL_SCORE, &out1);
            msg[13] = (int)&g_localPlayerKey;
            msg[11] = out1;
            msg[12] = mode->GetTotalScore();
            screen->AddRow((int)msg);
            m_sent[local] = 1;
        }
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *pl = g_netSession.m_players[i];
            if (pl == 0)
                continue;
            SNetSlot *slot = FindSlotOf(pl);
            if (slot && slot->hasResult && !slot->resultShown) {
                *(SPeerMsgWords *)msg = *(SPeerMsgWords *)&slot->m_tag;
                msg[13] = (int)(&slot->id + 1);
                mode->GetGameModeScore(slot->id, LOCAL_SCORE, &out);
                screen->AddRow((int)msg);
                slot->resultShown = 1;
            }
        }
    } else {
        int numRacers = g_raceState.numRacers;
        for (int i = 0; i < numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            CRacerEndBlock *peer = &racer->progress.finalScore;
            blk = peer;
            bool has = peer->finishReason != 0;
            int kind = racer->progress.kind;
            if (kind == 0 && has && m_sent[i] == 0) {
                if (peer->bestLapTime > 10000.0f)
                    *(int *)&peer->bestLapTime = *(int *)&peer->time;   // copied as a word
                PackResult((SResultMsg *)msg, (const SResultRec *)peer);
                mode->GetGameModeScore(g_netSession.m_localPlayerId, peer, &out);
                msg[13] = (int)&g_localPlayerKey;
                msg[11] = out;
                msg[12] = mode->GetTotalScore();
                screen->AddRow((int)msg);
                m_sent[i] = 1;
            } else if (racer->progress.kind == 1 && has && m_sent[i] == 0) {
                int outB;
                PackResult((SResultMsg *)msg, (const SResultRec *)peer);
                mode->GetGameModeScore(0, peer, &outB);
                msg[13] = (int)g_cpuNames[i - 1];
                msg[11] = outB;
                msg[12] = mode->GetTotalScore();
                screen->AddRow((int)msg);
                m_sent[i] = 1;
            }
        }
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *pl = g_netSession.m_players[i];
            if (pl == 0)
                continue;
            SNetSlot *slot = FindSlotOf(pl);
            if (slot && slot->hasResult && !slot->resultShown) {
                *(SPeerMsgWords *)msg = *(SPeerMsgWords *)&slot->m_tag;
                msg[13] = (int)(&slot->id + 1);
                mode->GetGameModeScore(slot->id, blk, &out);
                screen->AddRow((int)msg);
                slot->resultShown = 1;
            }
        }
    }
}
void FlowStartStep(int kind, CB3OnlineEndOfRaceState *self);

// FUNCTION: 0x0006a7c0 ?OnMessage@CB3OnlineEndOfRaceState@@
// Enter: opens the first page of the results. Notify: a screen's result goes to the handler of m_mode (0 first page, 1 second
// page, 2 / 3 the replay opened from page 0 / 1). Update: the time limits, and results that arrived since the last frame.
// Here and below m_sent must be cleared in a loop, not with memset.
void CB3OnlineEndOfRaceState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER: {
        for (int k = 0; k < 8; k++)
            m_sent[k] = 0;
        for (int i = 0; i < g_netSession.m_numSlots; i++)
            g_netSession.m_slots[i].resultShown = 0;
        if (g_feFade.m_screen)
            g_feFade.Reset();
        m_timer = 0.0f;
        m_28 = false;
        Enter0();
        break;
    }
    case STATEMSG_LEAVE:
        if (g_feFade.m_screen)
            g_feFade.Reset();
        break;
    case STATEMSG_NOTIFY:
        switch (m_mode) {
        case 0:
            OnResultButton(a);
            break;
        case 1:
            OnButton(a);
            break;
        case 2:
        case 3:
            FlowStartStep(a, this);
            break;
        }
        break;
    case STATEMSG_UPDATE:
        Tick();
        if (m_mode == 0)
            UpdateSessionScreen();
        else if (m_mode == 1)
            UpdateResultScreen();
        break;
    }
}

// FUNCTION: 0x0006a8f0 ?UpdateSessionScreen@CB3OnlineEndOfRaceState@@
// The first page's update per frame, in a crash game only (kind of online game 3: players take turns, 4: all at once): the
// button prompts and, in kind 4, the results (0x6A130) once everyone has finished. The kinds of online game used below: 0
// race, 2 Road Rage, 3 and 4 as here, 5 crash as a team of two.
void CB3OnlineEndOfRaceState::UpdateSessionScreen()
{
    CB3StageLogic *mode = g_game.current->mode;
    switch (mode->GetOnlineGameModeType()) {
    case ONLINETYPE_CRASH_COMPETITIVE:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskA(mode));
        if (NetAllPlayersFinished() && ((CModeCStates *)g_game.current->mode)->m_resultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_TURNS:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskB(mode));
        break;
    }
}

unsigned __int64 FlowLobbyMask();

// FUNCTION: 0x0006a970 ?UpdateResultScreen@CB3OnlineEndOfRaceState@@
// The second page's update per frame (m_mode 1): sets the button prompts and adds the results that have arrived (0x6A130 /
// 0x6A480) on the screen of the kind of online game (0: race results, 2: Road Rage results, 3 to 5: the post-event screen).
void CB3OnlineEndOfRaceState::UpdateResultScreen()
{
    CB3StageLogic *flowMode = g_game.current->mode;
    switch (flowMode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
        ((CB3OnlineCrashResultsPage *)&g_screenMgr.m_raceResults)->SetMask(0x220000);
        AddRaceTimes(&g_screenMgr.m_raceResults, flowMode->IsTurnBased());
        break;
    case ONLINETYPE_ROAD_RAGE:
        ((CB3OnlineCrashResultsPage *)&g_screenMgr.m_roadRageResults)->SetMask(FlowLobbyMask());
        AddRaceTimes(&g_screenMgr.m_roadRageResults, (CB3OnlineTurnBasedCrashLogic *)flowMode == &g_onlineTurnCrash);
        break;
    case ONLINETYPE_CRASH_TURNS:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskB(flowMode));
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COMPETITIVE:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskA(flowMode));
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COOPERATIVE: {
        bool finished = flowMode->AllowRestartButton();
        unsigned __int64 statusMask;
        if (finished)
            statusMask = 0x8000800000ui64;
        else
            statusMask = 0x800000;
        if (((CModeCStates *)g_game.current->mode)->m_crashResultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        ScreenSetMask(&g_screenMgr.m_postEvent, statusMask);
        break;
    }
    }
}

// FUNCTION: 0x0006aac0 ?Enter0@CB3OnlineEndOfRaceState@@
// Opens the first page: the title of the result after a race or a Road Rage (kinds 0 and 2), the statistics page of the
// post-event screen after a crash game (3 to 5; kind 5 has no second page, so it counts as that one).
void CB3OnlineEndOfRaceState::Enter0()
{
    CB3StageLogic *mode = g_game.current->mode;
    for (int k = 0; k < 8; k++)
        m_sent[k] = 0;
    for (int i = 0; i < g_netSession.m_numSlots; i++)
        g_netSession.m_slots[i].resultShown = 0;
    switch (mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:                             // cases 0 and 2 must have an arm each
        g_screenMgr.m_eventFinished.Activate();
        m_mode = 0;
        break;
    case ONLINETYPE_ROAD_RAGE:
        g_screenMgr.m_eventFinished.Activate();
        m_mode = 0;
        break;
    case ONLINETYPE_CRASH_TURNS:
        m_mode = 0;
        StatusMaskB(mode);
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COMPETITIVE:
        m_mode = 0;
        StatusMaskA(mode);
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        if (NetAllPlayersFinished() && ((CModeCStates *)g_game.current->mode)->m_resultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COOPERATIVE:
        m_mode = 1;
        mode->AllowRestartButton();
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        if (((CModeCStates *)g_game.current->mode)->m_crashResultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    }
}

static __forceinline void ShowMask(CB3OnlineEndOfRaceState *self, CB3StageLogic *mode, unsigned __int64 mask)
{
    View(&g_screenMgr.m_postEvent)->OpenResults(0, false);
    ScreenSetMask(&g_screenMgr.m_postEvent, mask);
    self->AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
}
void AddMissingPlayers();

// FUNCTION: 0x0006ac10 ?Enter1@CB3OnlineEndOfRaceState@@
// Opens the second page, everybody's results: the race results (kind 0), the Road Rage results (2) or the results page of
// the post-event screen (3 and 4).
void CB3OnlineEndOfRaceState::Enter1()
{
    CB3StageLogic *mode = g_game.current->mode;
    unsigned __int64 statusMask;
    for (int byteIdx = 0; byteIdx < 8; byteIdx++)
        m_sent[byteIdx] = 0;
    for (int slotIdx = 0; slotIdx < g_netSession.m_numSlots; slotIdx++)
        g_netSession.m_slots[slotIdx].resultShown = 0;
    switch (mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
        m_mode = 1;
        PrepareResultsPage(0x220000, &g_screenMgr.m_raceResults);
        AddRaceTimes(&g_screenMgr.m_raceResults, mode->IsTurnBased());
        break;
    case ONLINETYPE_ROAD_RAGE: {
        m_mode = 1;
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if ((lobby->AmIInGame() || g_onlineStage) && g_onlineMenus)
            lobby->IsGameOwner();
        PrepareRoadRageResultsPage(0x220000, &g_screenMgr.m_roadRageResults);
        AddRaceTimes(&g_screenMgr.m_roadRageResults, (CB3OnlineTurnBasedCrashLogic *)mode == &g_onlineTurnCrash);
        break;
    }
    case ONLINETYPE_CRASH_TURNS:
        AddMissingPlayers();
        m_mode = 1;
        statusMask = StatusMaskB(mode);
        ShowMask(this, mode, statusMask);
        break;
    case ONLINETYPE_CRASH_COMPETITIVE:
        m_mode = 1;
        statusMask = StatusMaskA(mode);
        ShowMask(this, mode, statusMask);
        break;
    }
}

// FUNCTION: 0x0006adb0 ?AdvanceMode@CB3OnlineEndOfRaceState@@
void CB3OnlineEndOfRaceState::AdvanceMode()
{
    if (m_mode == 0) {
        ScreenRefresh(true, &g_screenMgr.m_replay);
        m_mode = 2;
    } else {
        ScreenRefresh(true, &g_screenMgr.m_replay);
        m_mode = 3;
    }
}

// FUNCTION: 0x0006ade0 ?Tick@CB3OnlineEndOfRaceState@@
// The time limits when the players take turns at crashing (kind 3): 60 s on the first page, then 120 s on the results.
void CB3OnlineEndOfRaceState::Tick()
{
    m_timer = g_timeStep + m_timer;
    CB3StageLogic *mode = g_game.current->mode;
    if (mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_TURNS)
        return;

    switch (m_mode) {
    case 0:
    case 2:
        if (m_timer > krPlayersReadyWaitSeconds) {
            if (g_feFade.m_screen)
                g_feFade.Reset();
            mode->SetFirstResultsPageContinuePressed();
            Enter1();
        }
        break;
    case 1:
    case 3:
        if (m_timer > krResultsWaitSeconds)
            mode->SetSecondResultsPageContinuePressed();
        break;
    }
}

// FUNCTION: 0x0006ae80 ?OnResultButton@CB3OnlineEndOfRaceState@@
// A result of the first page: 0..2 (accept) opens the second page, 3 (back) the replay, 0x41 / 0x42 leave for the front-end,
// 0x41 to come back into the game's lobby.
void CB3OnlineEndOfRaceState::OnResultButton(int padCode)
{
    CB3StageLogic *modeView = g_game.current->mode;
    switch (padCode) {
    case 0:
    case 1:
    case 2: {
        for (int slot = 0; slot < 8; slot++)
            m_sent[slot] = 0;
        for (int i = 0; i < g_netSession.m_numSlots; i++)
            g_netSession.m_slots[i].resultShown = 0;
        modeView->SetFirstResultsPageContinuePressed();
        Enter1();
        break;
    }
    case 3:
        AdvanceMode();
        break;
    case 0x41:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    case 0x42:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    }
}

// FUNCTION: 0x0006af90 ?OnButton@CB3OnlineEndOfRaceState@@
// A result of the second page: 0x43 to 0x47 open the questions and pages of the post-event screen, 0x41 / 0x42 leave for the
// front-end (0x41 back into the game's lobby). 0..2 (accept) and 3 (back) depend on the kind of online game: after a race or
// a Road Rage both leave; in a crash game accept says that this player is ready to go on, and back goes to the first page
// (kind 4), the replay (3) or the front-end (5).
void CB3OnlineEndOfRaceState::OnButton(int button)
{
    switch (button) {
    case 0x43:
        View(&g_screenMgr.m_postEvent)->PromptConfirm();
        break;
    case 0x44:
        View(&g_screenMgr.m_postEvent)->PromptCountdownStart();
        break;
    case 0x45:
    case 0x47:
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        break;
    case 0x46:
        View(&g_screenMgr.m_postEvent)->PromptSelect();
        break;
    case 0:
    case 1:
    case 2: {
        CB3StageLogic *flowMode = g_game.current->mode;
        switch (flowMode->GetOnlineGameModeType()) {
        case ONLINETYPE_RACE:
        case ONLINETYPE_ROAD_RAGE:
            g_game.LeaveFor(&g_frontEnd);
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        default:
            flowMode->SetSecondResultsPageContinuePressed();
            break;
        }
        break;
    }
    case 3:
        switch (g_game.current->mode->GetOnlineGameModeType()) {
        case ONLINETYPE_RACE:
        case ONLINETYPE_ROAD_RAGE:
            g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
            g_game.LeaveFor(&g_frontEnd);
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        case ONLINETYPE_CRASH_COMPETITIVE:
            Enter0();
            break;
        case ONLINETYPE_CRASH_TURNS:
            AdvanceMode();
            break;
        case ONLINETYPE_CRASH_COOPERATIVE:
            g_game.LeaveFor(&g_frontEnd);
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        }
        break;
    case 0x41:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        g_game.LeaveFor(&g_frontEnd);
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    case 0x42:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        g_game.LeaveFor(&g_frontEnd);
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    }
}

// FUNCTION: 0x0006b110
void FlowStartStep(int kind, CB3OnlineEndOfRaceState *self)
{
    if (kind >= 0 && kind <= 2) {
        if (self->m_mode == 2)
            self->Enter0();
        else
            self->Enter1();
    }
}

// CNetSession::FindSlot (0x0FE590), inline.
static __forceinline SNetSlot *FindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numSlots; j++) {
        if (id == g_netSession.m_slots[j].id)
            return &g_netSession.m_slots[j];
    }
    return 0;
}

// FUNCTION: 0x0006b130
// Adds a result slot without a score (+0x40/+0x44 = -1) for every connected player that has none.
void AddMissingPlayers()
{
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CB3NetworkPlayer *p = (CB3NetworkPlayer *)g_netSession.m_players[i];
        if (!p)
            continue;
        int id = p->m_id;
        if (!FindSlotInline(id)) {
            SNetSlot *slot = &g_netSession.m_slots[++g_netSession.m_numSlots - 1];
            slot->id = p->m_id;
            strncpy(slot->name, p->GetName(), 0x10);
            slot->hasResult = 1;
            slot->m_tag = 1;
            slot->crashTotal = -1;
            slot->scoreChange = -1;
        }
    }
}

// FUNCTION: 0x0006b200
unsigned __int64 FlowLobbyMask()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && g_onlineMenus)
        lobby->IsGameOwner();
    return 0x220000;
}

// FUNCTION: 0x0006b240 ?StatusMaskA@CB3OnlineEndOfRaceState@@
// The button prompts of the current page in kind 4. For any other m_mode the result is unset, in the original too.
unsigned __int64 CB3OnlineEndOfRaceState::StatusMaskA(CB3StageLogic *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 0:
        if (g_worldReady && NetAllPlayersFinished())
            result = 0x10;
        else
            result = 0;
        break;
    case 1:
        if (mode->AllowRestartButton()) {
            if (mode->GetNumRoundsPlayed() >= g_game.current->GetNumLaps())
                result = 0x200001;
            else
                result = 0x8000000001;
        } else {
            result = 1;
        }
        break;
    }
    return result;
}

// FUNCTION: 0x0006b2d0 ?StatusMaskB@CB3OnlineEndOfRaceState@@
// The same for kind 3; no prompts while g_worldReady is clear.
unsigned __int64 CB3OnlineEndOfRaceState::StatusMaskB(CB3StageLogic *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 0:
        if (!g_worldReady)
            result = 0;
        else if (mode->AllResultsAreIn())
            result = 0x40010;
        else
            result = 0x40000;
        break;
    case 1:
        if (!g_worldReady)
            result = 0;
        else if (mode->AllowRestartButton()) {
            if (mode->GetNumRoundsPlayed() >= g_game.current->GetNumLaps())
                result = 0x280000;
            else
                result = 0x8000080000;
        } else {
            result = 0x80000;
        }
        break;
    }
    return result;
}
