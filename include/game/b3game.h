// CB3Game: the game itself, one global object g_game at 0x004A71A0 (over 0x2E220 bytes). It is constructed by
// 0x00015790 at start-up and owns the input, the frame clock, the start-up loading, the race set-ups, the 16
// game-mode objects and the stage that runs (`current`, a CStageBase of app/stagebase.h): the front end or a race.
// src/game/gameobj.cpp has its functions; the name of this file is from a time when it was taken for the race.
// Many member names are still offsets or guesses.
#ifndef GAME_B3GAME_H
#define GAME_B3GAME_H

#include "core/inobject.h"
#include "core/defs.h"                 // CgsID
#include "assets/idlist.h"              // CIdList (trackList)
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "game/input.h"
#include "gamemodes/task.h"
#include "track/crashtournament.h"

// The event being played in a series; only its id is known.
struct CEventInfo
{
    char             pad[8];
    unsigned __int64 id;                // 0x08
};

// +0x2E070: the task that runs a series of events, track/series.h's CB3ChampionshipChallenge (vtable 0x3A962C). This is a view
// of its data only, so that CB3Game does not need the class; comparisons with CStageBase::owner cast its address.
struct CSeriesView
{
    char        pad[8];                 // vptr, m_04
    struct CSeriesInfo *info;           // +0x08 (0x4D5218) CB3ChampionshipChallenge::m_info
    CEventInfo *event;                  // +0x0C (0x4D521C) CB3ChampionshipChallenge::m_event
    int         stage;                  // +0x10 (0x4D5220) CB3ChampionshipChallenge::m_stage
    int         points[6];              // +0x14 by racer
    int         lastPoints[6];          // +0x2C before the last race
    char        order[6];               // +0x44 racer index by position
    char        lastOrder[6];           // +0x4A before the last race
    int         totalPoints;            // +0x50 (0x4D5260) burnout points of the player in all its races
    int         totalTakedowns;         // +0x54 (0x4D5264)
};

// CB3Game::loadStep: what the program loads at the start. Most steps start to read a file that the next one waits for.
enum EGameLoadStep
{
    GAMELOAD_DISC         = 1,          // wait until the disc can be read
    GAMELOAD_TEXTURES     = 2,          // the shared textures
    GAMELOAD_TEXTS        = 3,
    GAMELOAD_CAR_LIST     = 4,
    GAMELOAD_TRACK_LIST   = 5,
    GAMELOAD_PROGRESSION  = 6,          // the events of the World Tour
    GAMELOAD_COUNT_EVENTS = 7,
    GAMELOAD_PROFILE      = 8,          // an empty profile and empty records; also the water and glass textures
    GAMELOAD_SOUND        = 9,
    GAMELOAD_NETWORK      = 10,
    GAMELOAD_LOGIN_ICON   = 11,         // of the online account
    GAMELOAD_WAIT_ICON    = 12,
    GAMELOAD_CAR_PICTURES = 13,         // their directory
    GAMELOAD_LAST         = 14          // the clocks, the flags and the tuning values; no file
};

