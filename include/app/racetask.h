// The race stages: objects inside the game object (g_game) that run one kind of race. The stage the game runs is
// CB3Game::current (0x4D5370). Below the classes: names for the places in the big objects that the stages set up.
//
//   vtable 0x3A9ACC  CB3OnePlayerStage             g_game+0x2D430 (src/app/oneplayerstage.cpp)     one player
//   vtable 0x3A9E5C  CB3OnlineStage                g_game+0x2D7C8 (src/app/onlinestage.cpp)   online
//   vtable 0x3A939C  CB3TwoPlayerSplitScreenStage  g_game+0x2D5F8 (src/app/splitscreenstage.cpp) split screen
//
// The base of all stages is CStageBase (app/stagebase.h). What these three share is in CRaceStage; its functions are in
// oneplayerstage.cpp.
#ifndef APP_RACETASK_H
#define APP_RACETASK_H

#include "core/inobject.h"
#include "core/defs.h"
#include "gamemodes/task.h"
#include "app/stagebase.h"
#include "gamemodes/stagelogic.h"       // the rules of the game mode, CStageBase::mode

// What the three race stages share. In the PS2 prototype each has these functions of its own; here the linker keeps one of each.
class CRaceStage : public CStageBase
{
public:
    virtual bool StartReplay();                         // slot 5, 0x0001A8B0: starts the mode's replay and sets g_replayRunning; false = there is none
    virtual int  GetNumLaps();                          // slot 6, 0x0001A8D0: of the event
    virtual void Destruct() = 0;                        // slot 7 (NullFunction 0x20CD0 in most)
};

// 0x3A9ACC: the single-player race.
class CB3OnePlayerStage : public CRaceStage
{
public:
    virtual void Construct();                           // 0x00019FE0
    virtual bool Prepare();                             // 0x0001A000
    virtual void Update();                              // 0x0001A130
    virtual void Render();                              // 0x0001A6A0
    virtual void Release();                             // 0x0001A830
    virtual void Destruct() {}                          // NullFunction (0x20CD0)
};

// 0x3A9E5C: the online race (net session 0x572980).
class CB3OnlineStage : public CRaceStage
{
public:
    virtual void Construct();                           // 0x0001A910
    virtual bool Prepare();                             // 0x0001A930
    virtual void Update();                              // 0x0001AC30
    virtual void Render();                              // 0x0001AD00
    virtual void Release();                             // 0x0001ADF0
    virtual int  GetNumLaps();                          // 0x0001AF30: m_lapCount
    virtual void Destruct();                            // 0x0001AF20

    char  pad1c4[4];
    int   m_1c8;                                        // +0x1C8 cleared by Prepare, no reader found
    int   m_lapCount;                                   // +0x1CC laps, or rounds of a crash mode, as agreed in the lobby: set by OnlineLoadGameInfo (g_onlineNumLaps)
    int   step;                                         // +0x1D0 step of Prepare: LOADSTEP_ (core/loadsteps.h), 2 to 7 in between
};

// 0x3A939C: the two-player split-screen race.
class CB3TwoPlayerSplitScreenStage : public CRaceStage
{
public:
    virtual void Construct();                           // 0x00020970
    virtual bool Prepare();                             // 0x000209A0
    virtual void Update();                              // 0x00020AC0
    virtual void Render();                              // 0x00020B30
    virtual void Release();                             // 0x00020C70
    virtual void Destruct() {}                          // NullFunction (0x20CD0)

    char  pad1c4[0x1C8 - 0x1C4];
    int   m_wins[2];                                    // +0x1C8 events that each player has won against the other (game/teamcrashtally.h)
};

// Race start-up globals.
#define g_replayRunning IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA
#define g_initialMenuState IN_OBJECT(g_game, 0x2d0b0, CgsID *)  // 0x004D4250

