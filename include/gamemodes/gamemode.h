// The rules of a game mode: what starts and ends an event, what gives and takes boost and points. CB3StageLogic is the base
// class; the five online modes are below it, the eleven offline ones in gamemodes/offlinemodes.h. One object of each lies in
// g_game, and an event's set-up (src/game/eventrecords.cpp) picks one. More in docs/research/classes.md section 4.
//
// The modes by the address of their function table, which some comments use:
//   offline  0x3A9048 CB3OfflineBurningLapLogic      0x3A9170 CB3OfflineSingleCrashLogic    0x3A93E8 CB3Offline2PCrashPartyLogic
//            0x3A9650 CB3OfflineCrashPartyLogic      0x3A9770 CB3OfflineSingleRaceLogic     0x3A99A8 CB3OfflineRoadRageLogic
//            0x3A9B18 CB3Offline2PRoadRageLogic      0x3A9C40 CB3OfflineTeamCrashLogic      0x3A9D50 CB3OfflineLapEliminatorLogic
//            0x3A9FB8 CB3Offline2PRaceLogic          0x3AA130 CB3OfflineCrashBattleLogic
//   online   0x3A9280 CB3OnlineCompCrashLogic        0x3A9528 CB3OnlineSingleRaceLogic      0x3A98A0 CB3OnlineTurnBasedCrashLogic
//            0x3A9EA0 CB3OnlineCoOpCrashLogic        0x3AA240 CB3OnlineRoadRageRaceLogic
// "Group C" and the CModeC... class names mean the online modes.
//
// app/racetask.h declares this class again as CTaskMode, with other names for a few slots.
// "Folded into 0x..." and "ICF" (identical code folding): the linker keeps one copy of functions with the same code, so
// unrelated functions can have the same address.
#ifndef GAMEMODES_GAMEMODE_H
#define GAMEMODES_GAMEMODE_H

#include "core/inobject.h"
#include "debug/entitymgr.h"

#include "game/racers.h"

enum EDamageType
{
    BOOSTDRAIN_0, BOOSTDRAIN_1, BOOSTDRAIN_2, BOOSTDRAIN_3,
    BOOSTDRAIN_4, BOOSTDRAIN_5, BOOSTDRAIN_6,                    // scaled by the frame time
    BOOSTDRAIN_7, BOOSTDRAIN_8,                                  // never empty the bar completely
    BOOSTDRAIN_COUNT
};

struct CCarEntity;

// The score that GetGameModeScore takes the mode's own number from.
struct CModeQuery : public CB3FinishedScore
{
};

