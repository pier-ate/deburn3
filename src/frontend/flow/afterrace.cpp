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

// The player record's virtual interface (vtable 0x003AC6E8, CNetPlayer in net/netsession_min.h has no virtuals):
// slot 2 returns the player's name. Never instantiated here.
class CNetPlayerNameView
{
public:
    virtual void Vfn00();
    virtual void Reset();
    virtual char *Name();                   // slot 2
    int  m_pad04;
    int  m_id;                              // +0x08
};

// The packed peer message for the session's player objects (0x102B80).
struct SPeerMsg;
struct SPeerRec;
void PackPeer(SPeerMsg *m, const SPeerRec *r);
extern const char g_cpuNames[][10];             // 0x0039213C ("CPU 1" ...; stride 10)

typedef void (__fastcall *PFN_SessionSend)(void *self, int unused, int id, const void *block, int *out);   // slot 57
typedef int  (__fastcall *PFN_SessionKey)(void *self, int unused);                                         // slot 58
// The game mode object (g_session+0x1B8), here called the network link, with the two slots 0x6A130 uses.
class CSessionLinkView
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release();
    virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit(); virtual void HasStageFinished(); virtual void StartReplay();
    virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart();
    virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath();
    virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack();
    virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType(); virtual void IsTurnBased(); virtual void IsCooperative();
    virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring(); virtual void GetBoostEarnScale(); virtual void IsRoadRage();
    virtual void IsCrashType(); virtual void CanRestart(); virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered();
    virtual void SetGameModeStatusMessageArrived(); virtual void LeaveLobby(); virtual void AllowRestartButton(); virtual void CanEndEarly(); virtual void SetFirstResultsPageContinuePressed();
    virtual void SetSecondResultsPageContinuePressed(); virtual void IsUsingTakedownCamera();
    virtual void GetGameModeScore(int id, const void *block, int *out);     // slot 57 (+0xE4)
    virtual int  GetTotalScore();                                         // slot 58 (+0xE8)
};
typedef void (__fastcall *PFN_ScreenPost)(void *self, int unused, const void *msg);                        // slot 2
// The results screen 0x6A480 posts to: slot 2 takes one packed peer message.
class CPeerScreenView
{
public:
    virtual void Update(); virtual void Release();
    virtual void Post(const void *msg);                         // slot 2 (+0x08)
};
// The 14-word packed peer message (a session slot keeps one at +0x14).
struct SPeerMsgWords
{
    int w[14];
};
#define VSLOT(obj, n) ((void **)*(void ***)(obj))[n]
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
// Posts the session's peers to the results widgets once each (m_sent). value set: the local player's record (g_localFinishedScore), else the race's racers followed by
// the session's player slots. The sibling 0x6A480 posts to a screen object instead.
// ONLY-MATCHING: the player loops, one in each arm, count in the parameter `value`; the second racer arm reads
// the racer's kind again; each racer arm has its own tail.
#define POST_SLOT_PEERS(BLK)                                                                    \
    for (value = 0; value < g_netSession.m_numPlayers; value++) {                               \
        CNetPlayer *pl = g_netSession.m_players[value];                                         \
        if (pl == 0)                                                                            \
            continue;                                                                           \
        SNetSlot *slot = FindSlotOf(pl);                                                        \
        if (slot && slot->hasResult && !slot->resultShown) {                                                \
            int out2;                                                                           \
            net->GetGameModeScore(slot->id, BLK, &out2);                                                    \
            ResetResultWidgets();                                                               \
            slot->resultShown = 1;                                                                     \
        }                                                                                       \
    }
