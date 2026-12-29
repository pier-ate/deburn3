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
#include "gamemodes/onlinemodeglobals.h"
#include "frontend/posteventpage.h"
#include "frontend/flow.h"
#include "frontend/online/crashboard.h"
#include "frontend/menuflow.h"
#include "app/feloader.h"
#include "core/conv.h"
#include "net/netsession.h"
#include "game/racers.h"
#include "gamemodes/onlinemodeglobals.h"
#include "vehicle/snapshotbuffer.h"

// The file's own constants, in the game's order.
const float krPlayersReadyWaitSeconds = 60.0f;
const float krResultsWaitSeconds      = 120.0f;

#include "net/networkplayer.h"          // CB3NetworkPlayer: CNetPlayer with its virtual functions

// The packed peer message for the session's player objects (0x102B80).
struct SResultMsg;
struct SResultRec;
void PackResult(SResultMsg *m, const SResultRec *r);
extern const char g_cpuNames[][10];             // 0x0039213C ("CPU 1" ...; stride 10)

// The button prompt "Next Round", with the HINT_ bits of frontend/widgetmgr.h; it does not fit into an enum.
#define HINT_NEXT_ROUND 0x8000000000ui64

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
static __forceinline SNetPlayerResult *FindSlotOf(CNetPlayer *player)
{
    int id = player->id;
    for (int n = 0; n < g_netSession.m_numResults; n++) {
        if (id == g_netSession.m_results[n].id)
            return &g_netSession.m_results[n];
    }
    return 0;
}

// FUNCTION: 0x0006a130 ?AddRaceTimesToSecondResultsPage@CB3OnlineEndOfRaceState@@
// Refreshes the results widgets once for each result that is there (m_sent). turnBased: the local player's (g_localFinishedScore),
// else those of the race's racers; in both cases then the session's player slots. The widgets find the figures themselves: the
// records made in `row` go nowhere. The sibling 0x6A480 hands the same records to a screen, which shows them as rows.
// ONLY-MATCHING: the player loops, one in each arm, count in the parameter's stack slot (`playerIdx`); the second racer arm
// reads the racer's kind again; each racer arm has its own tail.
#define LOCAL_SCORE ((const CB3FinishedScore *)&g_localFinishedScore)
#define POST_SLOT_PEERS(BLK)                                                                   \
    for (playerIdx = 0; playerIdx < g_netSession.m_numPlayers; playerIdx++) {                   \
        CNetPlayer *player = g_netSession.m_players[playerIdx];                                 \
        if (player == 0)                                                                        \
            continue;                                                                           \
        SNetPlayerResult *slot = FindSlotOf(player);                                                    \
        if (slot && slot->hasResult && !slot->resultShown) {                                    \
            int peerScore;                                                                      \
            mode->GetGameModeScore(slot->id, BLK, &peerScore);                                  \
            ResetResultWidgets();                                                               \
            slot->resultShown = 1;                                                              \
        }                                                                                       \
    }
void CB3OnlineEndOfRaceState::AddRaceTimesToSecondResultsPage(CB3PostEventPage *screen, bool turnBased)
{
    CONV_STACK_THIS();      // ONLY-MATCHING, all three
    CONV_STACK(screen);
    CONV_STACK(turnBased);
    int &playerIdx = *(int *)&turnBased;
    CB3StageLogic *mode = g_game.current->mode;
    const CB3FinishedScore *lastScore;
    SOnlineBoardRow row;
    if (turnBased) {
        // This console's player, then the players of the other consoles.
        int local = g_raceState.racerPool[0].progress.slot;
        if (g_localFinishState && !m_sent[local]) {
            int score;
            mode->GetGameModeScore(g_netSession.m_localPlayerId, LOCAL_SCORE, &score);
            mode->GetTotalScore();
            RefreshLateResults();
            m_sent[local] = 1;
        }
        POST_SLOT_PEERS(LOCAL_SCORE)
    } else {
        // The racers of the race: the local player and the cars of the game; then the players of the other consoles.
        int numRacers = g_raceState.numRacers;
        for (int i = 0; i < numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            CRacerEndBlock *peer = &racer->progress.finalScore;
            bool has = peer->finishReason != 0;
            int kind = racer->progress.kind;
            lastScore = peer;
            if (kind == RACERKIND_PLAYER && has && !m_sent[i]) {
                int playerScore;
                if (peer->bestLapTime > 10000.0f)
                    *(int *)&peer->bestLapTime = *(int *)&peer->time;   // copied as a word
                PackResult((SResultMsg *)&row, (const SResultRec *)peer);
                mode->GetGameModeScore(g_netSession.m_localPlayerId, peer, &playerScore);
                row.m_player = &g_localPlayerKey;
                row.m_score = playerScore;
                row.m_eventScore = mode->GetTotalScore();
                ResetResultWidgets();
                m_sent[i] = 1;
            } else if (racer->progress.kind == RACERKIND_AI && has && !m_sent[i]) {
                int aiScore;
                PackResult((SResultMsg *)&row, (const SResultRec *)peer);
                mode->GetGameModeScore(0, peer, &aiScore);
                row.m_player = (const CPlayerKey *)g_cpuNames[i - 1];   // a key starts with the name, all that the table reads
                row.m_score = aiScore;
                row.m_eventScore = mode->GetTotalScore();
                ResetResultWidgets();
                m_sent[i] = 1;
            }
        }
        POST_SLOT_PEERS(lastScore)
    }
}
#undef POST_SLOT_PEERS

