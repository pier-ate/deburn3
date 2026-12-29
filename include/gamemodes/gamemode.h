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
// "Group C" in some comments means the online modes. CB3OnlineStageLogic is the original's name; those of the classes between it and
// the five modes (COnline...Mode) are ours.
#ifndef GAMEMODES_GAMEMODE_H
#define GAMEMODES_GAMEMODE_H

#include "core/inobject.h"
#include "world/entitymgr.h"

#include "game/racers.h"
#include "gamemodes/stagelogic.h"

// What damages a car in road rage, the index of krCrashCost (0x4D58D0).
enum EDamageType
{
    // 0 slammed from the side, 1 shunted hard from behind, 2 and 3 the same but light
    DAMAGE_SLAM, DAMAGE_SHUNT, DAMAGE_LIGHT_SLAM, DAMAGE_LIGHT_SHUNT,
    // per second: 4 grinding, 5 touching, 6 no user found
    DAMAGE_GRINDING, DAMAGE_TOUCHING, DAMAGE_PER_SECOND_6,
    // 7 a crash by a takedown, 8 any other crash; neither wrecks a car that was not nearly wrecked before
    DAMAGE_TAKEN_DOWN, DAMAGE_CRASHED,
    DAMAGE_COUNT
};

// The base of the five online modes: race, road rage and three kinds of crash. What follows +0x5F differs per class.
class CB3OnlineStageLogic : public CB3StageLogic
{
public:
    // Every online mode overrides these two and calls them by their qualified names; they must stay virtual.
    virtual void Construct();                                 // 0x29B40 (ResetState)
    virtual void OnIntroFinished();                              // 0x29BF0
    void ResetState() { CB3OnlineStageLogic::Construct(); }
    void LeaveMode() { CB3OnlineStageLogic::OnIntroFinished(); }
    bool UpdateStartWait();                                  // 0x2A140 (this=EAX): stamps m_waitStartTime, tells the session
    void BeginCountdownSync();                                  // 0x2A160 (this=EAX): clears m_helloSent, tells the session
    bool UpdateWaitCountdown();                                  // 0x2A580 (this=ESI): refreshes m_raceStartTime from the lobby, returns false
    bool QuitIfRequested();                                  // 0x2B2B0 (this=EAX): leaves to the front end if m_quitRequested
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength);  // 0x29F30 (ret 0x10; slot 25 of the online modes)
    virtual void OnTakedown(CRacer *victim, CRacer *attacker);             // 0x29DF0 (ret 8; slot 23 of the online modes)
    // 0x2A060 (this=ESI, a=AL, b on the stack, ret 4): loads the track. a: first wait until the player accepts; b: then show the
    // event's info screen.
    bool UpdateLaunch(bool a, bool b);
    void PrepareToSyncReplay();                                  // 0x2AC30 (this=ESI): picks the player with the best crash, whose replay all will see
    virtual int  GetOfflineGameModeType();                 // 0x000155E0: 7
    virtual unsigned char IsUsingTakedownCamera(int player);    // 0x000155B0: 0 (ret 4)
    virtual void SetFirstResultsPageContinuePressed();                 // 0x00015670: m_firstContinuePressed = true
    virtual void SetSecondResultsPageContinuePressed();                 // 0x00015680: m_secondContinuePressed = true
    // 0x29D30 (slot 20 of all but the road rage): the car is back on the road, and its boost bar loses a level.
    virtual void OnPostCrashReset(CCarEntity *car);

    virtual void UpdateLoading();                                 // 0x2A040

    int   m_replayPlayers[9];                                    // +0x20 [0] whose replay is shown, [1] to [8] who has got it already; -1: none
    int   m_statusPlayer;                                   // +0x44 (-1: none)
    bool  m_replayReceived;                                         // +0x48 (0x29B40 clears +0x48..0x4A)
    bool  m_firstContinuePressed;
    bool  m_secondContinuePressed;
    char  m_pad4b;
    short m_crashNode[2];                                      // +0x4C per racer slot: the road node where the crash began (0x2BFE0), not a number of crashes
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
typedef char CheckSize_CB3OnlineStageLogic[sizeof(CB3OnlineStageLogic) == 0x60 ? 1 : -1];