struct CB3Game
{
    CB3Game() {}                      // must stay: it places g_game among the start-up objects; the real constructor 0x15790 is ConstructGame
    char        pad0[0x702C];
    // CGameOptions (input/options.h) is 0x7000..0x7040; padRumble is its rumble[4] (+0x2C) and the
    // bytes after it (CB3MyBurnoutProfileState reads [0x13]).
    bool        padRumble[0x14];        // 0x702C (0x004AE1CC) per-pad vibration switch (front end)
    // The frame clock (Init 0x15A60, Update 0x165F0). Must be members: accesses through a cast store in another order.
    int         clock7040[5];           // 0x7040 cleared by Init / Update
    int         frameCount7054;         // 0x7054 copy of g_frameCount
    int         clock7058;              // 0x7058 = 1
    float       frameStep705C;          // 0x705C g_frameStep
    float       clock7060;              // 0x7060
    int         clock7064;              // 0x7064 = 1
    bool        clock7068;              // 0x7068
    char        pad7069[3];
    CInput      input;                  // 0x706C (0x004AE20C)
    // Also inside this object, but not declared as members here:
    //   0x28980 the two CB3PlayerCameraManager objects, g_playerFlows (race/playerflow.h);
    //   0x2A220 the CSaveDevice g_saveDevice (cg1/savedevice.h; its m_error is 0x4D1FC0), whose header
    //           needs <xtl.h>, which clashes with the HUD's D3D declarations.
    char        pad1[0x28930 - 0x706C - sizeof(CInput)];
    // The two local players' name slots (Init 0x15A60, LoadStep 0x15F10, Update 0x165F0).
    char       *slot0Entry;             // 0x28930 g_onlinePlayersTable entry
    short       slot0Name[10];          // 0x28934
    int         slot0Pad;               // 0x28948 pad index
    float       slot0Time;              // 0x2894C g_audioTime
    bool        slot0Active;            // 0x28950
    char        pad28951[3];
    char       *slot1Entry;             // 0x28954
    short       slot1Name[10];          // 0x28958
    int         slot1Pad;               // 0x2896C
    float       slot1Time;              // 0x28970
    bool        slot1Active;            // 0x28974
    char        pad28975[0x2AE38 - 0x28975];
    // The start-up load buffers and flags (LoadStep 0x15F10).
    int         idLo;                   // 0x2AE38 state of a random generator, a CRandom (Init 0x02B9D6F8FD462907)
    int         idHi;                   // 0x2AE3C
    int         globalTxdBuf;           // 0x2AE40 Data/Global.txd lock
    bool        globalTxdLoaded;        // 0x2AE44
    char        pad2AE45[3];
    int         prgData;                // 0x2AE48 the relocated Data/PrgData.bin
    bool        textBankLoaded;         // 0x2AE4C
    bool        headBankLoaded;         // 0x2AE4D
    bool        prgDataLoaded;          // 0x2AE4E
    bool        icoLoaded;              // 0x2AE4F Data/EALogin.ico
    char        pad2AE50[0x10];
    char        vehicleList[0x1000];    // 0x2AE60 pveh/vlist.bin
    // The list of tracks. It must be a member here (0x5FB20).
    CIdList     trackList;              // 0x2BE60 (0x004D3000) Tracks/tlist.bin
    char        pad2CA68[0x2CE60 - 0x2BE60 - sizeof(CIdList)];
    bool        vehicleListLoaded;      // 0x2CE60
    bool        trackListLoaded;        // 0x2CE61
    bool        pollWhileLoading;                 // 0x2CE62
    char        pad2CE63[5];
    // The program's stages, then the rules of the game modes, then the challenges. Only their place is declared: other files
    // reach them by IN_OBJECT macros. For the stages these are g_frontEnd (app/feloader.h), g_tracker, g_crashSetup1P, g_special
    // (crashSetup2P) and g_onlineSetup (game/eventrequest.h).
    char        frontEnd[0x2D0F0 - 0x2CE68];            // 0x2CE68 CB3FrontEnd
    char        carViewer[0x2D430 - 0x2D0F0];           // 0x2D0F0 CCarViewer (g_tracker)
    char        crashSetup1P[0x2D5F8 - 0x2D430];        // 0x2D430 CB3OnePlayerStage: any race of one player
    char        crashSetup2P[0x2D7C8 - 0x2D5F8];        // 0x2D5F8 (0x004D4798) CB3TwoPlayerSplitScreenStage: any race of two players
    char        onlineSetup[0x2D9A0 - 0x2D7C8];         // 0x2D7C8 CB3OnlineStage
    char        singleRaceLogic[0x2D9EC - 0x2D9A0];     // 0x2D9A0
    char        burningLapLogic[0x2DA38 - 0x2D9EC];     // 0x2D9EC
    char        lapEliminatorLogic[0x2DA88 - 0x2DA38];  // 0x2DA38
    char        roadRageLogic[0x2DAFC - 0x2DA88];       // 0x2DA88
    char        singleCrashLogic[0x2DB54 - 0x2DAFC];    // 0x2DAFC
    char        teamCrashLogic[0x2DBAC - 0x2DB54];      // 0x2DB54 crash with two players at once
    char        crashParty1PLogic[0x2DC04 - 0x2DBAC];        // 0x2DBAC g_crashParty1PLogic
    char        crashParty2PLogic[0x2DC5C - 0x2DC04];        // 0x2DC04 crash with two controllers in turn
    char        crashBattleLogic[0x2DCB4 - 0x2DC5C];    // 0x2DC5C
    char        race2PLogic[0x2DD00 - 0x2DCB4];         // 0x2DCB4
    char        roadRage2PLogic[0x2DD74 - 0x2DD00];     // 0x2DD00
    char        onlineSingleRaceLogic[0x2DDD8 - 0x2DD74];        // 0x2DD74 by the rule number of SetupOnlineRace 0x5FD30
    char        onlineRoadRageLogic[0x2DE5C - 0x2DDD8];        // 0x2DDD8
    char        onlineCoOpCrash[0x2DED0 - 0x2DE5C];     // 0x2DE5C
    char        onlineCompCrash[0x2DF44 - 0x2DED0];     // 0x2DED0
    char        onlineTurnCrash[0x2E068 - 0x2DF44];     // 0x2DF44
    char        singleChallenge[8];                     // 0x2E068 CB3SingleChallenge (g_singleRace)
    CSeriesView series;                 // 0x2e070 (0x004D5210)
    char        pad3[0x2e0d0 - 0x2e070 - sizeof(CSeriesView)];
    CCrashTournamentTurn crashTournament;             // 0x2e0d0 (0x004D5270)
    char        pad4[0x2e188 - 0x2e0d0 - sizeof(CCrashTournamentTurn)];
    bool        b2E188;                 // 0x2e188 set by Init
    char        pad2E189[3];
    void       *textBank;               // 0x2e18c g_textBank's file (Data/Global??.bin)
    void       *headBank;               // 0x2e190 Data/Head??.bin
    char        pad2E194[0x2e1c8 - 0x2e194];
    int         netStampJumped;         // 0x2e1c8 set to 1 when a network player's stamp jumps by more than 4; no reader known
    char        pad2E1CC[4];
    CStageBase *current;                // 0x2e1d0 (0x004D5370) the stage that runs, or 0; g_session is the same variable
    CStageBase *nextTask;               // 0x2e1d4 the stage that comes next (`state` 6), or 0
    bool        quit;                   // 0x2e1d8 (0x004D5378; main() ends when it is set)
    char        pad5[0x2e1dc - 0x2e1d9];
    int         pausedBy;          // 0x2e1dc (0x004D537C; -1 = none)
    int         pauseRequest;                // 0x2e1e0 (0x004D5380; the player who asks for a pause, -1 = none; CModeSlots::Update 0x27700 asks for player 0 after 300 s idle)
    int         resumeRequest;               // 0x2e1e4 (0x004D5384)
    // Start-up loading and the picture rate. Must be members: accesses through a cast compile differently (0x16D00).
    int         loadStep;               // 0x2e1e8 (0x004D5388) LoadStep 0x15F10 state
    bool        worldLoaded;               // 0x2e1ec (0x004D538C) the world has been loaded (PrepareWorld's result)
    bool        halfRateRequest;           // 0x2e1ed (0x004D538D) asks for 30 pictures a second (split screen, crash); not a screen saver
    bool        halfRateOn;                // 0x2e1ee (0x004D538E) the same once done: a picture every second vertical blank (render state 0x7F)
    char        pad2E1EF;
    int         stepSaver;              // 0x2e1f0 (0x004D5390) the frame timer's m_mode that the stage wants (g_frameTimerMode)
    int         stepNormal;             // 0x2e1f4 (0x004D5394) overrides stepSaver unless it is 3
    int         bootState;              // 0x2e1f8 (0x004D5398)
    int         textBankBuf;            // 0x2e1fc (0x004D539C) Data/Global??.bin lock
    int         headBankBuf;            // 0x2e200 (0x004D53A0) Data/Head??.bin lock
    int         prgDataBuf;             // 0x2e204 (0x004D53A4) Data/PrgData.bin lock
    bool        b2E208;                 // 0x2e208
    bool        b2E209;                 // 0x2e209
    bool        b2E20A;                 // 0x2e20a
    char        pad2E20B;
    int         frameSteps;             // 0x2e20c (0x004D53AC) frames this step
    float       frameDt;                // 0x2e210 (0x004D53B0) g_raceFrameTime
    // What the program is doing, GAMESTATE_ (game/gamemodes.h). `mode` is this frame's state, `state` the one asked for the next
    // frame (Update copies it). 2 and 3 leave the program (main).
    int         state;                  // 0x2e214
    int         mode;                   // 0x2e218
    bool        worldRunning;                   // 0x2e21c
    bool        stopWorldRequest;                 // 0x2e21d (0x004D53BD; set by the flow camera 0x1659A0, cleared by Update 0x165F0)
    bool        runWorldRequest;                 // 0x2e21e (0x004D53BE; set by flow handlers)