void CB3OnlineEndOfRaceState::AddRaceTimesToSecondResultsPage(CB3PostEventPage *screen, int value)
{
    CONV_STACK_THIS();      // ONLY-MATCHING, all three
    CONV_STACK(screen);
    CONV_STACK(value);
    CSessionLinkView *net = (CSessionLinkView *)g_game.current->mode;
    const void *blk;
    int msg[14];
    if ((char)value) {
        int local = g_raceState.racerPool[0].progress.slot;
        if (g_localFinishState && !m_sent[local]) {
            int out;
            net->GetGameModeScore(g_netSession.m_localPlayerId, &g_localFinishedScore, &out);
            net->GetTotalScore();
            RefreshLateResults();
            m_sent[local] = 1;
        }
        POST_SLOT_PEERS(&g_localFinishedScore)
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
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->GetGameModeScore(g_netSession.m_localPlayerId, peer, &outA);
                msg[13] = (int)&g_localPlayerKey;
                msg[11] = outA;
                msg[12] = net->GetTotalScore();
                ResetResultWidgets();
                m_sent[i] = 1;
            } else if (racer->progress.kind == 1 && has && !m_sent[i]) {
                int outB;
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->GetGameModeScore(0, peer, &outB);
                msg[13] = (int)g_cpuNames[i - 1];
                msg[11] = outB;
                msg[12] = net->GetTotalScore();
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
// is ready and not yet sent, and (flag clear) the racers of the race. m_20 + n is the per-player
// "sent" byte. As in 0x6A130, each racer arm must have its own tail and the second one read the kind again.
__declspec(noinline) void CB3OnlineEndOfRaceState::AddRaceTimes(void *screen, bool flag)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    CSessionLinkView *net = (CSessionLinkView *)g_game.current->mode;
    int msg[14];
    int out;
    const void *blk;
    if (flag) {
        int local = g_raceState.racerPool[0].progress.slot;
        if (g_localFinishState && !m_sent[local]) {
            int out1;
            PackPeer((SPeerMsg *)msg, (const SPeerRec *)&g_localFinishedScore);
            net->GetGameModeScore(g_netSession.m_localPlayerId, &g_localFinishedScore, &out1);
            msg[13] = (int)&g_localPlayerKey;
            msg[11] = out1;
            msg[12] = net->GetTotalScore();
            ((CPeerScreenView *)screen)->Post(msg);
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
                net->GetGameModeScore(slot->id, &g_localFinishedScore, &out);
                ((CPeerScreenView *)screen)->Post(msg);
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
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->GetGameModeScore(g_netSession.m_localPlayerId, peer, &out);
                msg[13] = (int)&g_localPlayerKey;
                msg[11] = out;
                msg[12] = net->GetTotalScore();
                ((CPeerScreenView *)screen)->Post(msg);
                m_sent[i] = 1;
            } else if (racer->progress.kind == 1 && has && m_sent[i] == 0) {
                int outB;
                PackPeer((SPeerMsg *)msg, (const SPeerRec *)peer);
                net->GetGameModeScore(0, peer, &outB);
                msg[13] = (int)g_cpuNames[i - 1];
                msg[11] = outB;
                msg[12] = net->GetTotalScore();
                ((CPeerScreenView *)screen)->Post(msg);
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
                net->GetGameModeScore(slot->id, blk, &out);
                ((CPeerScreenView *)screen)->Post(msg);
                slot->resultShown = 1;
            }
        }
    }
}
void FlowStartStep(int kind, CB3OnlineEndOfRaceState *self);

// FUNCTION: 0x0006a7c0 ?OnMessage@CB3OnlineEndOfRaceState@@
// Lobby flow state: on enter clears the per-slot sent flags and timer, on notify dispatches the
// button/result by mode, on update ticks the session screen for the current mode.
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
// The online step's per-frame screen update: shows the status mask and, once everyone finished
// in replay type 4, hands over to 0x6A130.
void CB3OnlineEndOfRaceState::UpdateSessionScreen()
{
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    switch (mode->GetOnlineGameModeType()) {
    case 4:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskA(mode));
        if (NetAllPlayersFinished() && ((CModeCStates *)g_game.current->mode)->m_resultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskB(mode));
        break;
    }
}

