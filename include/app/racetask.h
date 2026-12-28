// The race stages: objects inside the game object (g_game) that run one kind of race. The stage the game runs is
// CB3Game::current (0x4D5370).
//
//   vtable 0x3A9ACC  CB3OnePlayerStage             g_game+0x2D430 (src/app/worldtime.cpp)     one player
//   vtable 0x3A9E5C  CB3OnlineStage                g_game+0x2D7C8 (src/app/onlinestage.cpp)   online
//   vtable 0x3A939C  CB3TwoPlayerSplitScreenStage  g_game+0x2D5F8 (src/app/splitscreenstage.cpp) split screen
//
// Slots 5 (0x1A8B0) and 6 (0x1A8D0) are the base class's, defined in worldtime.cpp. game/raceobj.h's CLink is the same
// class as CTaskLink here, declared a second time.
#ifndef APP_RACETASK_H
#define APP_RACETASK_H

#include "core/inobject.h"
#include "core/defs.h"
#include "gamemodes/task.h"
#include "app/stagebase.h"

// The rules of the game mode as the stages see them: the same class as gamemodes/gamemode.h's CB3StageLogic. Where a slot has
// another name here, the name there ("= ...") is the better one.
class CTaskMode
{
public:
    virtual void Construct(); virtual void Prepare();
    virtual void Update();                              // slot 2 (+0x08)
    virtual void Render();                              // slot 3 (+0x0C) = UpdateCameras
    virtual void Stop();                                // slot 4 (+0x10) = Release
    virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual bool WantsExit();                           // slot 8 (+0x20) = HasStageFinished
    virtual bool IsFinished();                          // slot 9 (+0x24) = StartReplay: sets the replay up, false if there is none
    virtual int  HudLayout();                           // slot 10 (+0x28) = GetHUDType, for CB3HUDManager::hudLayout
    virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart();
    virtual void OnPreCrashReset(); virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit();
    virtual void OnTakedown(); virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap();
    virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath();
    virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack();
    virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType();
    virtual int  ReplayType();                          // slot 37 (+0x94; 3 = no ghost link) = GetOnlineGameModeType
    virtual void IsTurnBased(); virtual void IsCooperative(); virtual void IsCrashBattle();
    virtual bool ShowsReplayWorld();                    // slot 41 (+0xA4) = IsCrashIntroPlaying
    virtual void UseCrashBattleScoring(); virtual void GetBoostEarnScale(); virtual void IsRoadRage(); virtual void IsCrashType();
    virtual bool CanRestart();                          // slot 46 (+0xB8); such a mode also shows "Get Ready!" instead of a countdown (DrawRaceMessages)
    virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered(); virtual void SetGameModeStatusMessageArrived();
    virtual void LeaveLobby(); virtual void AllowRestartButton(); virtual void CanEndEarly(); virtual void SetFirstResultsPageContinuePressed();
    virtual void SetSecondResultsPageContinuePressed();
    virtual bool IsPaused(int player);                  // slot 56 (+0xE0) = IsUsingTakedownCamera
};

// The common base of the race stages.
class CTaskLink : public CStageBase                     // slots 0, 2, 3 and 4 and the data: app/stagebase.h
{
public:
    // slot 1, 0x00017450 (base, game/gameobj.cpp): starts the race the task was set up for. Must stay
    // virtual, although no vtable holds it: the overrides call it qualified (`CTaskLink::Start()`).
    virtual bool Start();
    virtual bool IsFinished();                          // slot 5, 0x0001A8B0 (base): not a question; it starts the replay and sets g_raceOver
    virtual int  GetLapCount();                         // slot 6, 0x0001A8D0 (base)
    virtual void StartReplay() = 0;                           // slot 7 (NullFunction 0x20CD0 in most)
};

