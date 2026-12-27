// The menu-flow state CB3OnlineEndOfRaceState (g_menuFlow+0x178, size 0x30) as the functions of
// src/frontend/flow/afterrace.cpp see it: the online results step, which follows the game
// mode's replay/ghost type and shows a status mask on the screen at g_screenMgr+0xD28.
#ifndef FRONTEND_AFTERRACE_H
#define FRONTEND_AFTERRACE_H

#include "cg1/statemachine.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/fescreen.h"
#include "game/raceobj.h"

// The game-mode rules object (g_game.current->mode, CB3StageLogic in gamemodes/gamemode.h) with the
// slots this state uses typed: slots 37, 38, 62 return int and 52, 61 bool.
class CFlowModeView
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void V07();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual void GetOfflineGameModeType();
    virtual int  ReplayType();          // slot 37 (+0x94): 3 and 4 are the online replay types
    virtual int  IsTurnBased();              // slot 38 (+0x98)
    virtual void IsCooperative(); virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring();
    virtual void V43(); virtual void IsRoadRage(); virtual void IsCrashType(); virtual void V46();
    virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered(); virtual void SetGameModeStatusMessageArrived();
    virtual void LeaveLobby();
    virtual bool AllowRestartButton();              // slot 52 (+0xD0)
    virtual void CanEndEarly();
    virtual void SetFirstResultsPageContinuePressed();              // slot 54 (+0xD8)
    virtual void SetSecondResultsPageContinuePressed();              // slot 55 (+0xDC)
    virtual void IsUsingTakedownCamera(); virtual void GetGameModeScore(); virtual void GetTotalScore(); virtual void IncrementTotalScore();
    virtual void AssignStartPositionIndex();
    virtual bool AllResultsAreIn();              // slot 61 (+0xF4)
    virtual int  GetNumRoundsPlayed();              // slot 62 (+0xF8): compared with the lap count

    char pad004[0x73 - 4];
    bool m_flag73;                      // +0x73
};

// The class CB3OnlineEndOfRaceState itself lives in menuflow.h (it is a member of CB3MenuFlowFSM).

// 0x6B110: starts a step (kind 0..2: 2 enters step 1 with Enter0, the others Enter1); this in ECX,
// kind in EAX.
void FlowStartStep(int kind, CB3OnlineEndOfRaceState *self);
// 0x6B200: tells the lobby to refresh ownership when the screen is online; returns a fixed mask.
unsigned __int64 FlowLobbyMask();

// 0x877D0 (screens/posteventpage): sets the status mask of a screen (screen=EAX, mask on the stack, ret 8).
// 0x89DC0 (screens/choicescreen): flag=AL, screen on the stack (ret 4).
void __stdcall ScreenSetMask(CB3PostEventPage *screen, unsigned __int64 mask);
// 0x89DC0 is CB3ReplayPage::Prepare (screenmgr.h, screens/choicescreen).
inline void ScreenRefresh(bool flag, CB3ReplayPage *screen) { screen->Prepare(flag); }

// 0x6B130 (no arguments, goes over the players); 0x88890 / 0x8B210 (mask=EAX, screen on the
// stack, ret 4; screens/posteventpage / CB3RoadRageResultsPage).
void AddMissingPlayers();
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen);
bool __stdcall PrepareRoadRageResultsPage(int mask, CB3RoadRageResultsPage *screen);

// 0xFEEE0 (src/net/recentplayers.cpp)
bool NetAllPlayersFinished();

#endif