class CB3StageLogic
{
public:
    // All 65 slots in order. A slot that every mode overrides is pure; the other defaults stand in game/gameobj.cpp.
    // "Group C" is the online modes. A slot's comment names some of its bodies.
    virtual void Construct() = 0;
    virtual bool Prepare() = 0;                                         // slot 1 (group C: 0x27D50 begin, returns true)
    virtual void Update() = 0; virtual void UpdateCameras() = 0;
    virtual void Release() = 0; virtual void Destruct(); virtual void StartLoadingTrack();
    virtual void OnQuit() = 0;                                      // slot 7 (+0x1C; front end)
    virtual bool HasStageFinished();                                             // slot 8 (0x2BC90 in most modes: returns m_finished): the stage may go on to the replay
    virtual bool StartReplay();                                             // slot 9: sets the mode up for the replay; false = there is none (base 0x23C10)
    virtual int  GetHUDType() = 0;                                         // slot 10: which set of widgets CB3HUDManager shows (its hudLayout)
    virtual int  GetRacePositionType();                                          // slot 11 (+0x2C; read by 0x18E820)
    virtual int  GetResultsPageType();                                             // slot 12: how OnRaceFinished (frontend/loadscreen.cpp) fills the results page
    virtual int  GetTitleType() = 0;                                      // slot 13 (+0x34; front end)
    virtual int  GetAIMode();                                             // slot 14, 0x24B90 (base: 0; also slots 11/12/17/58/62 by ICF)
    virtual int  GetCheckpointMarkerFlags();                                             // slot 15, 0x17740 (base: 3; also 21 other slots by ICF)
    // slot 16 (+0x40): scoring flags (bit 0: events add points to the racer; bits 0-1: awards
    // carry a value). Read by the score combo (0x199D60, 0x199E10, 0x199EB0).
    virtual int  GetScoreModeFlags();
    virtual const unsigned short *GetResultsPageString();                            // slot 17 (0x3A98A0: 0x2BCB0 status text; base 0x24B90: NULL)
    // slot 18, 0x27CC0 in 0x3A93E8 and 0x3A9C40: a crash starts (`this` unused, ret 8). The callers of slots 18 and 21 pass the
    // car (a CCarEntity), not its racer; slot 21's second argument is the traffic vehicle.
    virtual void OnCrashStart(CRacer *racer, const struct CRaceResult *result);
    virtual void OnPreCrashReset(CCarEntity *car);                              // slot 19, 0x29D10 (base; ret 4)
    virtual void OnPostCrashReset(CCarEntity *car) = 0;                          // slot 20 (ret 4; 0x29D30 online; 0x24960/0x26B50 read it as a racer)
    virtual void OnNonFatalCollision(CRacer *racer, int arg);                       // slot 21, 0x273D0 (base; ret 8; 0x26A70)
    virtual void OnPropHit(int a);                                        // slot 22, 0x249B0 (base: no-op, ret 4; 119 slots by ICF)
    virtual void OnTakedown(CRacer *a, CRacer *b) = 0;                     // slot 23 (ret 8; 0x273F0, 0x29DF0, 0x26B90)
    virtual void OnBoostStart(int a);                                        // slot 24 (0x249B0 in every mode, ICF)
    // slot 25 (ret 0x10; 0x29F30 / 0x28E50 online, 0x27500 / 0x25970 slot-pair modes)
    virtual bool OnRaceCarCollision(int kind, CCarEntity *a, CCarEntity *b, int d) = 0;
    virtual void OnRaceCarStartNewLap(CRacer *racer);                                // slot 26 (ret 4; 0x249D0, 0x24E30)
    // slot 27, 0x241E0 (base; 0x3A9528, 0x3A9770, 0x3A9FB8): reset the per-player timers and the
    // race stats. Group C overrides it (0x28900) and calls the base.
    virtual void OnWorldPrepared();
    virtual void UpdateLoading();                                              // slot 28 (0x2A040 in the online modes)
    virtual void OnPlayerCarDeath(CRacer *racer);                                 // slot 29 (ret 4; 0x25C50, 0x28F10)
    virtual void OnNetworkCarDeath(CRacer *racer);                                 // slot 30 (0x28FD0 in 0x3AA240, ret 4)
    virtual void OnRaceCarFinished(CRacer *racer, int event);                      // slot 31, 0x24BA0 (base: no-op, ret 8; 0x3AA240: 0x29780)
    virtual void OnGameOwnerChanged(int a, int b);                                  // slot 32 (group C 0x283A0, ret 8)
    virtual bool ClearUpCrash(int id);                                        // slot 33 (group C 0x287F0, ret 4)
    virtual bool PlayerCarShouldResetAtFrontOfPack(); virtual bool CarsBecomeFragileAfterBeingSlammed();                         // slots 34/35 (0x23C10 false; 0x29800 true)
    virtual int  GetOfflineGameModeType();                                             // slot 36 (int; online modes 0x155E0: 7)
    virtual int  GetOnlineGameModeType();                                             // slot 37, 0x15600 (base: 6)
    virtual bool IsTurnBased(); virtual bool IsCooperative();                         // slots 38-42 (0x23C10 false; 0x29800 true)
    virtual bool IsCrashBattle(); virtual bool IsCrashIntroPlaying(); virtual bool UseCrashBattleScoring();
    virtual float GetBoostEarnScale();                              // slot 43 (+0xAC; CBoostBar::Add; x87 return)
    virtual bool IsRoadRage();                                          // slot 44 (+0xB0; called by 0x242E0)
    virtual bool IsCrashType();                                             // slot 45 (0x23C10 / 0x29800)
    virtual bool CanRestart();                                      // slot 46 (+0xB8; front end, 0x72xxx pause menu)
    virtual bool DisplayDollarValuesAboveTraffic(); virtual bool DoAfterTouchNotSlowMo();                         // slots 47/48 (0x23C10 / 0x29800)
    virtual void SetGameModeStatusMessageDelivered(int a, int b);                                  // slot 49 (group C 0x282F0, ret 8)
    virtual void SetGameModeStatusMessageArrived(int a, unsigned char flags);                    // slot 50 (group C 0x282A0, ret 8)
    virtual void LeaveLobby();                                              // slot 51 (group C 0x28300)
    virtual bool AllowRestartButton();                                              // slot 52 (group C 0x28310)
    virtual bool CanEndEarly();                                             // slot 53: the pause menu offers a row to stop here (0x23C10 false; burning lap 0x24B20)
    virtual void SetFirstResultsPageContinuePressed(); virtual void SetSecondResultsPageContinuePressed();                         // slots 54/55 (base: NullFunction 0x20CD0)
    // slot 56, 0x278A0 (the slot-pair modes and the 0x3A9170 family; ret 4): the `active` byte of
    // trigger slot i (SModeSlot at +0x20, gamemodes/offlinemodes.h). The online modes return 0 (0x155B0).
    virtual unsigned char IsUsingTakedownCamera(int i);
    // slot 57, 0x241D0 (shared by 0x3A9048, 0x3A9528, 0x3A9770, 0x3A9D50, 0x3A9FB8, 0x3AA240).
    // `this` and the first argument are unused (ret 0xC).
    virtual void GetGameModeScore(int unused, const CModeQuery *query, int *out);
    virtual int  GetTotalScore();                                             // slot 58 (int; base 0x24B90)
    virtual void IncrementTotalScore(int value);                                    // slot 59 (ret 4; base 0x249B0; 0x156F0 adds it to +0x68)
    virtual int  AssignStartPositionIndex(int value);                                 // slot 60, 0x242D0 (base: returns value)
    virtual bool AllResultsAreIn();                                             // slot 61 (0x23C10 false; 0x3A98A0: 0x15740)
    virtual int  GetNumRoundsPlayed();                                             // slot 62 (+0xF8; group C 0x28310 compares it with the lap count)
    virtual bool IsAftermathPlaying();                                          // 0x23C10 (base: return false)
    virtual void DamageRaceCar(CRacer *racer, int unused, int reason); // slot 64, 0x23C20 (base)
    // The online modes' tables end here; the offline modes have two more (CModeSlotsBase, offlinemodes.h).