// The two players at this console: twice CViewSlot (game/gameobj.h; slot0Entry .. of CB3Game), also in use in the menus.
struct CPad;
#define g_racePad IN_OBJECT(g_game, 0x28930, CPad **)  // 0x004CFAD0 the first player's pad
#define g_raceLocalPlayer IN_OBJECT(g_game, 0x28948, char *)  // 0x004CFAE8 his number, an index into CInput::padOfPlayer
#define g_racePad2 IN_OBJECT(g_game, 0x28954, CPad **)  // 0x004CFAF4 the second player's pad (split screen)
#define g_raceLocalPlayer2 IN_OBJECT(g_game, 0x2896c, char *)  // 0x004CFB0C
#define g_raceStartTime IN_OBJECT(g_game, 0x2894c, float *)  // 0x004CFAEC in spite of its name: when he last pressed something (g_audioTime). The stages set it to now
#define g_player1Active IN_OBJECT(g_game, 0x28950, bool *)  // 0x004CFAF0 he takes part in the race: he can pause it
#define g_raceStartTime2 IN_OBJECT(g_game, 0x28970, float *)  // 0x004CFB10 as g_raceStartTime, of the second player
#define g_player2Active IN_OBJECT(g_game, 0x28974, bool *)  // 0x004CFB14

// The picture rate and the frame timer: halfRateRequest, halfRateOn and timerMode of CB3Game (game/b3game.h).
#define g_halfRateRequest IN_OBJECT(g_game, 0x2e1ed, bool *)  // 0x004D538D a stage asks for 30 pictures a second instead of 60
#define g_halfRateOn IN_OBJECT(g_game, 0x2e1ee, bool *)  // 0x004D538E it is so
#define g_frameTimerMode IN_OBJECT(g_game, 0x2e1f0, int *)  // 0x004D5390 TIMERMODE_ (cg1/frametimer.h)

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

// The rules of Team Crush and Double Impact, inside g_game: with them the online stage does not change the picture rate in a crash.
#ifndef OWN_g_onlineCoOpCrash
#define g_onlineCoOpCrash IN_OBJECT(g_game, 0x2de5c, char (*)[])  // 0x004D4FFC (g_game+0x2DE5C)
#else
extern char g_onlineCoOpCrash[];  // 0x004D4FFC
#endif
#ifndef OWN_g_onlineCompCrash
#define g_onlineCompCrash IN_OBJECT(g_game, 0x2ded0, char (*)[])  // 0x004D5070 (g_game+0x2DED0)
#else
extern char g_onlineCompCrash[];  // 0x004D5070
#endif

// ---- functions and objects of other modules ----
class CViewCamera;
class CGraphicsManager;
extern CGraphicsManager g_graphicsManager;  // 0x004D6170 (render/graphicsmgr.h)
// The two views' cameras are places in the graphics manager, not objects of their own
#define g_viewCamera IN_OBJECT(g_graphicsManager, 0x90, CViewCamera *)              // 0x004D6200
#define g_invViewWidth IN_OBJECT(g_graphicsManager, 0x120, float *)                 // 0x004D6290
struct SBlurView;                                                                   // render/blurview.h
#define g_boostEffectView IN_OBJECT(g_graphicsManager, 0x1D0, SBlurView *)          // 0x004D6340
struct CRacer;
// 0x00179FD0 SetupBoostFx (score/boostfx, score/boostfx.h): racer=EAX, view=EBX, fx on the stack (cdecl).
// Must keep the order (view, racer, fx): its callers set up racer first.
// The race tasks pass the view camera and the boost effect block; this is that call.
void SetupBoostFx(const CViewCamera *view, CRacer *racer, SBlurView *fx);
inline void UpdateBoostEffects(CRacer *racers, CViewCamera *camera, SBlurView *fx)
{
    SetupBoostFx(camera, racers, fx);
}

// The world of a race at 0x0060EA00: the racers, traffic, road graph and the clock (world/entitymgr.h).
class CB3World
{
public:
    CB3World() {}                       // must stay: it puts g_world among the objects that start-up code constructs
    char m_members[0x144388];           // the whole object: names for its places are IN_OBJECT macros (core/inobject.h)

    void BeginFrame();                 // 0x001AE2A0 (this=ESI): draws the world in one view, the whole of it
    void RenderTwoPlayer();            // 0x001AE2F0 (this=ESI): the same in both halves of a split screen
    void Construct();                 // 0x001A9C50 (this on the stack, ret 4; called by CB3Game::Init)
    void Update();                 // 0x001AA720 (this on the stack, ret 4; called by CB3Game::UpdateCurrent)
};
extern CB3World g_world;          // 0x0060EA00

#define g_viewCamera2 IN_OBJECT(g_graphicsManager, 0x130, CViewCamera *)            // 0x004D62A0 (split screen)
#define g_invViewWidth2 IN_OBJECT(g_graphicsManager, 0x1C0, float *)                // 0x004D6330
#define g_boostEffectView2 IN_OBJECT(g_graphicsManager, 0x270, SBlurView *)  // 0x004D63E0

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
