// Shared stand-ins for the game-mode TUs: every CB3StageLogic virtual that the TU under test
// doesn't define, selected by NEED_* / HAVE_* macros, plus the placeholder slots.
#include "gamemodes/gamemode.h"
#include "gamemodes/offlinemodes.h"

static int s_modeSink;
void CB3StageLogic::Construct() { s_modeSink = 0; }
bool CB3StageLogic::Prepare() { s_modeSink = 1; return true; }
void CB3StageLogic::Update() { s_modeSink = 2; }
void CB3StageLogic::UpdateCameras() { s_modeSink = 3; }
void CB3StageLogic::Release() { s_modeSink = 4; }
void CB3StageLogic::Destruct() { s_modeSink = 5; }
void CB3StageLogic::StartLoadingTrack() { s_modeSink = 6; }
#ifndef HAVE_BASE_V08
bool CB3StageLogic::HasStageFinished() { s_modeSink = 8; return s_modeSink != 0; }
#endif
bool CB3StageLogic::StartReplay() { s_modeSink = 9; return false; }
int  CB3StageLogic::GetHUDType() { s_modeSink = 10; return 10; }
int  CB3StageLogic::GetRacePositionType() { return s_modeSink; }
int  CB3StageLogic::GetResultsPageType() { return s_modeSink + 12; }
#ifndef HAVE_GM007_SLOTS
int  CB3StageLogic::GetAIMode() { return s_modeSink + 14; }
#endif
#ifndef HAVE_GAMEOBJ_SLOTS
int  CB3StageLogic::GetCheckpointMarkerFlags() { return s_modeSink + 15; }
int  CB3StageLogic::GetScoreModeFlags() { return s_modeSink + 16; }
#endif
const unsigned short *CB3StageLogic::GetResultsPageString() { s_modeSink = 17; return 0; }
#ifndef HAVE_COL_V19
void CB3StageLogic::OnPreCrashReset(CCarEntity *) { s_modeSink = 19; }
#endif
void CB3StageLogic::OnPostCrashReset(CCarEntity *) { s_modeSink = 20; }
#ifndef HAVE_GM007_SLOTS
void CB3StageLogic::OnNonFatalCollision(CCarEntity *, CB3TrafficVehicle *) { s_modeSink = 21; }
void CB3StageLogic::OnPropHit(CCarEntity *) { s_modeSink = 22; }
#endif
void CB3StageLogic::OnTakedown(CRacer *, CRacer *) { s_modeSink = 23; }
void CB3StageLogic::OnBoostStart(CCarEntity *) { s_modeSink = 24; }
bool CB3StageLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { s_modeSink = 25; return false; }
void CB3StageLogic::OnRaceCarStartNewLap(CRacer *) { s_modeSink = 26; }
void CB3StageLogic::UpdateLoading() { s_modeSink = 28; }
void CB3StageLogic::OnPlayerCarDeath(CRacer *) { s_modeSink = 29; }
void CB3StageLogic::OnNetworkCarDeath(CRacer *) { s_modeSink = 30; }
#ifndef HAVE_GM007_SLOTS
void CB3StageLogic::OnRaceCarFinished(CRacer *, int) { s_modeSink = 31; }
#endif
void CB3StageLogic::OnGameOwnerChanged(int, int) { s_modeSink = 32; }
#ifndef HAVE_BASE_V33
bool CB3StageLogic::ClearUpCrash(int) { s_modeSink = 33; return false; }
#endif
bool CB3StageLogic::PlayerCarShouldResetAtFrontOfPack() { return s_modeSink == 34; }
bool CB3StageLogic::CarsBecomeFragileAfterBeingSlammed() { return s_modeSink == 35; }
int  CB3StageLogic::GetOfflineGameModeType() { return s_modeSink + 36; }
#ifndef HAVE_GAMEOBJ_SLOTS
int  CB3StageLogic::GetOnlineGameModeType() { return s_modeSink + 37; }
#endif
bool CB3StageLogic::IsTurnBased() { return s_modeSink == 38; }
bool CB3StageLogic::IsCooperative() { return s_modeSink == 39; }
bool CB3StageLogic::IsCrashBattle() { return s_modeSink == 40; }
bool CB3StageLogic::IsCrashIntroPlaying() { return s_modeSink == 41; }
bool CB3StageLogic::UseCrashBattleScoring() { return s_modeSink == 42; }
bool CB3StageLogic::IsCrashType() { return s_modeSink == 45; }
bool CB3StageLogic::HasRollingStart() { return s_modeSink == 46; }
bool CB3StageLogic::DisplayDollarValuesAboveTraffic() { return s_modeSink == 47; }
bool CB3StageLogic::DoAfterTouchNotSlowMo() { return s_modeSink == 48; }
void CB3StageLogic::SetGameModeStatusMessageDelivered(unsigned short, int) { s_modeSink = 49; }
void CB3StageLogic::SetGameModeStatusMessageArrived(int, unsigned char) { s_modeSink = 50; }
void CB3StageLogic::LeaveLobby() { s_modeSink = 51; }
bool CB3StageLogic::AllowRestartButton() { s_modeSink = 52; return false; }
bool CB3StageLogic::CanEndEarly() { return s_modeSink == 53; }
void CB3StageLogic::SetFirstResultsPageContinuePressed() { s_modeSink = 54; }
void CB3StageLogic::SetSecondResultsPageContinuePressed() { s_modeSink = 55; }
#ifndef HAVE_GM007_SLOTS
unsigned char CB3StageLogic::IsUsingTakedownCamera(int i) { return (unsigned char)(s_modeSink + i); }
#endif
int  CB3StageLogic::GetTotalScore() { return s_modeSink + 58; }
void CB3StageLogic::IncrementTotalScore(int value) { s_modeSink = value; }
bool CB3StageLogic::AllResultsAreIn() { return s_modeSink == 61; }
int  CB3StageLogic::GetNumRoundsPlayed() { s_modeSink = 62; return 62; }
#ifndef HAVE_ONRACERRESULT
void CB3StageLogic::OnCrashStart(CCarEntity *, const CRaceResult *) { s_modeSink = 18; }
#endif
void CB3StageLogic::OnIntroFinished() { s_modeSink = 7; }
int  CB3StageLogic::GetTitleType() { return s_modeSink; }
#ifndef HAVE_GAMEOBJ_SLOTS
float CB3StageLogic::GetBoostEarnScale() { return 1.0f; }
#endif
#ifndef HAVE_SLOT44
bool CB3StageLogic::IsRoadRage() { return s_modeSink != 0; }
#endif
#ifndef HAVE_RESETFORRACE
void CB3StageLogic::OnWorldPrepared() { s_modeSink = 27; }
#endif
#ifndef HAVE_SLOT60
int  CB3StageLogic::AssignStartPositionIndex(int value) { return value + s_modeSink; }
#endif
#ifndef HAVE_RESETFORRACE_C
void COnlineCrashMode::OnWorldPrepared() { s_modeSink = 28; }
#endif
#ifdef NEED_GETQUERYVALUE
void CB3StageLogic::GetGameModeScore(int, const CB3FinishedScore *, int *) {}
#endif
#ifdef NEED_SLOT63
bool CB3StageLogic::IsAftermathPlaying() { return false; }
#endif
#if defined(NEED_BOTHKINDZERO) && !defined(HAVE_GAMEOBJ_SLOTS)
bool CModeSlotsBase::UseTakedownCamera(const CRacer *, const CRacer *) { return false; }
#endif
#ifndef HAVE_DRAINBOOST
static int s_drainSink;
void CB3StageLogic::DamageRaceCar(CRacer *, CRacer *, int reason) { s_drainSink = reason; }
#endif
#ifdef NEED_BOTHKINDZERO_B
bool CB3Offline2PRoadRageLogic::UseTakedownCamera(const CRacer *, const CRacer *) { return false; }
#endif