// FUNCTION: 0x0006a480 ?AddRaceTimes@CB3OnlineEndOfRaceState@@
// Adds the results that are there to the results screen, once each: those of this console's racers (turnBased: of its player
// alone), then those of the players on other consoles, which came as messages. What was added is noted in m_sent for this
// console's racers and in the slot's resultShown for the others. As in 0x6A130, each racer arm must have its own tail and the
// second one read the kind again.
__declspec(noinline) void CB3OnlineEndOfRaceState::AddRaceTimes(CResultBoardBase *screen, bool turnBased)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    CB3StageLogic *mode = g_game.current->mode;
    SOnlineBoardRow row;
    int score;
    const CB3FinishedScore *lastScore;
    if (turnBased) {
        // This console's player, then the players of the other consoles.
        int local = g_raceState.racerPool[0].progress.slot;
        if (g_localFinishState && !m_sent[local]) {
            int localScore;
            PackResult((SResultMsg *)&row, (const SResultRec *)&g_localFinishedScore);
            mode->GetGameModeScore(g_netSession.m_localPlayerId, LOCAL_SCORE, &localScore);
            row.m_player = &g_localPlayerKey;
            row.m_score = localScore;
            row.m_eventScore = mode->GetTotalScore();
            screen->AddRow(&row);
            m_sent[local] = 1;
        }
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (player == 0)
                continue;
            SNetPlayerResult *slot = FindSlotOf(player);
            if (slot && slot->hasResult && !slot->resultShown) {
                row = *(const SOnlineBoardRow *)&slot->m_tag;   // the slot keeps the player's result message
                row.m_player = (const CPlayerKey *)slot->name;
                mode->GetGameModeScore(slot->id, LOCAL_SCORE, &score);
                screen->AddRow(&row);
                slot->resultShown = 1;
            }
        }
    } else {
        // The local player and the cars of the game.
        int numRacers = g_raceState.numRacers;
        for (int i = 0; i < numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            CRacerEndBlock *peer = &racer->progress.finalScore;
            lastScore = peer;
            bool has = peer->finishReason != 0;
            int kind = racer->progress.kind;
            if (kind == RACERKIND_PLAYER && has && m_sent[i] == 0) {
                if (peer->bestLapTime > 10000.0f)
                    *(int *)&peer->bestLapTime = *(int *)&peer->time;   // copied as a word
                PackResult((SResultMsg *)&row, (const SResultRec *)peer);
                mode->GetGameModeScore(g_netSession.m_localPlayerId, peer, &score);
                row.m_player = &g_localPlayerKey;
                row.m_score = score;
                row.m_eventScore = mode->GetTotalScore();
                screen->AddRow(&row);
                m_sent[i] = 1;
            } else if (racer->progress.kind == RACERKIND_AI && has && m_sent[i] == 0) {
                int aiScore;
                PackResult((SResultMsg *)&row, (const SResultRec *)peer);
                mode->GetGameModeScore(0, peer, &aiScore);
                row.m_player = (const CPlayerKey *)g_cpuNames[i - 1];   // a key starts with the name, all that the table reads
                row.m_score = aiScore;
                row.m_eventScore = mode->GetTotalScore();
                screen->AddRow(&row);
                m_sent[i] = 1;
            }
        }
        // The players of the other consoles, whose results came as messages.
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (player == 0)
                continue;
            SNetPlayerResult *slot = FindSlotOf(player);
            if (slot && slot->hasResult && !slot->resultShown) {
                row = *(const SOnlineBoardRow *)&slot->m_tag;   // the slot keeps the player's result message
                row.m_player = (const CPlayerKey *)slot->name;
                mode->GetGameModeScore(slot->id, lastScore, &score);
                screen->AddRow(&row);
                slot->resultShown = 1;
            }
        }
    }
}
void ReplayDone(int result, CB3OnlineEndOfRaceState *self);