    bool  m_finished;                         // +0x04
    bool  m_worldPrepared;                         // +0x05
    bool  m_scoresSwapped;              // +0x06 a score stealer has swapped the crash scores (CRacerEndBlock::SwapStolenScores)
    char  m_pad07;
    float m_timerA[2];                 // +0x08 (0x241E0: 0 per local player)
    float m_timerB[2];                  // +0x10 (10.0)
    float m_timerC[2];                  // +0x18 (4.0)

    void RecordGoals(const struct CRaceEvent *event, CRacer *racer);    // 0x000242E0 (this=ECX, ret 8)

    // More addresses of the base's bodies: GetScoreModeFlags 0x15590, GetBoostEarnScale 0x155A0.
};

// The base of the five online modes: race, road rage and three kinds of crash. What follows +0x5F differs per class.
class CModeCOnline : public CB3StageLogic
{
public:
    // Every online mode overrides these two and calls them by their qualified names; they must stay virtual.
    virtual void Construct();                                 // 0x29B40 (ResetState)
    virtual void OnQuit();                              // 0x29BF0
    void ResetState() { CModeCOnline::Construct(); }
    void LeaveMode() { CModeCOnline::OnQuit(); }
    bool UpdateStartWait();                                  // 0x2A140 (this=EAX): stamps m_waitStartTime, tells the session
    void BeginCountdownSync();                                  // 0x2A160 (this=EAX): clears m_helloSent, tells the session
    bool UpdateWaitCountdown();                                  // 0x2A580 (this=ESI): refreshes m_raceStartTime from the lobby, returns false
    bool QuitIfRequested();                                  // 0x2B2B0 (this=EAX): leaves to the front end if m_quitRequested
    virtual bool OnRaceCarCollision(int kind, CCarEntity *a, CCarEntity *b, int d);  // 0x29F30 (ret 0x10; slot 25 of the online modes)
    virtual void OnTakedown(CRacer *a, CRacer *b);             // 0x29DF0 (ret 8; slot 23 of the online modes)
    bool UpdateLaunch(bool a, bool b);                    // 0x2A060 (this=ESI, a=AL, b on the stack, ret 4)
    void PrepareToSyncReplay();                                  // 0x2AC30 (this=ESI): picks the lobby slot 0 player
    virtual int  GetOfflineGameModeType();                 // 0x000155E0: 7
    virtual unsigned char IsUsingTakedownCamera(int i);    // 0x000155B0: 0 (ret 4)
    virtual void SetFirstResultsPageContinuePressed();                 // 0x00015670: m_firstContinuePressed = true
    virtual void SetSecondResultsPageContinuePressed();                 // 0x00015680: m_secondContinuePressed = true
    // 0x29D30 (slot 20 of all but the road rage): the car's racer is done with its boost level.
    virtual void OnPostCrashReset(CCarEntity *car);

