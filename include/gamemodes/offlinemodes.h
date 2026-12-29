// The rules of the eleven offline game modes: race, burning lap, eliminator, road rage and crash, for one or two players.
// Which class is which mode follows from the set-ups in src/game/eventrecords.cpp (0x5F0A0, 0x5F4A0, 0x5F7B0, 0x5FB20).
// Their code is in src/gamemodes/: takedownslots, raceslots, burninglap, eliminator, roadrage, roadrage2p, crashmode, crashpartystart and
// bothplayers.cpp, the shortest ones in src/game/gameobj.cpp. The base class is in gamemodes/stagelogic.h, with what "folded" means.
#ifndef GAMEMODES_OFFLINEMODES_H
#define GAMEMODES_OFFLINEMODES_H

#include "core/inobject.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/onlinemodeglobals.h"

// 0x00197920. Probably a CRaceProgress member in the game; __fastcall passes the arguments the same way.
void __fastcall HandleNonFatalCollision(CRaceProgress *progress, int arg);

// The showing of a takedown to one player (0x10 bytes; the modes have two at +0x20): the camera goes to the car that was taken
// down and the AI drives the player's own meanwhile.
struct STakedownShow
{
    struct CRacer *target;              // +0x00 the racer that was taken down
    float          time;                // +0x04 seconds since the start (-1 = unset)
    int            player;              // +0x08 local player index
    bool           armed;               // +0x0C the camera is at the other car, so X does not look back (UpdateCameras)
    bool           targetShown;         // +0x0D the camera has gone back to the player's own car
    bool           active;              // +0x0E from Start to Release, 4.8 seconds or until the player crashes or finishes
    bool           wasBoosting;         // +0x0F the player boosted at the start, so the AI does
    void Release();                     // 0x000279C0 (this=EDX)
    bool MayStart();                       // 0x00027A60 (this=EDX)
    void Start();                    // 0x00027920 (this=ESI)
    void Update();                  // 0x00027AD0 (this=ESI; once per frame)
};

// The slow motion: g_raceClock.m_newRate, the frames of the game that make one tick of the race's clock (cg1/raceclock.h). 1 is the
// normal speed, 5 a fifth of it.
#define g_raceClockNewRate IN_OBJECT(g_world, 0x24, int *)  // 0x0060EA24
struct CB3CrashActionDirector;                           // vehicle/crashdirector.h
#define g_crashActionDirector IN_OBJECT(g_world, 0x3c2e8, CB3CrashActionDirector *)  // 0x0064ACE8
extern struct CFrontEndRequest g_frontEndRequest;  // 0x00463C78
#define g_raceRequest IN_OBJECT(g_frontEndRequest, 0, char (*)[])  // 0x00463C78 (passed to 0x61FC0)
struct CSlotCar;

// m_state of the modes derived from CModeRaceSlots (races and road rage).
enum ERaceModeState
{
    RACEMODE_NONE  = 0,
    RACEMODE_START = 1,                 // the world loads, then the rolling start with the info screen over it
    RACEMODE_RUN   = 2,
    RACEMODE_OVER  = 3
};

// m_state of CB3OfflineSingleCrashLogic and the crash modes derived from it.
enum ECrashModeState
{
    CRASHMODE_NONE      = 0,
    CRASHMODE_INTRO     = 1,            // the flight over the junction, then the track loads
    CRASHMODE_INFO      = 2,            // the screen with the event's goals
    CRASHMODE_RUN       = 3,            // the run and the crash
    CRASHMODE_AFTERMATH = 4,            // the aftermath screen
    CRASHMODE_PAUSE     = 5,            // a few seconds before the menus
    CRASHMODE_OVER      = 6
};
struct CSlotContact;                    // vehicle/entitycontacts.h
struct CRaceResult;                     // gamemodes/racestats.h
// 0x0010DCA0 (crashInfo=ESI, pair=EDI, three stack arguments, ret 0xC; src/vehicle/crashdirector.cpp): `slot` is that of the racer that
// causes the crash, `pair` the contact with another car and `crashInfo` what is remembered as the cause; both may be 0.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *director, CSlotCar *car, int slot, const CSlotContact *pair,
                                   const CRaceResult *crashInfo);
