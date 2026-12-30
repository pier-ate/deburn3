// CB3StageLogic: the rules of a game mode, the one class through which the rest of the program asks what kind of event is
// running and tells it what has happened. The stage that runs points at it (CStageBase::mode, app/stagebase.h).
// The classes of the sixteen modes are in gamemodes/gamemode.h (online) and gamemodes/offlinemodes.h.
// This header needs no other but a list of constants, so that a file which only calls the rules can include it.
//
// "Folded into 0x..." and "ICF" (identical code folding): the linker keeps one copy of functions with the same code, so
// unrelated functions can have the same address.
#ifndef GAMEMODES_STAGELOGIC_H
#define GAMEMODES_STAGELOGIC_H

#include "game/gamemodes.h"             // OFFLINETYPE_, ONLINETYPE_

struct CCarEntity;                      // a car (vehicle/carentity.h)
struct CB3TrafficVehicle;
struct CRacer;                          // who drives it (game/racers.h)
struct CRaceResult;
struct CRaceEvent;
struct CB3FinishedScore;

// GetTitleType: which name of the event the info screen shows (CB3ChallengeInfoPage::Open, frontend/screens/raceintro.cpp).
enum EEventTitle
{
    EVENTTITLE_RACE              = 0,       // the first seven: events of the World Tour
    EVENTTITLE_BURNING_LAP       = 1,
    EVENTTITLE_ROAD_RAGE         = 2,
    EVENTTITLE_FACE_OFF          = 3,       // a race against one rival
    EVENTTITLE_ELIMINATOR        = 4,
    EVENTTITLE_GRAND_PRIX        = 5,       // a series of several races
    EVENTTITLE_CRASH             = 6,
    EVENTTITLE_SINGLE_RACE       = 7,       // single events
    EVENTTITLE_TIME_ATTACK       = 8,
    EVENTTITLE_SINGLE_ROAD_RAGE  = 9,
    EVENTTITLE_SINGLE_CRASH      = 10,
    EVENTTITLE_SPLIT_RACE        = 11,      // two players on one console
    EVENTTITLE_SPLIT_ROAD_RAGE   = 12,
    EVENTTITLE_TEAM_CRUSH        = 13,
    EVENTTITLE_DOUBLE_IMPACT     = 14,
    EVENTTITLE_CRASH_PARTY       = 15,
    EVENTTITLE_ONLINE_RACE       = 16,
    EVENTTITLE_ONLINE_ROAD_RAGE  = 17,
    EVENTTITLE_ONLINE_TEAM_CRUSH = 18,
    EVENTTITLE_ONLINE_DOUBLE_IMPACT = 19,
    EVENTTITLE_ONLINE_CRASH_PARTY   = 20
};

// GetHUDType, CB3HUDManager::hudLayout: which widgets the race's HUD has (CB3HUDManager::PrepareNormalComponents).
enum EHudType
{
    HUDTYPE_NONE                = 0,        // the aftermath of a crash event
    HUDTYPE_RACE                = 1,
    HUDTYPE_SPLIT_RACE          = 2,
    HUDTYPE_ONLINE_RACE         = 3,
    HUDTYPE_SERIES_BURNING_LAP  = 4,        // of the World Tour
    HUDTYPE_SINGLE_BURNING_LAP  = 5,
    HUDTYPE_ELIMINATOR          = 6,
    HUDTYPE_ROAD_RAGE           = 7,
    HUDTYPE_SPLIT_ROAD_RAGE     = 8,
    HUDTYPE_ONLINE_ROAD_RAGE    = 9,
    HUDTYPE_CRASH               = 10,
    HUDTYPE_ONLINE_CRASH_TURNS  = 11,       // Crash Party
    HUDTYPE_CRASH_UNUSED        = 12,       // like 10; no mode asks for it
    HUDTYPE_ONLINE_CRASH_COOP   = 13,       // Team Crush
    HUDTYPE_SPLIT_CRASH         = 14,
    HUDTYPE_ONLINE_CRASH_COMP   = 15        // Double Impact
};

// GetResultsPageType.
enum EResultsPage
{
    RESULTSPAGE_CRASH      = 0,             // a crash event
    RESULTSPAGE_RACE       = 1,
    RESULTSPAGE_LAPS       = 2,             // burning lap, time attack
    RESULTSPAGE_ROAD_RAGE  = 3,
    RESULTSPAGE_ELIMINATOR = 4
};