    virtual void UpdateLoading();                                 // 0x2A040

    int   m_replayPlayers[9];                                    // +0x20 -1 each (0x29B40)
    int   m_statusPlayer;                                   // +0x44 (-1: none)
    bool  m_replayReceived;                                         // +0x48 (0x29B40 clears +0x48..0x4A)
    bool  m_firstContinuePressed;
    bool  m_secondContinuePressed;
    char  m_pad4b;
    short m_numCrashes[2];                                      // +0x4C per local player (0x2BFE0)
    bool  m_loadingTrack;                                         // +0x50
    bool  m_helloSent;                                         // +0x51
    char  m_pad52[2];
    float m_waitStartTime;                                         // +0x54 (-1)
    float m_raceStartTime;                                         // +0x58 (-1)
    bool  m_statusArrived;                                         // +0x5C
    bool  m_quitRequested;                                         // +0x5D
    bool  m_waitForAccept;                                         // +0x5E UpdateLaunch waits until the player accepts
    char  m_pad5f;
};
typedef char CheckSize_CModeCOnline[sizeof(CModeCOnline) == 0x60 ? 1 : -1];

// What four of the online modes share: a state machine whose state is in m_state. CB3OnlineTurnBasedCrashLogic overrides all four functions
// and has its own state at +0x68.
class CModeCRun : public CModeCOnline
{
public:
    virtual void Construct();                                 // 0x27D40
    virtual void UpdateCameras();                                 // 0x28D70
    virtual void Destruct();                                 // 0x28240
    virtual void OnGameOwnerChanged(int a, int b);                     // 0x298D0

    int   m_state;                                      // +0x60
};

// What the three online crash modes share. OnWorldPrepared sets every racer's +0x13A0 to 30 before the base reset.
class CModeCRacing : public CModeCRun
{
public:
    virtual void OnWorldPrepared();                        // 0x28900
    virtual void OnCrashStart(CRacer *racer, const CRaceResult *result);   // 0x2BFE0
    virtual void GetGameModeScore(int unused, const CModeQuery *query, int *out);  // 0x2BF70
    virtual int  GetRacePositionType() { return 1; }                 // folded into 0x1E8760
    virtual bool IsCrashType() { return true; }                 // folded into 0x29800
};