// StartCrashOfRaceCar for callers that have CVec4 or CMatrix locals. They must use this wrapper: one direct call from such a
// function changes how the arguments are passed for all callers.
static __forceinline void CrashStartCall(CB3CrashActionDirector *director, void *car, int slot, const CSlotContact *pair,
                                         const CRaceResult *crashInfo)
{
    StartCrashOfRaceCar(director, (CSlotCar *)car, slot, pair, crashInfo);
}
// 0x00061FC0 (one stack argument, ret 4; src/frontend/raceresults.cpp).
void __stdcall OnRaceFinished(const void *request);
#define g_aftermathTint IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81 (cleared when a crash event starts)
#include "core/vec4init.h"
extern const CVec4F kPartAxisY;  // 0x0040ADF0 (0,1,0,0)
extern int   g_roadRageMedalTakedowns[3];                // 0x003C84B4 for bronze, silver, gold (2/4/6; 0x25AB0 overwrites them with the event's targets, truncated)
extern float g_lapMedalTimes[3];               // 0x003C84A8 in seconds for bronze, silver, gold (100/80/70; 0x24A40 overwrites them with the event's)
struct CCarMgr;
// 0x00111750 (g_carMgr=ESI, racer=EBX, two stack arguments: other, 0): returns the slot car.
CSlotCar *__stdcall InduceTrafficVehicleCrash(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero);

// The base of all eleven offline modes. It owns the showing of takedowns (m_takedownCameras) and adds the virtuals 65 and 66, which
// the online modes do not have. Every mode overrides OnTakedown and calls this one by its qualified name (0x26B90, 0x273F0), so
// the base's own table is not in the game; OnTakedown must be virtual all the same.
class CModeSlotsBase : public CB3StageLogic
{
public:
    virtual void UpdateCameras();                     // 0x000277E0 (slot 3 of all eleven)
    virtual void OnTakedown(CRacer *victim, CRacer *attacker); // 0x000278B0 (ret 8)
    // slot 65: whether to show this takedown. 0x155C0 returns true (9 modes); 0x243A0 (two-player race and road rage) only when
    // both racers are players.
    virtual bool UseTakedownCamera(const CRacer *a, const CRacer *b);
    virtual bool CanAdjustCameras() = 0;                 // slot 66 (0x155D0 / 0x155F0: m_state == 2 / 3)
    STakedownShow m_takedownCameras[2];               // +0x20
    int   m_state;                         // +0x40
};

// What the six modes other than crash share: running the showing of takedowns, and the pause when nobody plays.
class CModeSlots : public CModeSlotsBase
{
public:
    // Prepare, Update and StartReplay are overridden by every mode, which calls these by their qualified names; they must stay virtual.
    virtual bool StartReplay();                 // 0x000276C0 (ResetSlots)
    virtual void Update();                 // 0x00027700 (updates both slots, and pauses the game when no pad was touched for 300 s)
    bool ResetSlots() { return CModeSlots::StartReplay(); }
    void UpdateSlots() { CModeSlots::Update(); }
    virtual bool Prepare();                 // 0x00027670 (this=ECX; resets both slots, also sets m_worldPrepared)
    bool ResetSlotsAndFlag() { return CModeSlots::Prepare(); }
    virtual void OnTakedown(CRacer *victim, CRacer *attacker); // 0x000273F0 (ret 8; slot 23 of 0x3A9770/0x3A9D50/0x3A9FB8)
    virtual void Release();                 // 0x000247C0: m_finished, m_state, m_worldPrepared cleared (also slot 5, ICF; gamemodes/crashmode)
    virtual void Destruct() { m_finished = false; m_state = 0; m_worldPrepared = false; }    // folded into Release
    virtual bool CanAdjustCameras();                 // 0x000155D0: m_state == 2 (gameobj)
    virtual void OnIntroFinished();              // 0x00024800 (slot 7 of all six)
    virtual void OnPostCrashReset(CCarEntity *car);  // 0x00024960 (slot 20 of all six, ret 4)
    virtual bool HasRollingStart() { return true; }      // folded into 0x29800

    char  m_pad44;
    bool  m_secondHitPossible;                         // +0x45 the message TAKE HIM DOWN! can still come: two racers, no slam given (0x27500)
    char  m_slamCount;                         // +0x46 how often the player has been slammed (0x27500)
    char  m_pad47;
    float m_48;                         // +0x48 no reader found
};