// Group C mode 0x3A9280's overrides, for the drivers that don't test them (HAVE_MODEC_<name> skips one).
#ifdef NEED_MODEC
#ifndef HAVE_MODEC_V00
void COnlineStateMode::Construct() { s_modeSink = 100; }
#endif
#ifndef HAVE_MODEC_V01
bool CB3OnlineCompCrashLogic::Prepare() { s_modeSink = 101; return true; }
#endif
#ifndef HAVE_MODEC_V02
void CB3OnlineCompCrashLogic::Update() { s_modeSink = 102; }
#endif
#ifndef HAVE_MODEC_V04
void COnlineJointCrashMode::Release() { s_modeSink = 104; }
#endif
#ifndef HAVE_MODEC_V05
void COnlineStateMode::Destruct() { s_modeSink = 105; }
#endif
#ifndef HAVE_MODEC_V33
bool COnlineJointCrashMode::ClearUpCrash(int) { s_modeSink = 133; return false; }
#endif
#ifndef HAVE_MODEC_OnQuit
void CB3OnlineCompCrashLogic::OnIntroFinished() { s_modeSink = 107; }
#endif
#ifndef HAVE_MODEC_V32
void CB3OnlineCompCrashLogic::OnGameOwnerChanged(int, int) { s_modeSink = 132; }
#endif
#ifndef HAVE_MODEC_V49
void CB3OnlineCompCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int) { s_modeSink = 149; }
#endif
#ifndef HAVE_MODEC_V50
void CB3OnlineCompCrashLogic::SetGameModeStatusMessageArrived(int, unsigned char) { s_modeSink = 150; }
#endif
#ifndef HAVE_MODEC_V51
void CB3OnlineCompCrashLogic::LeaveLobby() { s_modeSink = 151; }
#endif
#ifndef HAVE_MODEC_V52
bool CB3OnlineCompCrashLogic::AllowRestartButton() { s_modeSink = 152; return false; }
#endif
#endif