// What the online crash modes 0x3A9280 and 0x3A9EA0 share: per-mode flags.
class CModeCStates : public CModeCRacing
{
public:
    virtual void Release();                                 // 0x281C0
    virtual bool ClearUpCrash(int id);                           // 0x287F0
    virtual int GetTotalScore();                                  // 0x000156C0: m_totalScore (slot 58 of both; gameobj)
    virtual void IncrementTotalScore(int value);                        // 0x000156F0: m_totalScore += value (gameobj)
    virtual bool UseCrashBattleScoring() { return true; }
    virtual bool DoAfterTouchNotSlowMo() { return true; }

    int   m_numRoundsPlayed;                                         // +0x64
    int   m_totalScore;                                         // +0x68
    bool  m_hudWasHidden, m_clearUpRequested, m_clearUpRequested2, m_guestsReady, m_restartOrdered, m_messageDelivered, m_crashResultsSent, m_resultsSent;   // +0x6C..+0x73
};
typedef char CheckSize_CModeCStates[sizeof(CModeCStates) == 0x74 ? 1 : -1];

// What the online race and the online road rage share.
class CModeCStated : public CModeCRun
{
public:
    virtual void OnQuit();                              // 0x28E30
    virtual void SetGameModeStatusMessageArrived(int selected, unsigned char flags);    // 0x2B0D0
    virtual void LeaveLobby();                                 // 0x2A050
    virtual void Release();                                 // 0x29AE0
    virtual void OnCrashStart(CRacer *racer, const CRaceResult *result);   // folded into 0x24940 (CB3OfflineBurningLapLogic's)
};

// States of the online race's state machine (m_state, +0x60).
enum ModeFlowState
{
    MODE_STATE_START = 0,
    MODE_STATE_MUSIC_UP = 1,
    MODE_STATE_NET_CLOCK = 2,
    MODE_STATE_SYNC_OWNER = 3,
    MODE_STATE_SYNC_GUEST = 4,
    MODE_STATE_LOBBY_IDLE = 5,
    MODE_STATE_RACING = 6,
    MODE_STATE_FRONT_END_READY = 7,
    MODE_STATE_DONE = 8
};

// The online race (g_game+0x2DD74; rule 0 of SetupOnlineRace 0x5FD30).
class CB3OnlineSingleRaceLogic : public CModeCStated
{
public:
    virtual bool Prepare();                                 // 0x29920
    virtual void Update();                                 // 0x29970 (the mode's state machine)
    virtual int  GetTitleType();                              // 0x00015690: 16 (gameobj)
    virtual int  GetHUDType() { return 3; }                    // folded into 0x17740, 0x1F30D0, 0x1E8760, 0x24B90
    virtual int  GetRacePositionType() { return 4; }
    virtual int  GetResultsPageType() { return 1; }
    virtual int  GetOnlineGameModeType() { return 0; }
    char  m_pad64[0x74 - 0x64];
};