// The defaults of the six modes other than crash; some modes override some of them.
class CModeRaceSlots : public CModeSlots
{
public:
    virtual void Construct();                                                     // 0x00026CA0
    virtual bool Prepare();                                                     // 0x00026CC0
    virtual void Update();                                                     // 0x00026D30 (0x3A9048, 0x3A9770, 0x3A9FB8; the tail of 0x3A9D50's)
    virtual bool StartReplay();                                                     // 0x000271F0
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result); // 0x00027250 (slot 18, ret 8)
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength);        // 0x00027500 (slot 25, ret 0x10)
};

// Burning lap: one car against the clock (g_game+0x2D9EC).
class CB3OfflineBurningLapLogic : public CModeRaceSlots
{
public:
    virtual bool Prepare();                                                     // 0x24770
    virtual bool StartReplay();                                                     // 0x248F0
    virtual void OnWorldPrepared();                                            // 0x24A40 (slot 27)
    virtual void OnTakedown(CRacer *victim, CRacer *attacker);                                 // 0x26B90 (slot 23, jmp 0x278B0 = CModeSlotsBase::OnTakedown)
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result); // 0x24940 (slot 18)
    virtual int  GetHUDType();                                                     // 0x24B60
    virtual int  GetTitleType();                                                  // 0x247D0
    virtual bool CanEndEarly();                                                     // 0x24B20 (slot 53)
    virtual int  GetResultsPageType() { return 2; }                                        // folded into 0x271E0
    virtual int  GetOfflineGameModeType() { return 4; }                                        // folded into 0x1F30D0
    virtual void OnRaceCarStartNewLap(CRacer *unused);                                       // 0x249D0 (slot 26, ret 4)
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength);        // 0x000249C0 (false, ret 0x10)
    virtual float GetBoostEarnScale();                                      // 0x00024B50 (slot 43: 3.0)
    virtual int  GetCheckpointMarkerFlags();                                                     // 0x000156B0: 18 (also 0x3A9EA0 slot 13, ICF; gameobj)
    virtual void Construct();                                                     // 0x00024750 (slot 0: slots, flags and m_state reset)
};

// Crash, one player (g_game+0x2DAFC), and the base of the other four crash modes below.
class CB3OfflineSingleCrashLogic : public CModeSlotsBase
{
public:
    virtual void StartLoadingTrack();                                 // 0x269A0
    virtual void OnIntroFinished();                              // 0x268D0 (slot 7)
    virtual void OnNonFatalCollision(CCarEntity *car, CB3TrafficVehicle *vehicle);      // 0x26A70 (slot 21, ret 8)
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result); // folded into 0x2BFE0 (COnlineCrashMode's)
    virtual void OnPreCrashReset(CCarEntity *) {}                   // folded into 0x249B0
    virtual void OnTakedown(CRacer *victim, CRacer *attacker);             // folded with CB3OfflineBurningLapLogic's 0x26B90
    virtual bool IsCrashType() { return true; }                 // folded into 0x29800
    virtual bool StartReplay();                                 // 0x26A30
    virtual int  GetTitleType();                              // 0x268A0
    virtual void OnWorldPrepared();                        // 0x26BD0 (slot 27)
    virtual void OnPostCrashReset(CCarEntity *car);                  // 0x26B50 (slot 20, ret 4)
    virtual bool ClearUpCrash(int racerIndex);                           // 0x269D0 (slot 33, ret 4)
    virtual bool Prepare();                                 // 0x25FD0 (slot 1)
    void EndEvent();                                  // 0x26C20 (this=ECX; only caller 0x675F5 with ECX = g_session+0x1B8)
    // Shared by the family 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40/0x3AA130.
    virtual void Construct();                                 // 0x00025FC0: m_stageFinished, m_state cleared
    virtual void Release();                                 // 0x00026890: m_stageFinished, m_state, m_worldPrepared cleared
    virtual bool HasStageFinished();                                 // 0x00026B40: m_stageFinished
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength);    // 0x00026BA0 (true, ret 0x10)
    virtual bool IsAftermathPlaying();                              // 0x00026C10: m_state == 4
    virtual bool CanAdjustCameras();                                 // 0x000155F0: m_state == 3 (gameobj)
    virtual bool IsCrashIntroPlaying();                                 // 0x00015610: m_state is 1 or 4 (gameobj)
    virtual int  GetHUDType();                                 // 0x000269C0: 10 (also 0x3A9650)
    virtual void GetGameModeScore(int playerId, const CB3FinishedScore *score, int *out);   // 0x26BB0 (slot 57 of all five, ret 0xC)

    virtual void Update();                                 // 0x00026050 (slot 2 of all five crash modes)

    float m_slowMotionStart;                                         // +0x44
    float m_finishTime;                                         // +0x48
    short m_crashNode[2];                                      // +0x4C per player: the road node where the crash began (0x2BFE0), not a number of crashes
    bool  m_loadingTrack;                                         // +0x50
    bool  m_stageFinished;                                         // +0x51
    bool  m_slowMotionArmed;                                         // +0x52
    bool  m_introStarted;                                         // +0x53
    bool  m_titleClosed;                                         // +0x54
};