// What four of the online modes share: a state machine whose state is in m_state. CB3OnlineTurnBasedCrashLogic overrides all four functions
// and has its own state at +0x68.
class COnlineStateMode : public CB3OnlineStageLogic
{
public:
    virtual void Construct();                                 // 0x27D40
    virtual void UpdateCameras();                                 // 0x28D70
    virtual void Destruct();                                 // 0x28240
    virtual void OnGameOwnerChanged(int oldOwner, int newOwner);                     // 0x298D0

    int   m_state;                                      // +0x60 (CB3OnlineTurnBasedCrashLogic keeps a block of memory here)
};

// What the three online crash modes share. OnWorldPrepared gives every racer a time limit of 30 seconds.
class COnlineCrashMode : public COnlineStateMode
{
public:
    virtual void OnWorldPrepared();                        // 0x28900
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result); // 0x2BFE0
    virtual void GetGameModeScore(int playerId, const CB3FinishedScore *score, int *out);  // 0x2BF70
    virtual int  GetRacePositionType() { return 1; }                 // TAGSTYLE_PLAIN; folded into 0x1E8760
    virtual bool IsCrashType() { return true; }                 // folded into 0x29800
};

// What the online crash modes 0x3A9280 and 0x3A9EA0 share: per-mode flags.
class COnlineJointCrashMode : public COnlineCrashMode
{
public:
    virtual void Release();                                 // 0x281C0
    virtual bool ClearUpCrash(int racerIndex);                           // 0x287F0
    virtual int GetTotalScore();                                  // 0x000156C0: m_totalScore (slot 58 of both; gameobj)
    virtual void IncrementTotalScore(int value);                        // 0x000156F0: m_totalScore += value (gameobj)
    virtual bool UseCrashBattleScoring() { return true; }
    virtual bool DoAfterTouchNotSlowMo() { return true; }

    int   m_numRoundsPlayed;                                         // +0x64
    int   m_totalScore;                                         // +0x68
    // The names are the competitive mode's; the co-operative one uses m_guestsReady for the owner's order and m_restartOrdered for
    // "my message was delivered" (onlinecrash.cpp).
    bool  m_crashBegan, m_ownCrashEnded, m_otherCrashEnded, m_guestsReady, m_restartOrdered, m_messageDelivered, m_crashResultsSent, m_resultsSent;   // +0x6C..+0x73
};
typedef char CheckSize_COnlineJointCrashMode[sizeof(COnlineJointCrashMode) == 0x74 ? 1 : -1];

// What the online race and the online road rage share.
class COnlineRaceMode : public COnlineStateMode
{
public:
    virtual void OnIntroFinished();                              // 0x28E30
    virtual void SetGameModeStatusMessageArrived(int playerId, unsigned char status);    // 0x2B0D0
    virtual void LeaveLobby();                                 // 0x2A050
    virtual void Release();                                 // 0x29AE0
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result); // folded into 0x24940 (CB3OfflineBurningLapLogic's)
};

// States of the online race's and road rage's state machine (m_state, +0x60). The online crash modes share 0 to 6; what follows
// the run is different in each (the STATE_ lists in the classes below).
enum ModeFlowState
{
    MODE_STATE_START = 0,
    MODE_STATE_LAUNCH = 1,
    MODE_STATE_PREPARE_COUNTDOWN = 2,
    MODE_STATE_WAIT_INIT_HOST = 3,
    MODE_STATE_WAIT_INIT_CLIENT = 4,
    MODE_STATE_WAIT_COUNTDOWN = 5,
    MODE_STATE_RACING = 6,
    MODE_STATE_SEND_RESULTS = 7,
    MODE_STATE_DONE = 8
};