// The overrides the online group C base (CB3OnlineStageLogic) adds (HAVE_COL_<name> skips one).
#if defined(NEED_MODEC) || defined(NEED_MODE98)
#ifndef HAVE_MODEC_ResetState
void CB3OnlineStageLogic::Construct() { s_modeSink = 153; }           // 0x29B40 ResetState (esc56: virtual)
#endif
#ifndef HAVE_MODEC_Func_29BF0
void CB3OnlineStageLogic::OnIntroFinished() { s_modeSink = 154; }        // 0x29BF0 (esc56: virtual)
#endif
#ifndef HAVE_COL_V28
void CB3OnlineStageLogic::UpdateLoading() { s_modeSink = 228; }
#endif
#ifndef HAVE_COL_OnRacerResult
void COnlineCrashMode::OnCrashStart(CCarEntity *, const CRaceResult *) { s_modeSink = 218; }
#endif
#ifndef HAVE_COL_GetQueryValue
void COnlineCrashMode::GetGameModeScore(int, const CB3FinishedScore *, int *) { s_modeSink = 257; }
#endif
#endif

// Group C mode 0x3A98A0's overrides (HAVE_M98_<name> skips one).
#ifdef NEED_MODE98
#ifndef HAVE_M98_V00
void CB3OnlineTurnBasedCrashLogic::Construct() { s_modeSink = 300; }
#endif
#ifndef HAVE_M98_V01
bool CB3OnlineTurnBasedCrashLogic::Prepare() { s_modeSink = 301; return true; }
#endif
#ifndef HAVE_M98_V02
void CB3OnlineTurnBasedCrashLogic::Update() { s_modeSink = 302; }
#endif
#ifndef HAVE_M98_V05
void CB3OnlineTurnBasedCrashLogic::Destruct() { s_modeSink = 305; }
#endif
#ifndef HAVE_M98_V09
bool CB3OnlineTurnBasedCrashLogic::StartReplay() { s_modeSink = 309; return false; }
#endif
#ifndef HAVE_M98_V10
int  CB3OnlineTurnBasedCrashLogic::GetHUDType() { s_modeSink = 310; return 0; }
#endif
#ifndef HAVE_M98_V33
bool CB3OnlineTurnBasedCrashLogic::ClearUpCrash(int) { s_modeSink = 333; return false; }
#endif
#ifndef HAVE_M98_V49
void CB3OnlineTurnBasedCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int) { s_modeSink = 349; }
#endif
#ifndef HAVE_M98_V50
void CB3OnlineTurnBasedCrashLogic::SetGameModeStatusMessageArrived(int, unsigned char) { s_modeSink = 350; }
#endif
#ifndef HAVE_M98_V51
void CB3OnlineTurnBasedCrashLogic::LeaveLobby() { s_modeSink = 351; }
#endif
#ifndef HAVE_M98_V03
void CB3OnlineTurnBasedCrashLogic::UpdateCameras() { s_modeSink = 303; }
#endif
#ifndef HAVE_M98_V04
void CB3OnlineTurnBasedCrashLogic::Release() { s_modeSink = 304; }
#endif
#ifndef HAVE_M98_OnQuit
void CB3OnlineTurnBasedCrashLogic::OnIntroFinished() { s_modeSink = 307; }
#endif
#ifndef HAVE_M98_V32
void CB3OnlineTurnBasedCrashLogic::OnGameOwnerChanged(int, int) { s_modeSink = 332; }
#endif
#ifndef HAVE_M98_V52
bool CB3OnlineTurnBasedCrashLogic::AllowRestartButton() { s_modeSink = 352; return false; }
#endif
#ifndef HAVE_M98_ClearFlags
void CB3OnlineTurnBasedCrashLogic::ClearFlags() { s_modeSink = 399; }
#endif
#endif