// Crash Party: crash over a list of junctions, with two controllers (g_game+0x2DC04; set up by SetupCrashParty 0x5FB20).
class CB3Offline2PCrashPartyLogic : public CB3OfflineSingleCrashLogic
{
public:
    virtual void OnCrashStart(CCarEntity *car, const CRaceResult *result); // 0x27CC0
    virtual int  GetHUDType();                 // 0x00024B80: 14 (also 0x3A9C40, 0x3AA130 slots 10/13, ICF; gamemodes/crashmode)
    virtual bool IsTurnBased();                 // 0x00015650: more than one player in g_tourSetup (also 0x3A9650 slot 38; gameobj)
    virtual int  GetTitleType() { return 15; }                // folded into 0x15640, 0x29800
    virtual bool IsCooperative() { return true; }
    virtual bool UseCrashBattleScoring() { return true; }
};

// The same with one controller (g_game+0x2DBAC).
class CB3OfflineCrashPartyLogic : public CB3OfflineSingleCrashLogic
{
public:
    virtual int  GetTitleType() { return 15; }                // folded into 0x15640
    virtual bool IsTurnBased();                                 // folded with CB3Offline2PCrashPartyLogic's 0x15650 (gameobj)
};

// Team Crush: two players crash at once for one common score; rule 2 of SetupSplitScreen 0x5F7B0 (g_game+0x2DB54).
class CB3OfflineTeamCrashLogic : public CB3Offline2PCrashPartyLogic
{
public:
    virtual int  GetTitleType() { return 13; }                // folded into 0x15630, 0x23C10
    virtual bool IsTurnBased() { return false; }
};

// Double Impact: two players crash at once, against each other; rule 3 (g_game+0x2DC5C).
class CB3OfflineCrashBattleLogic : public CB3OfflineSingleCrashLogic
{
public:
    virtual int  GetHUDType() { return HUDTYPE_SPLIT_CRASH; }  // folded into 0x24B80, 0x24BA0, 0x29800
    virtual int  GetTitleType() { return 14; }
    virtual void OnCrashStart(CCarEntity *, const CRaceResult *) {}
    virtual bool IsCrashBattle() { return true; }
    virtual bool UseCrashBattleScoring() { return true; }
};

// Race, one player (g_game+0x2D9A0).
class CB3OfflineSingleRaceLogic : public CModeRaceSlots
{
public:
    virtual int GetTitleType();                               // 0x27170
    virtual int GetRacePositionType();                               // 0x000271E0: 2
    virtual int GetHUDType() { return HUDTYPE_RACE; }          // folded into 0x1E8760, 0x24B90
    virtual int GetResultsPageType() { return 1; }
    virtual int GetScoreModeFlags() { return 1; }
    virtual int GetOfflineGameModeType() { return 0; }
};

// Race, two players on a split screen (g_game+0x2DCB4).
class CB3Offline2PRaceLogic : public CB3OfflineSingleRaceLogic
{
public:
    virtual int  GetHUDType() { return HUDTYPE_SPLIT_RACE; }   // folded into 0x271E0
    virtual bool UseTakedownCamera(const CRacer *a, const CRacer *b);    // folded with CB3Offline2PRoadRageLogic's 0x243A0
};