// The online road rage, probably (g_game+0x2DDD8; rule 1 of SetupOnlineRace 0x5FD30; no other rule starts without crash events).
class CB3OnlineRoadRageRaceLogic : public CModeCStated
{
public:
    virtual bool Prepare();                                 // 0x28950
    virtual void Update();                                 // 0x289D0 (the mode's state machine)
    virtual void OnWorldPrepared();                        // 0x29140 (slot 27)
    virtual int  GetHUDType();                                 // 0x297E0 (returns 9)
    virtual int  GetRacePositionType();                              // 0x297F0 (returns 5)
    virtual int  GetTitleType();                              // 0x000156A0: 17 (gameobj)
    virtual void OnNetworkCarDeath(CRacer *racer);                    // 0x28FD0
    virtual void OnRaceCarFinished(CRacer *racer, int event);         // 0x29780 (ret 8)
    virtual void DamageRaceCar(CRacer *racer, int unused, int reason);    // 0x29810
    virtual void OnPreCrashReset(CCarEntity *car);                  // 0x28FF0
    virtual int  AssignStartPositionIndex(int value);                     // 0x29830
    virtual bool OnRaceCarCollision(int kind, CCarEntity *a, CCarEntity *b, int d);    // 0x28E50 (ret 0x10)
    virtual void OnPostCrashReset(CCarEntity *car);                  // 0x29080 (ret 4)
    virtual void OnPlayerCarDeath(CRacer *racer);                    // 0x28F10 (ret 4)
    virtual void OnTakedown(CRacer *a, CRacer *b);             // 0x296C0 (ret 8)
    virtual int  GetResultsPageType() { return 3; }                    // folded into 0x17740, 0x29800, 0x271E0
    virtual bool CarsBecomeFragileAfterBeingSlammed() { return true; }
    virtual int  GetOnlineGameModeType() { return 2; }
    virtual bool IsRoadRage() { return true; }

    float m_carHealth[6];                                      // +0x64 (100.0 at start)
    int   m_numPursuersPlaced;                                         // +0x7C
    int   m_numRunnersPlaced;                                         // +0x80
};

// An online crash mode in which all players drive at once (rule 3 of SetupOnlineRace 0x5FD30).
class CB3OnlineCompCrashLogic : public CModeCStates     // g_game+0x2DED0
{
public:
    virtual bool Prepare();                                 // 0x27D50
    virtual void Update();                                 // 0x27DE0 (the mode's state machine)
    virtual void OnQuit();                              // 0x28250
    virtual void OnGameOwnerChanged(int a, int b);                     // 0x283A0
    virtual void SetGameModeStatusMessageDelivered(int a, int b);                     // 0x282F0
    virtual void SetGameModeStatusMessageArrived(int a, unsigned char flags);       // 0x282A0
    virtual void LeaveLobby();                                 // 0x28300
    virtual bool AllowRestartButton();                                 // 0x28310
    virtual bool IsAftermathPlaying();                              // 0x28440
    virtual int  GetHUDType();                                 // 0x00015640: 15 (gameobj)
    virtual int  GetTitleType();                              // 0x000156D0: 19 (gameobj)
    virtual int  GetNumRoundsPlayed();                                 // 0x000156E0: m_modelBuffer2 (gameobj)
    virtual int  GetOnlineGameModeType() { return 4; }                    // folded into 0x1F30D0, 0x29800
    virtual bool IsCrashBattle() { return true; }
};

// Another online crash mode in which all players drive at once (rule 2).
class CB3OnlineCoOpCrashLogic : public CModeCStates   // g_game+0x2DE5C
{
public:
    virtual bool Prepare();                                 // 0x28450
    virtual void Update();                                 // 0x284E0 (the mode's state machine)
    virtual void OnQuit();                              // 0x287A0
    virtual int  GetTitleType() { return 18; }                // folded into 0x156B0, 0x297F0, 0x29800
    virtual int  GetOnlineGameModeType() { return 5; }
    virtual bool IsCooperative() { return true; }
    virtual void SetGameModeStatusMessageDelivered(int a, int b);                     // 0x28840
    virtual void SetGameModeStatusMessageArrived(int a, unsigned char flags);       // 0x28850
    virtual void LeaveLobby();                                 // 0x28890
    virtual bool AllowRestartButton();                                 // 0x288A0
    virtual bool IsAftermathPlaying();                              // 0x28940
    virtual int  GetHUDType();                                 // 0x00015630: 13 (gameobj)
};