// The online race (g_game+0x2DD74; rule 0 of SetupOnlineRace 0x5FD30).
class CB3OnlineSingleRaceLogic : public COnlineRaceMode
{
public:
    virtual bool Prepare();                                 // 0x29920
    virtual void Update();                                 // 0x29970 (the mode's state machine)
    virtual int  GetTitleType();                              // 0x00015690: 16 (gameobj)
    virtual int  GetHUDType() { return HUDTYPE_ONLINE_RACE; }  // folded into 0x17740, 0x1F30D0, 0x1E8760, 0x24B90
    virtual int  GetRacePositionType() { return 4; }             // TAGSTYLE_REVENGE_NAMED
    virtual int  GetResultsPageType() { return RESULTSPAGE_RACE; }
    virtual int  GetOnlineGameModeType() { return ONLINETYPE_RACE; }
    char  m_pad64[0x74 - 0x64];
};

// The online road rage (g_game+0x2DDD8; rule 1 of SetupOnlineRace 0x5FD30): the red team hunts the other one.
class CB3OnlineRoadRageRaceLogic : public COnlineRaceMode
{
public:
    virtual bool Prepare();                                 // 0x28950
    virtual void Update();                                 // 0x289D0 (the mode's state machine)
    virtual void OnWorldPrepared();                        // 0x29140 (slot 27)
    virtual int  GetHUDType();                                 // 0x297E0 (returns 9)
    virtual int  GetRacePositionType();                              // 0x297F0: TAGSTYLE_PURSUER
    virtual int  GetTitleType();                              // 0x000156A0: 17 (gameobj)
    virtual void OnNetworkCarDeath(CRacer *racer);                    // 0x28FD0
    virtual void OnRaceCarFinished(CRacer *racer, int reason);         // 0x29780 (ret 8)
    virtual void DamageRaceCar(CRacer *racer, CRacer *attacker, int reason);    // 0x29810
    virtual void OnPreCrashReset(CCarEntity *car);                  // 0x28FF0
    virtual int  AssignStartPositionIndex(int racerIndex);                     // 0x29830
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength);    // 0x28E50 (ret 0x10)
    virtual void OnPostCrashReset(CCarEntity *car);                  // 0x29080 (ret 4)
    virtual void OnPlayerCarDeath(CRacer *racer);                    // 0x28F10 (ret 4)
    virtual void OnTakedown(CRacer *victim, CRacer *attacker);             // 0x296C0 (ret 8)
    virtual int  GetResultsPageType() { return RESULTSPAGE_ROAD_RAGE; }  // folded into 0x17740, 0x29800, 0x271E0
    virtual bool CarsBecomeFragileAfterBeingSlammed() { return true; }
    virtual int  GetOnlineGameModeType() { return ONLINETYPE_ROAD_RAGE; }
    virtual bool IsRoadRage() { return true; }

    float m_carHealth[6];                                      // +0x64 set to 100 at the start, no reader found: a car's health is CRaceProgress::carHealth
    int   m_numPursuersPlaced;                                         // +0x7C
    int   m_numRunnersPlaced;                                         // +0x80
};

// The online Double Impact: two players crash at the same time, against each other (rule 3 of SetupOnlineRace 0x5FD30).
class CB3OnlineCompCrashLogic : public COnlineJointCrashMode     // g_game+0x2DED0
{
public:
    enum                                // m_state after MODE_STATE_RACING
    {
        STATE_SEND_RESULT     = 7,
        STATE_AFTERMATH       = 8,      // never set here
        STATE_WAIT_RESULTS    = 9,      // of the others
        STATE_TELL_GUESTS     = 10,     // that all results are here
        STATE_WAIT_GUESTS     = 11,     // until the others have them all too
        STATE_RESULTS_OWNER   = 12,     // the results are up; the game's owner orders the next round
        STATE_WAIT_ORDER_SENT = 13,     // until the order has arrived
        STATE_RESULTS_GUEST   = 14,     // the results are up; wait for the order
        STATE_START_ROUND     = 15,
        STATE_LEAVE           = 16,     // for the menus
        STATE_OVER            = 17
    };