// Road rage, one player (g_game+0x2DA88): take down as many rivals as possible.
class CB3OfflineRoadRageLogic : public CModeRaceSlots
{
public:
    virtual void OnWorldPrepared();                        // 0x25AB0 (slot 27; shared with 0x3A9B18)
    virtual void OnPreCrashReset(CCarEntity *car);                  // 0x25850 (slot 19, ret 4)
    virtual void OnTakedown(CRacer *victim, CRacer *attacker);             // 0x25A30 (slot 23, ret 8)
    virtual bool OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength);    // 0x25970 (slot 25, ret 0x10)
    virtual void OnPlayerCarDeath(CRacer *racer);                    // 0x25C50 (slot 29, ret 4)
    virtual bool Prepare();                                 // 0x25040 (sets +0x4C/+0x4D, then tail-calls CModeRaceSlots::Prepare)
    virtual void Update();                                 // 0x25050 (slot 2; shared with 0x3A9B18)
    virtual bool ClearUpCrash(int racerIndex);                           // 0x25F40 (slot 33, ret 4)
    virtual int  GetTitleType();                              // 0x25930
    virtual void GetGameModeScore(int playerId, const CB3FinishedScore *score, int *out);   // 0x25FB0 (slot 57, ret 0xC)
    virtual int  GetHUDType() { return HUDTYPE_ROAD_RAGE; }    // folded into 0x155E0, 0x1E8760, 0x17740, 0x24B90, 0x271E0, 0x29800
    virtual int  GetRacePositionType() { return 1; }
    virtual int  GetResultsPageType() { return 3; }
    virtual int  GetAIMode() { return 1; }
    virtual int  GetCheckpointMarkerFlags() { return 0; }
    virtual int  GetScoreModeFlags() { return 2; }
    virtual int  GetOfflineGameModeType() { return 3; }
    virtual bool IsRoadRage() { return true; }
    void OnCarWrecked(CRacer *racer, CRacer *other);      // 0x25CC0 (this=ECX, racer=EAX, other on the stack)
    // 0x25500 (slot 67), per frame: puts new, wrecked and lost rivals on the road near the player.
    virtual void UpdatePlayingState();

    bool  m_playerCanBeWrecked;                                         // +0x4C
    bool  m_4d;                                         // +0x4D no reader found
    char  m_pad4E[0x50 - 0x4E];
    float m_nextResetTime[6];                           // +0x50 per racer slot: not before this may a rival be put back near the player
    char  m_lockedBoostTakedown[2];                                      // +0x68 per player: made a takedown while boostBar.m_locked; at the player's
    char  m_pad6A[0x6C - 0x6A];                         //       next crash all rivals get difficultyType 2, which they already have
    int   m_shownMedal[2];                              // +0x6C per player: the medal last announced (EMedal)
};

// Road rage, two players (g_game+0x2DD00).
class CB3Offline2PRoadRageLogic : public CB3OfflineRoadRageLogic
{
public:
    virtual bool Prepare();                                 // 0x243D0
    virtual int  GetHUDType();                                 // 0x00015660: 8 (gameobj)
    virtual bool ClearUpCrash(int) { return true; }              // folded into 0x2B0C0, 0x29800
    virtual bool CarsBecomeFragileAfterBeingSlammed() { return true; }
    virtual bool UseTakedownCamera(const CRacer *a, const CRacer *b);    // 0x243A0
    virtual void UpdatePlayingState();                                 // 0x24400 (slot 67; calls the base's 0x25500 on the same object)
};

// Eliminator (g_game+0x2DA38; title 4 is the text "ELIMINATOR"): the last racer of each lap is out. Only events of a series use it.
class CB3OfflineLapEliminatorLogic : public CModeRaceSlots
{
public:
    virtual void OnWorldPrepared();                        // 0x24DF0 (slot 27)
    virtual void Update();                                 // 0x24BB0 (slot 2; ends in a tail call of CModeRaceSlots::Update)
    virtual int  GetHUDType() { return HUDTYPE_ELIMINATOR; }   // folded into 0x15600, 0x271E0, 0x1F30D0, 0x297E0, 0x1E8760
    virtual int  GetRacePositionType() { return 2; }
    virtual int  GetResultsPageType() { return 4; }
    virtual int  GetTitleType() { return 4; }
    virtual int  GetCheckpointMarkerFlags() { return 9; }
    virtual int  GetScoreModeFlags() { return 1; }
    virtual int  GetOfflineGameModeType() { return 1; }
    int   m_numEliminated;                              // +0x4C racers put out so far
    virtual bool ClearUpCrash(int racerIndex);                           // 0x24EE0 (slot 33, ret 4)
    virtual void OnRaceCarStartNewLap(CRacer *racer);                    // 0x24E30 (slot 26, ret 4)
    void EliminateRacer(CRacer *racer);                     // 0x24F10 (this=EAX)
};

// 0x001714F0 (value=EAX, carField=ECX, driver=ESI: an AI driver, a racer-shaped object).
// Puts an AI car on the road at the track point `value`. Lives in src/ai/b3aicar.cpp.
void ResetCarInSlice(int value, void *carField, CRacer *driver);

#endif