// The first argument of OnRaceCarCollision: how two racers' cars touch.
enum ERaceContact
{
    RACECONTACT_TOUCHING    = 1,            // a plain bump
    RACECONTACT_GRINDING    = 2,            // side by side for a while
    RACECONTACT_LIGHT_SLAM  = 3,            // side swipe ("trading paint")
    RACECONTACT_LIGHT_SHUNT = 4,            // from behind
    RACECONTACT_SLAM        = 5,
    RACECONTACT_SHUNT       = 6
};

// The bits of GetScoreModeFlags.
enum EScoreModeFlags
{
    SCOREMODE_EVENTS    = 1,                // score events give points
    SCOREMODE_TAKEDOWNS = 2                 // takedowns do
};

class CB3StageLogic
{
public:
    // All 65 slots in order. A slot that every mode overrides is pure; most of the other defaults stand in game/gameobj.cpp.
    virtual void Construct() = 0;                       // slot 0
    virtual bool Prepare() = 0;                         // slot 1: the stage begins (called by the base's CStageBase::Prepare)
    virtual void Update() = 0;                          // slot 2: per frame, the mode's state machine
    virtual void UpdateCameras() = 0;                   // slot 3: per frame, at the end of the stage's Update
    virtual void Release() = 0;                         // slot 4: the stage ends
    virtual void Destruct();                            // slot 5
    virtual void StartLoadingTrack();                   // slot 6
    virtual void OnIntroFinished() = 0;                          // slot 7 (+0x1C): the intro is over: the clock runs and the players' cameras take over
    virtual bool HasStageFinished();                    // slot 8, 0x2BC90 (most modes: m_finished): the event is over: on to the replay, online back to the menus
    virtual bool StartReplay();                         // slot 9, 0x23C10 (base): sets the mode up for the replay; false = there is none
    virtual int  GetHUDType() = 0;                      // slot 10: which set of widgets CB3HUDManager shows (its hudLayout)
    virtual int  GetRacePositionType();                 // slot 11 (+0x2C): how the tags over the rivals' cars look, ETagStyle (vehicle/raceposition.h); not how they are ranked
    virtual int  GetResultsPageType();                  // slot 12: how OnRaceFinished (frontend/raceresults.cpp) fills the results page
    virtual int  GetTitleType() = 0;                    // slot 13 (+0x34): the name of the event the front end shows
    virtual int  GetAIMode();                           // slot 14, 0x24B90 (base: 0): how the AI drives; 1 in road rage
    virtual int  GetCheckpointMarkerFlags();            // slot 15, 0x17740 (base: 3): which markers over the road are shown (vehicle/eventmarkers.cpp)
    virtual int  GetScoreModeFlags();                   // slot 16 (+0x40), 0x15590 (base: -1): bit 0: score events give points, bit 1: takedowns do
    virtual const unsigned short *GetResultsPageString();   // slot 17, 0x24B90 (base: 0): the text of the help bar while the results or a replay are shown (Crash Party)
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result);              // slot 18: a car starts to crash
    virtual void OnPreCrashReset(CCarEntity *car);      // slot 19, 0x29D10 (base): the crash is over, the car is about to be put back on the road
    virtual void OnPostCrashReset(CCarEntity *car) = 0; // slot 20: the car is back on the road
    virtual void OnNonFatalCollision(CCarEntity *car, CB3TrafficVehicle *vehicle);      // slot 21, 0x273D0 (base): a car has hit traffic and goes on
    virtual void OnPropHit(CCarEntity *car);            // slot 22, 0x249B0 (nothing in every mode)
    virtual void OnTakedown(CRacer *victim, CRacer *attacker) = 0;                      // slot 23
    virtual void OnBoostStart(CCarEntity *car);         // slot 24, 0x249B0 (nothing in every mode)
    // slot 25: two racers' cars touch. kind: ERaceContact; strength: 0 to 1. Returns whether the hit counts.
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength) = 0;
    virtual void OnRaceCarStartNewLap(CRacer *racer);   // slot 26
    virtual void OnWorldPrepared();                     // slot 27, 0x241E0 (base): the world is loaded: resets the players' timers and the race's counters
    virtual void UpdateLoading();                       // slot 28: per frame while the world loads
    virtual void OnPlayerCarDeath(CRacer *racer);       // slot 29: road rage: a local player's car is wrecked for good
    virtual void OnNetworkCarDeath(CRacer *racer);      // slot 30: the same for a player on another console
    virtual void OnRaceCarFinished(CRacer *racer, int reason);                          // slot 31, 0x24BA0 (base): `reason` is a FINISH_ value
    virtual void OnGameOwnerChanged(int oldOwner, int newOwner);                        // slot 32: the host of an online game has changed (player ids)
    virtual bool ClearUpCrash(int racerIndex);          // slot 33: a racer's crash ends; true = put the crashed cars back at once (false in the crash modes, and for a player who is out of an eliminator or wrecked in a road rage)
    virtual bool PlayerCarShouldResetAtFrontOfPack();   // slot 34 (false in every mode)
    virtual bool CarsBecomeFragileAfterBeingSlammed();  // slot 35 (true in the road rages with several players)
    virtual int  GetOfflineGameModeType();              // slot 36 (+0x90): OFFLINETYPE_, base: the crash mode
    virtual int  GetOnlineGameModeType();               // slot 37 (+0x94), 0x15600: ONLINETYPE_, base: offline
    virtual bool IsTurnBased();                         // slot 38 (+0x98)
    virtual bool IsCooperative();                       // slot 39 (+0x9C)
    virtual bool IsCrashBattle();                       // slot 40 (+0xA0)
    virtual bool IsCrashIntroPlaying();                 // slot 41 (+0xA4): offline crash modes: the intro runs, or the aftermath
    virtual bool UseCrashBattleScoring();               // slot 42 (+0xA8): the damage a crash adds is shared out between the players
    virtual float GetBoostEarnScale();                  // slot 43 (+0xAC), 0x155A0 (base: 1.0): used by CBoostBar::Add
    virtual bool IsRoadRage();                          // slot 44 (+0xB0)
    virtual bool IsCrashType();                         // slot 45 (+0xB4)
    virtual bool HasRollingStart();                          // slot 46 (+0xB8): offline races and road rage, which begin with a rolling start; false for crash and online
    virtual bool DisplayDollarValuesAboveTraffic();     // slot 47 (false in every mode)
    virtual bool DoAfterTouchNotSlowMo();               // slot 48
    virtual void SetGameModeStatusMessageDelivered(unsigned short stamp, int playerId); // slot 49 (online): a player has answered our message, taken or refused (HandleModeValueDelivered)
    virtual void SetGameModeStatusMessageArrived(int playerId, unsigned char status);   // slot 50 (online)
    virtual void LeaveLobby();                          // slot 51 (online): called when an online game is set up; resets the rounds and scores
    virtual bool AllowRestartButton();                  // slot 52 (online): this console may order the next round, after the last one the way back to the lobby
    virtual bool CanEndEarly();                         // slot 53 (+0xD4): the pause menu offers a row to stop here (burning lap)
    virtual void SetFirstResultsPageContinuePressed();  // slot 54 (online)
    virtual void SetSecondResultsPageContinuePressed(); // slot 55 (online)
    virtual unsigned char IsUsingTakedownCamera(int player);    // slot 56, 0x278A0 (offline: STakedownShow::active); 0 online
    virtual void GetGameModeScore(int playerId, const CB3FinishedScore *score, int *out);   // slot 57, 0x241D0 (base): the number the mode ranks by
    virtual int  GetTotalScore();                       // slot 58 (online crash): the score of all rounds
    virtual void IncrementTotalScore(int value);        // slot 59
    virtual int  AssignStartPositionIndex(int racerIndex);      // slot 60, 0x242D0 (base: the same number): a racer's place on the grid
    virtual bool AllResultsAreIn();                     // slot 61 (+0xF4)
    virtual int  GetNumRoundsPlayed();                  // slot 62 (+0xF8)
    virtual bool IsAftermathPlaying();                  // slot 63, 0x23C10 (base: false)
    virtual void DamageRaceCar(CRacer *racer, CRacer *attacker, int reason);            // slot 64, 0x23C20 (base): `reason` is an EDamageType
    // The online modes' tables end here; the offline modes have two more (CModeSlotsBase, offlinemodes.h).

    bool  m_finished;                   // +0x04
    bool  m_worldPrepared;              // +0x05
    bool  m_scoresSwapped;              // +0x06 a score stealer has swapped the crash scores (CRacerEndBlock::SwapStolenScores)
    char  m_pad07;
    // Per local player, set by OnWorldPrepared, B and C again after a crash (OnPostCrashReset). No reader found: probably the remains
    // of a rule that was taken out.
    float m_timerA[2];                  // +0x08 0
    float m_timerB[2];                  // +0x10 10.0, after a crash 4.0
    float m_timerC[2];                  // +0x18 4.0

    // 0x000242E0 (this=ECX, ret 8): counts a takedown by `racer` and checks the goals. `event` is really the victim's CRacer.
    void RecordGoals(const CRaceEvent *event, CRacer *racer);
};

#endif