    virtual bool Prepare();                                 // 0x27D50
    virtual void Update();                                 // 0x27DE0 (the mode's state machine)
    virtual void OnIntroFinished();                              // 0x28250
    virtual void OnGameOwnerChanged(int oldOwner, int newOwner);                     // 0x283A0
    virtual void SetGameModeStatusMessageDelivered(unsigned short stamp, int playerId);           // 0x282F0
    virtual void SetGameModeStatusMessageArrived(int playerId, unsigned char status);       // 0x282A0
    virtual void LeaveLobby();                                 // 0x28300
    virtual bool AllowRestartButton();                                 // 0x28310
    virtual bool IsAftermathPlaying();                              // 0x28440
    virtual int  GetHUDType();                                 // 0x00015640: 15 (gameobj)
    virtual int  GetTitleType();                              // 0x000156D0: 19 (gameobj)
    virtual int  GetNumRoundsPlayed();                                 // 0x000156E0: m_numRoundsPlayed (gameobj)
    virtual int  GetOnlineGameModeType() { return ONLINETYPE_CRASH_COMPETITIVE; }  // folded into 0x1F30D0, 0x29800
    virtual bool IsCrashBattle() { return true; }
};

// The online Team Crush: two players crash at the same time for one common score (rule 2).
class CB3OnlineCoOpCrashLogic : public COnlineJointCrashMode   // g_game+0x2DE5C
{
public:
    enum                                // m_state after MODE_STATE_RACING
    {
        STATE_SEND_RESULT     = 7,
        STATE_WAIT_RESULTS    = 8,      // of the other player
        STATE_AFTERMATH       = 9,      // never set here
        STATE_RESULTS         = 10,     // the results are up; the game's owner orders the next start
        STATE_WAIT_ORDER_SENT = 11,     // until the order has arrived
        STATE_START_ROUND     = 12,
        STATE_OVER            = 13
    };

    virtual bool Prepare();                                 // 0x28450
    virtual void Update();                                 // 0x284E0 (the mode's state machine)
    virtual void OnIntroFinished();                              // 0x287A0
    virtual int  GetTitleType() { return EVENTTITLE_ONLINE_TEAM_CRUSH; }  // folded into 0x156B0, 0x297F0, 0x29800
    virtual int  GetOnlineGameModeType() { return ONLINETYPE_CRASH_COOPERATIVE; }
    virtual bool IsCooperative() { return true; }
    virtual void SetGameModeStatusMessageDelivered(unsigned short stamp, int playerId);           // 0x28840
    virtual void SetGameModeStatusMessageArrived(int playerId, unsigned char status);       // 0x28850
    virtual void LeaveLobby();                                 // 0x28890
    virtual bool AllowRestartButton();                                 // 0x288A0
    virtual bool IsAftermathPlaying();                              // 0x28940
    virtual int  GetHUDType();                                 // 0x00015630: 13 (gameobj)
};

// The online Crash Party (rule 4): every player crashes alone, without opponents on the track, and the best replay is shown to all.
class CB3OnlineTurnBasedCrashLogic : public COnlineCrashMode   // g_game+0x2DF44
{
public:
    enum                                // m_state after MODE_STATE_RACING
    {
        STATE_SEND_RESULT     = 7,
        STATE_AFTERMATH       = 8,      // never set here
        STATE_OWN_REPLAY      = 9,      // start the replay again: one's own, or after a Continue the winner's
        STATE_SYNC_REPLAY     = 10,     // send the best player's replay round and start it
        STATE_WAIT_REPLAY     = 11,     // until the replay is loaded; StartReplay then sets MODE_STATE_RACING
        STATE_WAIT_ORDER_SENT = 12,     // until everybody has the order for the next round
        STATE_START_ROUND     = 13,
        STATE_LEAVE           = 14,     // all rounds are played: back to the menus
        STATE_OVER            = 15
    };