// The online crash mode in which the players take turns (rule 4: no opponents on the track). Probably the online Crash Party.
class CB3OnlineTurnBasedCrashLogic : public CModeCRacing   // g_game+0x2DF44
{
public:
    virtual bool Prepare();                                 // 0x2B5E0
    virtual void Construct();                                 // 0x2B5C0
    virtual void Update();                                 // 0x2B690 (the mode's state machine)
    virtual void UpdateCameras();                                 // 0x2BB30
    virtual void Release();                                 // 0x2BBB0
    virtual void OnQuit();                              // 0x2BC40
    virtual void Destruct();                                 // 0x2BC30
    virtual void OnGameOwnerChanged(int a, int b);                     // 0x2C020
    virtual bool AllowRestartButton();                                 // 0x2BEE0
    virtual bool StartReplay();                                 // 0x2BE10
    virtual int  GetHUDType();                                 // 0x2BCA0
    virtual bool ClearUpCrash(int id);                           // 0x2BE40
    virtual void SetGameModeStatusMessageDelivered(int a, int b);                     // 0x2BE90
    virtual void SetGameModeStatusMessageArrived(int selected, unsigned char flags);    // 0x2BE50
    virtual void LeaveLobby();                                 // 0x2BED0
    virtual bool IsAftermathPlaying();                              // 0x2C070

    void ClearFlags();                                  // 0x2BF90 (this=ECX)
    virtual int  GetTitleType();                              // 0x00015700: 20 (gameobj)
    virtual int  GetTotalScore();                                 // 0x00015720: m_totalScore (gameobj)
    virtual void IncrementTotalScore(int value);                        // 0x00015730: m_totalScore += value (gameobj)
    virtual bool AllResultsAreIn();                                 // 0x00015740: m_allResultsAreIn (gameobj)
    virtual int  GetNumRoundsPlayed();                                 // 0x00015710: m_numRoundsPlayed (gameobj)
    // 0x2BCB0 (slot 17): the status line for the lobby state.
    virtual const unsigned short *GetResultsPageString();
    virtual int  GetOnlineGameModeType() { return 3; }                    // folded into 0x17740, 0x29800
    virtual bool IsTurnBased() { return true; }

    // +0x60: CModeCRun's m_state holds the lock taken in the status table here
    int   m_modelBuffer2;                                         // +0x64
    int   m_state;                                      // +0x68 (this mode's own state; hides the base's)
    int   m_numRoundsPlayed;                                         // +0x6C
    int   m_totalScore;                                         // +0x70
    char  m_pad74[0xF4 - 0x74];
    int   m_deliveredIds[8];                                      // +0xF4 (-1: free)
    bool  m_delivered[8];                                     // +0x114
    bool  m_clearUpRequested, m_hudWasHidden, m_allResultsAreIn, m_nextRoundOrdered, m_firstContinueDone, m_secondContinueDone;     // +0x11C..+0x121
    char  m_pad122[2];
};

// 0x241A0: refill a racer's boost bar and tell its car (used by the road rage, 0x25623, 0x256DD).
void ResetCarDamage(CRacer *racer);

// A racer's car, seen through g_racerSlots. It is the CCarEntity: g_racerSlots is the g_playerSlots of
// vehicle/carentity.h (0x0064B380) under another name.
class CRacerSlotObject
{
public:
    virtual void Update();
    virtual void Release();
    virtual void StartCrashing();
    virtual void OnBoostRefilled();     // slot 3 (called by 0x241A0)
};

// 0x0064B380: per-racer slot records, 0x30 bytes each, indexed by CRaceProgress::slot.
struct CRacerSlot
{
    char              m_pad00[0x0C];
    CRacerSlotObject *m_object;         // +0x0C (0x0064B38C for slot 0); its +0xCC0 is read by 0x23CF0
    char              m_pad10[0x30 - 0x10];
};
#define g_racerSlots IN_OBJECT(g_world, 0x3c980, CRacerSlot (*)[])  // 0x0064B380

// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).

#endif