// 0x3A9ACC: the single-player race.
class CB3OnePlayerStage : public CTaskLink
{
public:
    virtual void Reset();                               // 0x00019FE0
    virtual bool Start();                               // 0x0001A000
    virtual void Update();                              // 0x0001A130
    virtual void Render();                              // 0x0001A6A0
    virtual void Stop();                                // 0x0001A830
    virtual void StartReplay() {}                             // NullFunction (0x20CD0)
};

// 0x3A9E5C: the online race (net session 0x572980).
class CB3OnlineStage : public CTaskLink
{
public:
    virtual void Reset();                               // 0x0001A910
    virtual bool Start();                               // 0x0001A930
    virtual void Update();                              // 0x0001AC30
    virtual void Render();                              // 0x0001AD00
    virtual void Stop();                                // 0x0001ADF0
    virtual int  GetLapCount();                         // 0x0001AF30
    virtual void StartReplay();                               // 0x0001AF20

    char  pad1c4[4];
    int   m_1c8;                                        // +0x1C8 cleared by Start
    int   m_lapCount;                                   // +0x1CC
    int   step;                                         // +0x1D0 step of Start; 0x17 running, 0x18 stopped, 0x19 after StartReplay
};

// 0x3A939C: the two-player split-screen race.
class CB3TwoPlayerSplitScreenStage : public CTaskLink
{
public:
    virtual void Reset();                               // 0x00020970
    virtual bool Start();                               // 0x000209A0
    virtual void Update();                              // 0x00020AC0
    virtual void Render();                              // 0x00020B30
    virtual void Stop();                                // 0x00020C70
    virtual void StartReplay() {}                             // NullFunction (0x20CD0)

    char  pad1c4[0x1C8 - 0x1C4];
    int   m_1c8;                                        // +0x1C8
    int   m_1cc;                                        // +0x1CC
};

// Race start-up globals.
#define g_raceOver IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA
#define g_initialMenuState IN_OBJECT(g_game, 0x2d0b0, CgsID *)  // 0x004D4250

// Per-race view state at 0x4CFAD0 (g_game+0x28930).
struct CPad;
#define g_racePad IN_OBJECT(g_game, 0x28930, CPad **)  // 0x004CFAD0 the local player's pad
#define g_raceLocalPlayer IN_OBJECT(g_game, 0x28948, char *)  // 0x004CFAE8
#define g_racePad2 IN_OBJECT(g_game, 0x28954, CPad **)  // 0x004CFAF4 the second player's pad (split screen)
#define g_raceLocalPlayer2 IN_OBJECT(g_game, 0x2896c, char *)  // 0x004CFB0C
#define g_raceStartTime IN_OBJECT(g_game, 0x2894c, float *)  // 0x004CFAEC
#define g_raceViewReset IN_OBJECT(g_game, 0x28950, bool *)  // 0x004CFAF0
#define g_raceStartTime2 IN_OBJECT(g_game, 0x28970, float *)  // 0x004CFB10
#define g_raceViewFlag IN_OBJECT(g_game, 0x28974, bool *)  // 0x004CFB14

// Fields of g_game that CB3Game does not name.
#define g_frameSaverOn IN_OBJECT(g_game, 0x2e1ed, bool *)  // 0x004D538D
#define g_screenSaverOn IN_OBJECT(g_game, 0x2e1ee, bool *)  // 0x004D538E
#define g_frameTimerMode IN_OBJECT(g_game, 0x2e1f0, int *)  // 0x004D5390

#define g_audioNumPlayers IN_OBJECT(g_vehicleAudioMgr, 0x8, int *)  // 0x0040E128

// The event that is being driven: its medal targets (a lap time, a number of takedowns or a crash total, by the kind of
// event) and its number of laps.
struct CLapSource
{
    char  pad[0x3A0];
    float goldTarget;                   // +0x3A0
    float silverTarget;                 // +0x3A4
    float bronzeTarget;                 // +0x3A8
    int   crashBreakerCars;             // +0x3AC cars that have to crash before the player gets the Crash Breaker
    char  pad3B0[0x3B8 - 0x3B0];
    int   laps;                         // +0x3B8
};
#define g_gameDataLoaded IN_OBJECT(g_world, 0x126b20, int *)  // 0x00735520
#define g_currentEvent IN_OBJECT(g_world, 0x126b24, CLapSource **)  // 0x00735524