// FUNCTION: 0x0006a7c0 ?OnMessage@CB3OnlineEndOfRaceState@@
// Entering opens the first page of the results. A screen's result goes to the handler of m_mode. Every frame: the time limits,
// and the results that arrived since the last frame.
// Here and below m_sent must be cleared in a loop, not with memset.
void CB3OnlineEndOfRaceState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER: {
        for (int k = 0; k < 8; k++)
            m_sent[k] = 0;
        for (int i = 0; i < g_netSession.m_numResults; i++)
            g_netSession.m_results[i].resultShown = 0;
        if (g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        m_timer = 0.0f;
        m_28 = false;
        OpenFirstPage();
        break;
    }
    case STATEMSG_LEAVE:
        if (g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        break;
    case STATEMSG_NOTIFY:
        switch (m_mode) {
        case MODE_FIRST_PAGE:
            OnFirstPageResult(a);
            break;
        case MODE_SECOND_PAGE:
            OnSecondPageResult(a);
            break;
        case MODE_REPLAY_FROM_FIRST:
        case MODE_REPLAY_FROM_SECOND:
            ReplayDone(a, this);
            break;
        }
        break;
    case STATEMSG_UPDATE:
        Tick();
        if (m_mode == MODE_FIRST_PAGE)
            UpdateFirstPage();
        else if (m_mode == MODE_SECOND_PAGE)
            UpdateSecondPage();
        break;
    }
}