    virtual bool Prepare();                                 // 0x2B5E0
    virtual void Construct();                                 // 0x2B5C0
    virtual void Update();                                 // 0x2B690 (the mode's state machine)
    virtual void UpdateCameras();                                 // 0x2BB30
    virtual void Release();                                 // 0x2BBB0
    virtual void OnIntroFinished();                              // 0x2BC40
    virtual void Destruct();                                 // 0x2BC30
    virtual void OnGameOwnerChanged(int oldOwner, int newOwner);                     // 0x2C020
    virtual bool AllowRestartButton();                                 // 0x2BEE0
    virtual bool StartReplay();                                 // 0x2BE10
    virtual int  GetHUDType();                                 // 0x2BCA0
    virtual bool ClearUpCrash(int racerIndex);                           // 0x2BE40
    virtual void SetGameModeStatusMessageDelivered(unsigned short stamp, int playerId);           // 0x2BE90
    virtual void SetGameModeStatusMessageArrived(int playerId, unsigned char status);    // 0x2BE50
    virtual void LeaveLobby();                                 // 0x2BED0
    virtual bool IsAftermathPlaying();                              // 0x2C070

    void ClearFlags();                                  // 0x2BF90 (this=ECX)
    virtual int  GetTitleType();                              // 0x00015700: 20 (gameobj)
    virtual int  GetTotalScore();                                 // 0x00015720: m_totalScore (gameobj)
    virtual void IncrementTotalScore(int value);                        // 0x00015730: m_totalScore += value (gameobj)
    virtual bool AllResultsAreIn();                                 // 0x00015740: m_allResultsAreIn (gameobj)
    virtual int  GetNumRoundsPlayed();                                 // 0x00015710: m_numRoundsPlayed (gameobj)
    // 0x2BCB0 (slot 17): the text of the help bar below the results: what is being waited for, or whose replay runs.
    virtual const unsigned short *GetResultsPageString();
    virtual int  GetOnlineGameModeType() { return ONLINETYPE_CRASH_TURNS; }  // folded into 0x17740, 0x29800
    virtual bool IsTurnBased() { return true; }

    // +0x60: COnlineStateMode's m_state holds the lock taken in the status table here
    int   m_modelBuffer2;                                         // +0x64
    int   m_state;                                      // +0x68 (this mode's own state; hides the base's)
    int   m_numRoundsPlayed;                                         // +0x6C
    int   m_totalScore;                                         // +0x70
    char  m_resultsText[0xF4 - 0x74];
    int   m_deliveredIds[8];                                      // +0xF4 (-1: free)
    bool  m_delivered[8];                                     // +0x114
    bool  m_clearUpRequested, m_crashBegan, m_allResultsAreIn, m_nextRoundOrdered, m_firstContinueDone, m_secondContinueDone;     // +0x11C..+0x121
    char  m_pad122[2];
};

// 0x241A0: makes a racer's car whole again (used by the road rage, 0x25623, 0x256DD).
void ResetCarDamage(CRacer *racer);

// A racer's car, seen through g_racerSlots. It is the CCarEntity: g_racerSlots is the g_playerSlots of
// vehicle/carentity.h (0x0064B380) under another name.
class CRacerSlotObject
{
public:
    virtual void Update();
    virtual void Release();
    virtual void StartCrashing();
    virtual void StopCrashing();     // slot 3 (called by 0x241A0): the car is repaired; nothing to do with boost
};

// A slot of a racer's car, indexed by CRaceProgress::slot: the same table as g_playerSlots (vehicle/carentity.h) and g_slotCars
// (audio/sound3d.h). Here the car is only an object with its four virtual functions, because the game modes call StopCrashing
// through the table.
struct CRacerSlot
{
    char              m_pad00[0x0C];
    CRacerSlotObject *m_object;         // +0x0C (0x0064B38C for slot 0); its +0xCC0 is read by 0x23CF0
    char              m_pad10[0x30 - 0x10];
};
#define g_racerSlots IN_OBJECT(g_world, 0x3c980, CRacerSlot (*)[])  // 0x0064B380

// g_frameTime / g_worldTime: include/world/entitymgr.h (the 0x60EA00 object).

#endif