    int  IsHeld();
    void LeaveFor(CStageBase *t);
    bool IsCrashMode();             // 0x00017310 (this=EAX, ret AL)
    bool IsInSeries();
    bool IsTeamCrashTwoPlayer();

    // src/game/gameobj.cpp.
    void Init();                        // 0x00015A60 (this on the stack, ret 4)
    bool StartTask();                   // 0x00016E00 (this=EDI): sound service, current->Prepare(), frame step
    void UpdateCurrent();               // 0x00017060 (this on the stack, ret 4): net session + current->Update()
    void RenderCurrent();               // 0x000171A0 (this on the stack, ret 4): screen offset, current->Render()
    bool BeginTask();                   // 0x00017250 (this=EAX)
    void SetUsLanguage(const char **globalBank, const char **headBank);   // 0x000173B0 (EAX, ECX, this on the stack)

    // frontend/screens/languageselect.cpp: install a loaded text bank file (Data/Global??.bin as
    // textBank, Data/Head??.bin as headBank) and relocate its string offsets. this=ECX, data=EAX.
    bool SetTextBank(void *data);       // 0x00077430
    bool SetHeadBank(void *data);       // 0x00077470

    // src/game/gameobj.cpp.
    void FrameService();                // 0x000170B0 (this=EDI): net event, sound service, frame-time scale
    void ShutDownGame();                // 0x00016D00 (this=EDI): tears down the audio/session/flow state
    void UpdatePreSimulation();            // 0x00016EF0 (this=ESI): pause/resume bookkeeping around the front end
    // The start-up loading, a state machine that returns true when done, and one frame of the game
    // (both: this on the stack, ret 4).
    bool LoadStep();                    // 0x00015F10
    void Update();                   // 0x000165F0
};