// The game-mode objects inside g_game whose HUD state the online task leaves alone.
#ifndef OWN_g_modeA
#define g_modeA IN_OBJECT(g_game, 0x2de5c, char (*)[])  // 0x004D4FFC (g_game+0x2DE5C)
#else
extern char g_modeA[];  // 0x004D4FFC
#endif
#ifndef OWN_g_modeB
#define g_modeB IN_OBJECT(g_game, 0x2ded0, char (*)[])  // 0x004D5070 (g_game+0x2DED0)
#else
extern char g_modeB[];  // 0x004D5070
#endif

// ---- functions and objects of other modules ----
class CViewCamera;
class CGraphicsManager;
extern CGraphicsManager g_graphicsManager;  // 0x004D6170 (render/graphicsmgr.h)
// The two views' cameras are places in the graphics manager, not objects of their own
#define g_viewCamera IN_OBJECT(g_graphicsManager, 0x90, CViewCamera *)              // 0x004D6200
#define g_invViewWidth IN_OBJECT(g_graphicsManager, 0x120, float *)                 // 0x004D6290
struct CBoostEffectView;
#define g_boostEffectView IN_OBJECT(g_graphicsManager, 0x1D0, CBoostEffectView *)   // 0x004D6340
struct CRacer;
// 0x00179FD0 SetupBoostFx (score/boostfx, score/boostfx.h): racer=EAX, view=EBX, fx on the stack (cdecl).
// Must keep the order (view, racer, fx): its callers set up racer first.
// The race tasks pass the view camera and the boost effect block; this is that call.
struct CBoostView;
struct CBoostFx;
void SetupBoostFx(const CBoostView *view, CRacer *racer, CBoostFx *fx);
inline void UpdateBoostEffects(CRacer *racers, CViewCamera *camera, CBoostEffectView *view)
{
    SetupBoostFx((const CBoostView *)camera, racers, (CBoostFx *)view);
}

// The world of a race at 0x0060EA00: the racers, traffic, road graph and the clock (debug/entitymgr.h).
class CB3World
{
public:
    CB3World() {}                       // must stay: it puts g_world among the objects that start-up code constructs
    char m_members[0x144388];           // the whole object: names for its places are IN_OBJECT macros (core/inobject.h)

    void BeginFrame();                 // 0x001AE2A0 (this=ESI)
    void BeginReplayFrame();            // 0x001AE2F0 (this=ESI)
    void Construct();                 // 0x001A9C50 (this on the stack, ret 4; called by CB3Game::Init)
    void Update();                 // 0x001AA720 (this on the stack, ret 4; called by CB3Game::UpdateCurrent)
};
extern CB3World g_world;          // 0x0060EA00

#define g_viewCamera2 IN_OBJECT(g_graphicsManager, 0x130, CViewCamera *)            // 0x004D62A0 (split screen)
#define g_invViewWidth2 IN_OBJECT(g_graphicsManager, 0x1C0, float *)                // 0x004D6330
#define g_boostEffectView2 IN_OBJECT(g_graphicsManager, 0x270, CBoostEffectView *)  // 0x004D63E0

void HudBeginBatch();                   // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30 (2D library)
void DrawWorldTime();                   // 0x0001A590 (debug text "World Time %.5f")
void DrawRaceMessages(CRacer *racer);   // 0x0001A1E0 (racer=EAX; countdown and race messages)


#ifndef OWN_g_fe_5A3759
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759 (frontend/femode.h)
#else
extern bool g_onlineStage;  // 0x005A3759
#endif

#endif