// FUNCTION: 0x0006a8f0 ?UpdateFirstPage@CB3OnlineEndOfRaceState@@
// The first page's update per frame, in a crash game only (kind of online game 3: players take turns, 4: all at once): the
// button prompts and, in kind 4, the results (0x6A130) once everyone has finished. The kinds of online game used below: 0
// race, 2 Road Rage, 3 and 4 as here, 5 crash as a team of two.
void CB3OnlineEndOfRaceState::UpdateFirstPage()
{
    CB3StageLogic *mode = g_game.current->mode;
    switch (mode->GetOnlineGameModeType()) {
    case ONLINETYPE_CRASH_COMPETITIVE:
        SetPageButtons(&g_screenMgr.m_postEvent, ButtonsAllAtOnce(mode));
        if (NetAllPlayersFinished() && ((COnlineJointCrashMode *)g_game.current->mode)->m_resultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_TURNS:
        SetPageButtons(&g_screenMgr.m_postEvent, ButtonsTakingTurns(mode));
        break;
    }
}

unsigned __int64 RoadRageButtons();

// FUNCTION: 0x0006a970 ?UpdateSecondPage@CB3OnlineEndOfRaceState@@
// The second page's update per frame (m_mode 1): sets the button prompts and adds the results that have arrived (0x6A130 /
// 0x6A480) on the screen of the kind of online game (0: race results, 2: Road Rage results, 3 to 5: the post-event screen).
void CB3OnlineEndOfRaceState::UpdateSecondPage()
{
    CB3StageLogic *flowMode = g_game.current->mode;
    switch (flowMode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
        ((CB3OnlineCrashResultsPage *)&g_screenMgr.m_raceResults)->SetMask(HINT_CONTINUE_TO_LOBBY | HINT_QUIT);
        AddRaceTimes(&g_screenMgr.m_raceResults, flowMode->IsTurnBased());
        break;
    case ONLINETYPE_ROAD_RAGE:
        ((CB3OnlineCrashResultsPage *)&g_screenMgr.m_roadRageResults)->SetMask(RoadRageButtons());
        AddRaceTimes(&g_screenMgr.m_roadRageResults, (CB3OnlineTurnBasedCrashLogic *)flowMode == &g_onlineTurnCrash);
        break;
    case ONLINETYPE_CRASH_TURNS:
        SetPageButtons(&g_screenMgr.m_postEvent, ButtonsTakingTurns(flowMode));
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COMPETITIVE:
        SetPageButtons(&g_screenMgr.m_postEvent, ButtonsAllAtOnce(flowMode));
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COOPERATIVE: {
        bool finished = flowMode->AllowRestartButton();
        unsigned __int64 statusMask;
        if (finished)
            statusMask = HINT_NEXT_ROUND | HINT_QUIT_TO_LOBBY;
        else
            statusMask = HINT_QUIT_TO_LOBBY;
        if (((COnlineJointCrashMode *)g_game.current->mode)->m_crashResultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        SetPageButtons(&g_screenMgr.m_postEvent, statusMask);
        break;
    }
    }
}

// FUNCTION: 0x0006aac0 ?OpenFirstPage@CB3OnlineEndOfRaceState@@
// Opens the first page: the title of the result after a race or a Road Rage (kinds 0 and 2), the statistics page of the
// post-event screen after a crash game (3 to 5; kind 5 has no second page, so it counts as that one).
void CB3OnlineEndOfRaceState::OpenFirstPage()
{
    CB3StageLogic *mode = g_game.current->mode;
    for (int k = 0; k < 8; k++)
        m_sent[k] = 0;
    for (int i = 0; i < g_netSession.m_numResults; i++)
        g_netSession.m_results[i].resultShown = 0;
    switch (mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:                             // race and Road Rage must have an arm each
        g_screenMgr.m_eventFinished.Activate();
        m_mode = MODE_FIRST_PAGE;
        break;
    case ONLINETYPE_ROAD_RAGE:
        g_screenMgr.m_eventFinished.Activate();
        m_mode = MODE_FIRST_PAGE;
        break;
    case ONLINETYPE_CRASH_TURNS:
        m_mode = MODE_FIRST_PAGE;
        ButtonsTakingTurns(mode);
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COMPETITIVE:
        m_mode = MODE_FIRST_PAGE;
        ButtonsAllAtOnce(mode);
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        if (NetAllPlayersFinished() && ((COnlineJointCrashMode *)g_game.current->mode)->m_resultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case ONLINETYPE_CRASH_COOPERATIVE:
        m_mode = MODE_SECOND_PAGE;
        mode->AllowRestartButton();
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        if (((COnlineJointCrashMode *)g_game.current->mode)->m_crashResultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    }
}

static __forceinline void ShowMask(CB3OnlineEndOfRaceState *self, CB3StageLogic *mode, unsigned __int64 mask)
{
    View(&g_screenMgr.m_postEvent)->OpenResults(0, false);
    SetPageButtons(&g_screenMgr.m_postEvent, mask);
    self->AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
}
void AddMissingPlayers();

// FUNCTION: 0x0006ac10 ?OpenSecondPage@CB3OnlineEndOfRaceState@@
// Opens the second page, everybody's results: the race results (kind 0), the Road Rage results (2) or the results page of
// the post-event screen (3 and 4).
void CB3OnlineEndOfRaceState::OpenSecondPage()
{
    CB3StageLogic *mode = g_game.current->mode;
    unsigned __int64 statusMask;
    for (int byteIdx = 0; byteIdx < 8; byteIdx++)
        m_sent[byteIdx] = 0;
    for (int slotIdx = 0; slotIdx < g_netSession.m_numResults; slotIdx++)
        g_netSession.m_results[slotIdx].resultShown = 0;
    switch (mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
        m_mode = MODE_SECOND_PAGE;
        PrepareResultsPage(HINT_CONTINUE_TO_LOBBY | HINT_QUIT, &g_screenMgr.m_raceResults);
        AddRaceTimes(&g_screenMgr.m_raceResults, mode->IsTurnBased());
        break;
    case ONLINETYPE_ROAD_RAGE: {
        m_mode = MODE_SECOND_PAGE;
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if ((lobby->AmIInGame() || g_onlineStage) && g_onlineMenus)
            lobby->IsGameOwner();
        PrepareRoadRageResultsPage(HINT_CONTINUE_TO_LOBBY | HINT_QUIT, &g_screenMgr.m_roadRageResults);
        AddRaceTimes(&g_screenMgr.m_roadRageResults, (CB3OnlineTurnBasedCrashLogic *)mode == &g_onlineTurnCrash);
        break;
    }
    case ONLINETYPE_CRASH_TURNS:
        AddMissingPlayers();
        m_mode = MODE_SECOND_PAGE;
        statusMask = ButtonsTakingTurns(mode);
        ShowMask(this, mode, statusMask);
        break;
    case ONLINETYPE_CRASH_COMPETITIVE:
        m_mode = MODE_SECOND_PAGE;
        statusMask = ButtonsAllAtOnce(mode);
        ShowMask(this, mode, statusMask);
        break;
    }
}

// FUNCTION: 0x0006adb0 ?OpenReplay@CB3OnlineEndOfRaceState@@
// Opens the replay and remembers which page it was opened from.
void CB3OnlineEndOfRaceState::OpenReplay()
{
    if (m_mode == MODE_FIRST_PAGE) {
        ScreenRefresh(true, &g_screenMgr.m_replay);
        m_mode = MODE_REPLAY_FROM_FIRST;
    } else {
        ScreenRefresh(true, &g_screenMgr.m_replay);
        m_mode = MODE_REPLAY_FROM_SECOND;
    }
}

// FUNCTION: 0x0006ade0 ?Tick@CB3OnlineEndOfRaceState@@
// The time limits when the players take turns at crashing (kind 3): the first page ends 60 s and the
// second 120 s after the state was entered. m_timer never starts again, so the second page has 60 s if the first used all of its
// time; a replay counts too.
void CB3OnlineEndOfRaceState::Tick()
{
    m_timer = g_timeStep + m_timer;
    CB3StageLogic *mode = g_game.current->mode;
    if (mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_TURNS)
        return;

    switch (m_mode) {
    case MODE_FIRST_PAGE:
    case MODE_REPLAY_FROM_FIRST:
        if (m_timer > krPlayersReadyWaitSeconds) {
            if (g_frontEndShared.m_screen)
                g_frontEndShared.Reset();
            mode->SetFirstResultsPageContinuePressed();
            OpenSecondPage();
        }
        break;
    case MODE_SECOND_PAGE:
    case MODE_REPLAY_FROM_SECOND:
        if (m_timer > krResultsWaitSeconds)
            mode->SetSecondResultsPageContinuePressed();
        break;
    }
}

// FUNCTION: 0x0006ae80 ?OnFirstPageResult@CB3OnlineEndOfRaceState@@
// A result of the first page: accept opens the second page, back the replay; the others leave for the front-end, one of them
// to come back into the game's lobby.
void CB3OnlineEndOfRaceState::OnFirstPageResult(int result)
{
    CB3StageLogic *modeView = g_game.current->mode;
    switch (result) {
    case CFrontEndShared::RESULT_DONE_0:
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_DONE_2: {
        for (int slot = 0; slot < 8; slot++)
            m_sent[slot] = 0;
        for (int i = 0; i < g_netSession.m_numResults; i++)
            g_netSession.m_results[i].resultShown = 0;
        modeView->SetFirstResultsPageContinuePressed();
        OpenSecondPage();
        break;
    }
    case CFrontEndShared::RESULT_BACK:
        OpenReplay();
        break;
    case CFrontEndShared::RESULT_TO_LOBBY:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    case CFrontEndShared::RESULT_QUIT_GAME:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    }
}

// FUNCTION: 0x0006af90 ?OnSecondPageResult@CB3OnlineEndOfRaceState@@
// A result of the second page: the questions of the post-event screen, or leaving for the front-end or the game's lobby.
// Accept and back depend on the kind of online game: after a race or a Road Rage both leave; in a crash game accept says that
// this player is ready to go on, and back goes to the first page (all crash at once), the replay (players take turns) or the
// front-end (a team of two).
void CB3OnlineEndOfRaceState::OnSecondPageResult(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_ASK_LEAVE:
        View(&g_screenMgr.m_postEvent)->AskLeave();
        break;
    case CFrontEndShared::RESULT_COUNTDOWN:
        View(&g_screenMgr.m_postEvent)->PromptCountdownStart();
        break;
    case CFrontEndShared::RESULT_STAY:
    case 0x47:                          // no code gives this result
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        break;
    case CFrontEndShared::RESULT_ASK_QUIT:
        View(&g_screenMgr.m_postEvent)->AskQuit();
        break;
    case CFrontEndShared::RESULT_DONE_0:
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_DONE_2: {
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
    case CFrontEndShared::RESULT_BACK:
        switch (g_game.current->mode->GetOnlineGameModeType()) {
        case ONLINETYPE_RACE:
        case ONLINETYPE_ROAD_RAGE:
            g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
            g_game.LeaveFor(&g_frontEnd);
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        case ONLINETYPE_CRASH_COMPETITIVE:
            OpenFirstPage();
            break;
        case ONLINETYPE_CRASH_TURNS:
            OpenReplay();
            break;
        case ONLINETYPE_CRASH_COOPERATIVE:
            g_game.LeaveFor(&g_frontEnd);
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        }
        break;
    case CFrontEndShared::RESULT_TO_LOBBY:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        g_game.LeaveFor(&g_frontEnd);
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    case CFrontEndShared::RESULT_QUIT_GAME:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        g_game.LeaveFor(&g_frontEnd);
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    }
}

// FUNCTION: 0x0006b110
// The replay is over: back to the page it was opened from.
void ReplayDone(int result, CB3OnlineEndOfRaceState *self)
{
    if (result >= CFrontEndShared::RESULT_DONE_0 && result <= CFrontEndShared::RESULT_DONE_2) {
        if (self->m_mode == CB3OnlineEndOfRaceState::MODE_REPLAY_FROM_FIRST)
            self->OpenFirstPage();
        else
            self->OpenSecondPage();
    }
}

// CNetSession::FindResult (0x0FE590), inline.
static __forceinline SNetPlayerResult *FindResultInline(int id)
{
    for (int j = 0; j < g_netSession.m_numResults; j++) {
        if (id == g_netSession.m_results[j].id)
            return &g_netSession.m_results[j];
    }
    return 0;
}

// FUNCTION: 0x0006b130
// Adds a result slot without a score (+0x40/+0x44 = -1) for every connected player that has none.
void AddMissingPlayers()
{
    int numPlayers = g_netSession.m_numPlayers;
    for (int i = 0; i < numPlayers; i++) {
        CB3NetworkPlayer *player = (CB3NetworkPlayer *)g_netSession.m_players[i];
        if (!player)
            continue;
        int id = player->m_id;
        if (!FindResultInline(id)) {
            SNetPlayerResult *slot = &g_netSession.m_results[++g_netSession.m_numResults - 1];
            slot->id = player->m_id;
            strncpy(slot->name, player->GetName(), 0x10);
            slot->hasResult = 1;
            slot->m_tag = 1;
            slot->crashTotal = -1;
            slot->totalScore = -1;
        }
    }
}

// FUNCTION: 0x0006b200
unsigned __int64 RoadRageButtons()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && g_onlineMenus)
        lobby->IsGameOwner();
    return HINT_CONTINUE_TO_LOBBY | HINT_QUIT;
}

// FUNCTION: 0x0006b240 ?ButtonsAllAtOnce@CB3OnlineEndOfRaceState@@
// The button prompts of the current page when all crash at once. For any other m_mode the result is unset, in the original too.
unsigned __int64 CB3OnlineEndOfRaceState::ButtonsAllAtOnce(CB3StageLogic *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case MODE_FIRST_PAGE:
        if (g_worldReady && NetAllPlayersFinished())
            result = HINT_CONTINUE;
        else
            result = 0;
        break;
    case MODE_SECOND_PAGE:
        // The host may start the next round; after the last one he goes back to the lobby.
        if (mode->AllowRestartButton()) {
            if (mode->GetNumRoundsPlayed() >= g_game.current->GetNumLaps())
                result = HINT_CONTINUE_TO_LOBBY | HINT_BACK;
            else
                result = HINT_NEXT_ROUND | HINT_BACK;
        } else {
            result = HINT_BACK;
        }
        break;
    }
    return result;
}

// FUNCTION: 0x0006b2d0 ?ButtonsTakingTurns@CB3OnlineEndOfRaceState@@
// The same when the players take turns; no prompts while g_worldReady is clear.
unsigned __int64 CB3OnlineEndOfRaceState::ButtonsTakingTurns(CB3StageLogic *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case MODE_FIRST_PAGE:
        if (!g_worldReady)
            result = 0;
        else if (mode->AllResultsAreIn())
            result = HINT_REPLAY | HINT_CONTINUE;
        else
            result = HINT_REPLAY;
        break;
    case MODE_SECOND_PAGE:
        if (!g_worldReady)
            result = 0;
        else if (mode->AllowRestartButton()) {
            if (mode->GetNumRoundsPlayed() >= g_game.current->GetNumLaps())
                result = HINT_CONTINUE_TO_LOBBY | HINT_WINNING_REPLAY;
            else
                result = HINT_NEXT_ROUND | HINT_WINNING_REPLAY;
        } else {
            result = HINT_WINNING_REPLAY;
        }
        break;
    }
    return result;
}