// Layout checks (compile-time; a wrong offset gives a negative array size).
typedef char CRaceObj_check_input[((unsigned)&((CB3Game *)0)->input == 0x706C) ? 1 : -1];
typedef char CRaceObj_check_slot1[((unsigned)&((CB3Game *)0)->slot1Active == 0x28974) ? 1 : -1];
typedef char CRaceObj_check_trackList[((unsigned)&((CB3Game *)0)->trackList == 0x2BE60) ? 1 : -1];
typedef char CRaceObj_check_singleRaceLogic[((unsigned)&((CB3Game *)0)->singleRaceLogic == 0x2D9A0) ? 1 : -1];
typedef char CRaceObj_check_singleChallenge[((unsigned)&((CB3Game *)0)->singleChallenge == 0x2E068) ? 1 : -1];
typedef char CRaceObj_check_b2CE62[((unsigned)&((CB3Game *)0)->pollWhileLoading == 0x2CE62) ? 1 : -1];
typedef char CRaceObj_check_setup2P[((unsigned)&((CB3Game *)0)->crashSetup2P == 0x2D5F8) ? 1 : -1];
typedef char CRaceObj_check_series[((unsigned)&((CB3Game *)0)->series == 0x2E070) ? 1 : -1];
typedef char CRaceObj_check_headBank[((unsigned)&((CB3Game *)0)->headBank == 0x2E190) ? 1 : -1];
typedef char CRaceObj_check_current[((unsigned)&((CB3Game *)0)->current == 0x2E1D0) ? 1 : -1];
typedef char CRaceObj_check_frameDt[((unsigned)&((CB3Game *)0)->frameDt == 0x2e210) ? 1 : -1];
typedef char CRaceObj_check_state[((unsigned)&((CB3Game *)0)->state == 0x2e214) ? 1 : -1];

extern struct CAppState g_app;  // 0x004A4B90
#define g_gameRunning IN_OBJECT(g_app, 0, bool *)  // 0x004A4B90 (first byte of another global)
extern CB3Game g_game;                 // 0x004A71A0

#endif