// Slot 38 as a bool, for 0x6A480 (CFlowModeView declares it returning int). Must stay a view of its own.
struct CFlowModeBoolView
{
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit(); virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset(); virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType(); virtual void GetOnlineGameModeType();
    virtual bool IsTurnBased();
};
static __forceinline bool Slot38AsBool(CFlowModeView *mode)
{
    return ((CFlowModeBoolView *)mode)->IsTurnBased();
}
unsigned __int64 FlowLobbyMask();

// FUNCTION: 0x0006a970 ?UpdateResultScreen@CB3OnlineEndOfRaceState@@
// The online step's first-form refresh (mode 1): shows the status mask the session's replay type
// calls for (0: the first prompt, 2: the lobby screen, 3 and 4: the status mask screen, 5: the
// status mask plus the finished flag) and hands over to 0x6A130 / 0x6A480.
void CB3OnlineEndOfRaceState::UpdateResultScreen()
{
    CFlowModeView *flowMode = (CFlowModeView *)g_game.current->mode;
    switch (flowMode->GetOnlineGameModeType()) {
    case 0:
        ((CB3OnlineCrashResultsPage *)&g_screenMgr.m_raceResults)->SetMask(0x220000);
        AddRaceTimes(&g_screenMgr.m_raceResults, Slot38AsBool(flowMode));
        break;
    case 2:
        ((CB3OnlineCrashResultsPage *)&g_screenMgr.m_roadRageResults)->SetMask(FlowLobbyMask());
        AddRaceTimes(&g_screenMgr.m_roadRageResults, (CB3OnlineTurnBasedCrashLogic *)flowMode == &g_onlineTurnCrash);
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskB(flowMode));
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        break;
    case 4:
        ScreenSetMask(&g_screenMgr.m_postEvent, StatusMaskA(flowMode));
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, flowMode->IsTurnBased());
        break;
    case 5: {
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
// Starts the online results step: clears the per-player flags and opens the screen the mode's
// replay type calls for (0 and 2: the commit screen; 3, 4 and 5: the status mask screen).
void CB3OnlineEndOfRaceState::Enter0()
{
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    for (int k = 0; k < 8; k++)
        m_sent[k] = 0;
    for (int i = 0; i < g_netSession.m_numSlots; i++)
        g_netSession.m_slots[i].resultShown = 0;
    switch (mode->GetOnlineGameModeType()) {
    case 0:                             // cases 0 and 2 must have an arm each
        g_screenMgr.m_eventFinished.Activate();
        m_mode = 0;
        break;
    case 2:
        g_screenMgr.m_eventFinished.Activate();
        m_mode = 0;
        break;
    case 3:
        m_mode = 0;
        StatusMaskB(mode);
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case 4:
        m_mode = 0;
        StatusMaskA(mode);
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        if (NetAllPlayersFinished() && ((CModeCStates *)g_game.current->mode)->m_resultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    case 5:
        m_mode = 1;
        mode->AllowRestartButton();
        View(&g_screenMgr.m_postEvent)->OpenStats(0, false);
        if (((CModeCStates *)g_game.current->mode)->m_crashResultsSent)
            AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
        break;
    }
}

static __forceinline void ShowMask(CB3OnlineEndOfRaceState *self, CFlowModeView *mode, unsigned __int64 mask)
{
    View(&g_screenMgr.m_postEvent)->OpenResults(0, false);
    ScreenSetMask(&g_screenMgr.m_postEvent, mask);
    self->AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, mode->IsTurnBased());
}
void AddMissingPlayers();

// FUNCTION: 0x0006ac10 ?Enter1@CB3OnlineEndOfRaceState@@
// Starts the online step in its second form: clears the per-player flags and opens the screen the
// session mode's type calls for (0: the first prompt, 2: the lobby screen, 3 and 4: the status mask).
void CB3OnlineEndOfRaceState::Enter1()
{
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    unsigned __int64 statusMask;
    for (int byteIdx = 0; byteIdx < 8; byteIdx++)
        m_sent[byteIdx] = 0;
    for (int slotIdx = 0; slotIdx < g_netSession.m_numSlots; slotIdx++)
        g_netSession.m_slots[slotIdx].resultShown = 0;
    switch (mode->GetOnlineGameModeType()) {
    case 0:
        m_mode = 1;
        PrepareResultsPage(0x220000, &g_screenMgr.m_raceResults);
        AddRaceTimes(&g_screenMgr.m_raceResults, Slot38AsBool(mode));
        break;
    case 2: {
        m_mode = 1;
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if ((lobby->AmIInGame() || g_onlineStage) && g_onlineMenus)
            lobby->IsGameOwner();
        PrepareRoadRageResultsPage(0x220000, &g_screenMgr.m_roadRageResults);
        AddRaceTimes(&g_screenMgr.m_roadRageResults, (CB3OnlineTurnBasedCrashLogic *)mode == &g_onlineTurnCrash);
        break;
    }
    case 3:
        AddMissingPlayers();
        m_mode = 1;
        statusMask = StatusMaskB(mode);
        ShowMask(this, mode, statusMask);
        break;
    case 4:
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
// The time limits in replay type 3: 60 s for the other players to finish, then 120 s on the results.
void CB3OnlineEndOfRaceState::Tick()
{
    m_timer = g_timeStep + m_timer;
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    if (mode->GetOnlineGameModeType() != 3)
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
// The step's button handler while in mode 0: pad codes 0..2 restart the step in its second form,
// 3 advances the mode, 0x41 / 0x42 leave the step (back to the loading state).
void CB3OnlineEndOfRaceState::OnResultButton(int padCode)
{
    CFlowModeView *modeView = (CFlowModeView *)g_game.current->mode;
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
        if (g_game.mode == 5) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = 6;
        }
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    case 0x42:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        if (g_game.mode == 5) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = 6;
        }
        g_menuFlow.SetState(kMenuStateLoading, 0);
        break;
    }
}

// FUNCTION: 0x0006af90 ?OnButton@CB3OnlineEndOfRaceState@@
// Button handler of the post-race step: 0x41-0x47 drive the status screen prompts or leave to the
// front end (0x41/0x42 set the m_returnToLobby flag first); pad codes 0..3 leave the step or advance the
// game mode depending on its replay type.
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
        CFlowModeView *flowMode = (CFlowModeView *)g_game.current->mode;
        switch (flowMode->GetOnlineGameModeType()) {
        case 0:
        case 2:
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
        switch (((CFlowModeView *)g_game.current->mode)->GetOnlineGameModeType()) {
        case 0:
        case 2:
            g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
            g_game.LeaveFor(&g_frontEnd);
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        case 4:
            Enter0();
            break;
        case 3:
            AdvanceMode();
            break;
        case 5:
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
// Adds a lobby slot (id, name, flags set, +0x40/+0x44 = -1) for every connected player that has none.
void AddMissingPlayers()
{
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CNetPlayerNameView *p = (CNetPlayerNameView *)g_netSession.m_players[i];
        if (!p)
            continue;
        int id = p->m_id;
        if (!FindSlotInline(id)) {
            SNetSlot *slot = &g_netSession.m_slots[++g_netSession.m_numSlots - 1];
            slot->id = p->m_id;
            strncpy(slot->name, p->Name(), 0x10);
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
// The button prompts shown for the current step. For any other m_mode the result is unset, in the original too.
unsigned __int64 CB3OnlineEndOfRaceState::StatusMaskA(CFlowModeView *mode)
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
            if (mode->GetNumRoundsPlayed() >= g_game.current->GetLapCount())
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
// The same for replay type 3; no prompts while g_worldReady is clear.
unsigned __int64 CB3OnlineEndOfRaceState::StatusMaskB(CFlowModeView *mode)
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
            if (mode->GetNumRoundsPlayed() >= g_game.current->GetLapCount())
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