// esc20: the tiny slot bodies that are now virtual overrides. Each one is defined by
// src/game/gameobj.cpp (HAVE_GAMEOBJ_SLOTS) or src/gamemodes/crashmode.cpp (HAVE_GM007_SLOTS);
// these copies let any driver that emits one of the mode vtables link.
#ifndef HAVE_GAMEOBJ_SLOTS
unsigned char CB3OnlineStageLogic::IsUsingTakedownCamera(int) { return false; }
int  CB3OnlineStageLogic::GetOfflineGameModeType() { return 7; }
void CB3OnlineStageLogic::SetFirstResultsPageContinuePressed() { m_firstContinuePressed = true; }
void CB3OnlineStageLogic::SetSecondResultsPageContinuePressed() { m_secondContinuePressed = true; }
int  COnlineJointCrashMode::GetTotalScore() { return m_totalScore; }
void COnlineJointCrashMode::IncrementTotalScore(int value) { m_totalScore += value; }
void CB3OnlineTurnBasedCrashLogic::IncrementTotalScore(int value) { m_totalScore += value; }
bool CB3OfflineSingleCrashLogic::IsCrashIntroPlaying() { return m_state == 1 || m_state == 4; }
int  CB3OnlineCompCrashLogic::GetHUDType() { return 15; }
int  CB3OnlineCompCrashLogic::GetTitleType() { return 19; }
int  CB3OnlineCompCrashLogic::GetNumRoundsPlayed() { return m_numRoundsPlayed; }
int  CB3OnlineTurnBasedCrashLogic::GetTitleType() { return 20; }
int  CB3OnlineTurnBasedCrashLogic::GetTotalScore() { return m_totalScore; }
bool CB3OnlineTurnBasedCrashLogic::AllResultsAreIn() { return m_allResultsAreIn; }
int  CB3OnlineTurnBasedCrashLogic::GetNumRoundsPlayed() { return m_numRoundsPlayed; }
int  CB3OnlineCoOpCrashLogic::GetHUDType() { return 13; }
int  CB3OnlineSingleRaceLogic::GetTitleType() { return 16; }
int  CB3OnlineRoadRageRaceLogic::GetTitleType() { return 17; }
int  CB3Offline2PRoadRageLogic::GetHUDType() { return 8; }
int  CB3OfflineBurningLapLogic::GetCheckpointMarkerFlags() { return 18; }
bool CB3Offline2PCrashPartyLogic::IsTurnBased() { return s_modeSink == 138; }
bool CModeSlots::CanAdjustCameras() { return m_state == 2; }
bool CB3OfflineSingleCrashLogic::CanAdjustCameras() { return m_state == 3; }
#endif
#ifndef HAVE_GM007_SLOTS
void CB3OfflineBurningLapLogic::Construct() { s_modeSink = 500; }
void CModeRaceSlots::Construct() { s_modeSink = 700; }
void CB3OfflineRoadRageLogic::GetGameModeScore(int, const CB3FinishedScore *, int *out) { *out = 957; }
void CB3OfflineSingleCrashLogic::GetGameModeScore(int, const CB3FinishedScore *, int *out) { *out = 957; }
void CModeSlots::Release() { m_finished = false; m_state = 0; m_worldPrepared = false; }
bool CB3OfflineBurningLapLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return false; }
float CB3OfflineBurningLapLogic::GetBoostEarnScale() { return 3.0f; }
void CB3OfflineSingleCrashLogic::Construct() { m_stageFinished = false; m_state = 0; }
void CB3OfflineSingleCrashLogic::Release() { m_stageFinished = false; m_state = 0; m_worldPrepared = false; }
bool CB3OfflineSingleCrashLogic::HasStageFinished() { return m_stageFinished; }
bool CB3OfflineSingleCrashLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return true; }
bool CB3OfflineSingleCrashLogic::IsAftermathPlaying() { return m_state == 4; }
int  CB3OfflineSingleCrashLogic::GetHUDType() { return 10; }
int  CB3Offline2PCrashPartyLogic::GetHUDType() { return 14; }
int  CB3OfflineSingleRaceLogic::GetRacePositionType() { return 2; }
bool CB3OfflineRoadRageLogic::Prepare() { return m_playerCanBeWrecked; }
void CB3OfflineBurningLapLogic::OnTakedown(CRacer *, CRacer *) { s_modeSink = 523; }
void CB3OfflineBurningLapLogic::OnRaceCarStartNewLap(CRacer *) { s_modeSink = 526; }
bool CB3OfflineBurningLapLogic::CanEndEarly() { return s_modeSink == 553; }
void CB3OfflineLapEliminatorLogic::OnRaceCarStartNewLap(CRacer *) { s_modeSink = 626; }
void CB3OfflineRoadRageLogic::OnTakedown(CRacer *, CRacer *) { s_modeSink = 723; }
void CB3OfflineRoadRageLogic::OnPlayerCarDeath(CRacer *) { s_modeSink = 729; }
bool CB3OfflineRoadRageLogic::ClearUpCrash(int) { return s_modeSink == 733; }
void CModeSlots::OnTakedown(CRacer *, CRacer *) { s_modeSink = 823; }
void CModeSlotsBase::OnTakedown(CRacer *, CRacer *) { s_modeSink = 923; }      // 0x278B0 (esc680)
void CModeSlots::OnPostCrashReset(CCarEntity *) { s_modeSink = 520; }
void CB3OfflineSingleCrashLogic::OnPostCrashReset(CCarEntity *) { s_modeSink = 620; }
#endif
#ifndef HAVE_GM013_SLOTS
// esc20: the gamemodes/onlinemode slot overrides (HAVE_GM013_SLOTS: the TU defines them).
void COnlineStateMode::UpdateCameras() { s_modeSink = 903; }
void COnlineStateMode::OnGameOwnerChanged(int, int) { s_modeSink = 932; }
void CB3OnlineStageLogic::OnPostCrashReset(CCarEntity *) { s_modeSink = 920; }
void CB3OnlineStageLogic::OnTakedown(CRacer *, CRacer *) { s_modeSink = 923; }
bool CB3OnlineStageLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return s_modeSink == 925; }
bool CB3OnlineRoadRageRaceLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return s_modeSink == 1025; }
void CB3OnlineRoadRageRaceLogic::OnPostCrashReset(CCarEntity *) { s_modeSink = 1020; }
void CB3OnlineRoadRageRaceLogic::OnPlayerCarDeath(CRacer *) { s_modeSink = 1029; }
void CB3OnlineRoadRageRaceLogic::OnTakedown(CRacer *, CRacer *) { s_modeSink = 1023; }
void CB3OnlineRoadRageRaceLogic::OnRaceCarFinished(CRacer *, int) { s_modeSink = 1031; }
const unsigned short *CB3OnlineTurnBasedCrashLogic::GetResultsPageString() { s_modeSink = 1117; return 0; }
#endif
