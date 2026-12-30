// CB3Game: the game itself, one global object g_game at 0x004A71A0 (over 0x2E220 bytes). It is constructed by
// 0x00015790 at start-up and owns the input, the frame clock, the start-up loading, the race set-ups, the 16
// game-mode objects and the stage that runs (`current`, a CStageBase of app/stagebase.h): the front end or a race.
// src/game/gameobj.cpp has its functions. For the members named by offsets (b2E188 ..) no reader was found.
#ifndef GAME_B3GAME_H
#define GAME_B3GAME_H

#include "core/inobject.h"
#include "core/defs.h"                 // CgsID
#include "assets/idlist.h"              // CIdList (trackList)
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "cg1/raceclock.h"              // CRaceClock (clock)
#include "game/input.h"
#include "gamemodes/challenge.h"
#include "track/crashtournament.h"

// One race of a series: the start of a CChallengeStage (assets/progressiondata.h), the track and the event on it.
struct CEventInfo
{
    char             pad[8];            // the track's id
    unsigned __int64 id;                // 0x08 the event's
};

// +0x2E070: the task that runs a series of events, track/series.h's CB3ChampionshipChallenge (vtable 0x3A962C). This is a view
// of its data only, so that CB3Game does not need the class; comparisons with CStageBase::owner cast its address.
struct CSeriesView
{
    char        pad[8];                 // vptr, m_type (CHALLENGETYPE_)
    struct CChallengeInfo *info;           // +0x08 (0x4D5218) CB3ChampionshipChallenge::m_info
    CEventInfo *event;                  // +0x0C (0x4D521C) CB3ChampionshipChallenge::m_firstStage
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
    GAMELOAD_DISC         = 1,          // the pads, the disc's file device and the sound are set up (InitPadsFilesAndSound); waits for nothing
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

// CB3Game::bootState: the steps of InitPadsFilesAndSound (app/discerror.cpp) after LOADSTEP_BEGIN, where the pads are set up.
enum EBootStep
{
    BOOTSTEP_FILES = 2,                 // the disc's file device, RenderWare's files and the sound
    BOOTSTEP_DONE  = 3
};

struct CB3Game
{
    CB3Game() {}                      // must stay: it places g_game among the start-up objects; the real constructor 0x15790 is ConstructGame
    char        pad0[0x7000];           // its first 0x3000 bytes take Data/EALogin.ico (LoadStep, GAMELOAD_LOGIN_ICON)
    char        options[0x2C];          // 0x7000 CGameOptions (input/options.h), to 0x7040; padRumble is its rumble[4] and what follows
    bool        padRumble[0x14];        // 0x702C (0x004AE1CC) per-pad vibration switch (front end); CB3MyBurnoutProfileState reads [0x13]
    // The clock of the program: it also runs in the menus and in a pause, unlike g_raceClock. g_timeStep and g_timeNow (g_audioTime)
    // are its m_tickTime and m_time.
    CRaceClock  clock;                  // 0x7040 (0x004AE1E0)
    CInput      input;                  // 0x706C (0x004AE20C)
    class CFileDevice *fileDevice;      // 0x7BFC (0x004AED9C) g_fileDevice (core/loadqueue.h)
    char        pad7C00[0x7C3C - 0x7C00];
    // Parts of which only the place is declared, because their headers need others that clash here: cast the member's address.
    char        loadQueue[0x794];       // 0x7C3C CLoadQueue (core/loadqueue.h), g_loadQueue
    char        pad83D0[0x10];
    char        valueDB[0x28930 - 0x83E0];  // 0x83E0 CValueDB (core/valuedb.h) with the file Data/vdb.xml behind it
    // The two local players: twice gameobj.h's CViewSlot (Init 0x15A60, LoadStep 0x15F10, Update 0x165F0).
    CPad       *slot0Entry;             // 0x28930 the controller of the player, in input.pads
    short       slot0Name[10];          // 0x28934
    int         slot0Player;            // 0x28948 the player's number, an index into input.padOfPlayer
    float       slot0LastInputTime;              // 0x2894C g_audioTime
    bool        slot0Active;            // 0x28950
    char        pad28951[3];
    CPad       *slot1Entry;             // 0x28954
    short       slot1Name[10];          // 0x28958
    int         slot1Player;             // 0x2896C
    float       slot1LastInputTime;              // 0x28970
    bool        slot1Active;            // 0x28974
    char        pad28975[0x28980 - 0x28975];
    char        playerFlows[2][0xC50];  // 0x28980 CB3PlayerCameraManager (race/playerflow.h) and its states, g_playerFlows
    char        saveDevice[0x2AE38 - 0x2A220];  // 0x2A220 CSaveDevice (cg1/savedevice.h), g_saveDevice; its end is not known
    // The start-up load buffers and flags (LoadStep 0x15F10).
    int         randomA;                // 0x2AE38 the two words of a CRandom, g_feRandom (Init sets 0x02B9D6F8FD462907)
    int         randomB;                // 0x2AE3C
    struct CTexDict *globalTxdBuf;      // 0x2AE40 the loaded Data/Global.txd (g_hudTextures)
    bool        globalTxdLoaded;        // 0x2AE44
    char        pad2AE45[3];
    struct CB3ProgressionDataStruct *prgData;   // 0x2AE48 the relocated Data/PrgData.bin (g_progressionData)
    bool        textBankLoaded;         // 0x2AE4C
    bool        headBankLoaded;         // 0x2AE4D
    bool        prgDataLoaded;          // 0x2AE4E
    bool        icoLoaded;              // 0x2AE4F Data/EALogin.ico
    char        pad2AE50[0x10];
    CIdList     vehicleList;            // 0x2AE60 (0x004D2000) pveh/vlist.bin, g_vehicleList; 0x1000 bytes are read
    char        pad2B668[0x1000 - sizeof(CIdList)];
    // The list of tracks. It must be a member here (0x5FB20).
    CIdList     trackList;              // 0x2BE60 (0x004D3000) Tracks/tlist.bin
    char        pad2C668[0x2CE60 - 0x2BE60 - sizeof(CIdList)];
    bool        vehicleListLoaded;      // 0x2CE60
    bool        trackListLoaded;        // 0x2CE61
    bool        pollWhileLoading;                 // 0x2CE62
    char        pad2CE63[5];
    // The program's stages, then the rules of the game modes, then the challenges. Only their place is declared: other files
    // reach them by IN_OBJECT macros. For the stages these are g_frontEnd (app/feloader.h), g_carViewer, g_onePlayerStage, g_splitScreenStage
    // (splitScreenStage) and g_onlineSetup (game/eventrequest.h).
    char        frontEnd[0x2D0F0 - 0x2CE68];            // 0x2CE68 CB3FrontEnd
    char        carViewer[0x2D430 - 0x2D0F0];           // 0x2D0F0 CCarViewer (g_carViewer)
    char        onePlayerStage[0x2D5F8 - 0x2D430];        // 0x2D430 CB3OnePlayerStage: any race of one player
    char        splitScreenStage[0x2D7C8 - 0x2D5F8];        // 0x2D5F8 (0x004D4798) CB3TwoPlayerSplitScreenStage: any race of two players
    char        onlineStage[0x2D9A0 - 0x2D7C8];         // 0x2D7C8 CB3OnlineStage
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
    struct CTextBank *textBank;         // 0x2e18c g_textBank's file (Data/Global??.bin)
    struct CTextBank *headBank;         // 0x2e190 Data/Head??.bin
    char        pad2E194[4];
    // 0x2e198 the frame timer, a CFrameTimer (cg1/frametimer.h), to 0x2e1d0.
    char        frameTimer[0x30];
    int         timerBonusFrames;       // 0x2e1c8 its m_bonusFrames: 1 when a network player's clock is more than 4 steps ahead, to catch up
    char        frameTimerEnd[4];       // 0x2e1cc its m_paused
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
    int         timerMode;              // 0x2e1f0 (0x004D5390) the frame timer's m_mode that the stage wants, TIMERMODE_ (g_frameTimerMode)
    int         timerModeOverride;      // 0x2e1f4 (0x004D5394) is used in its place unless it is TIMERMODE_NO_OVERRIDE (always is)
    int         bootState;              // 0x2e1f8 (0x004D5398) step of InitPadsFilesAndSound (app/discerror.cpp): LOADSTEP_, BOOTSTEP_
    // Memory for three files (g_memoryManager's blocks); while a file is not relocated yet only these point at it.
    struct CTextBank *textBankBuf;      // 0x2e1fc (0x004D539C) Data/Global??.bin
    struct CTextBank *headBankBuf;      // 0x2e200 (0x004D53A0) Data/Head??.bin
    struct CB3ProgressionDataStruct *prgDataBuf;    // 0x2e204 (0x004D53A4) Data/PrgData.bin
    bool        b2E208;                 // 0x2e208
    bool        b2E209;                 // 0x2e209
    bool        b2E20A;                 // 0x2e20a
    char        pad2E20B;
    int         frameSteps;             // 0x2e20c (0x004D53AC) frames this step
    float       frameDt;                // 0x2e210 (0x004D53B0) g_raceFrameTime
    // What the program is doing, GAMESTATE_ (game/gamemodes.h). `mode` is this frame's state, `state` the one asked for the next
    // frame (Update copies it). What ends the program is `quit`; main and ShutDownGame then store 2 and 3, which nothing reads.
    int         state;                  // 0x2e214
    int         mode;                   // 0x2e218
    bool        worldRunning;                   // 0x2e21c false: the world and its clock stand still while the cameras go on, as when a crash is frozen
    // Requests to change that, carried out by Update in the next frame: from the cameras in src/race (a crash, a signature takedown, a
    // recorded camera path) and for the aftermath of a crash event (gamemodes/crashmode.cpp).
    bool        stopWorldRequest;                 // 0x2e21d (0x004D53BD)
    bool        runWorldRequest;                 // 0x2e21e (0x004D53BE)

    int  IsHeld();
    void LeaveFor(CStageBase *t);
    bool IsCrashMode();             // 0x00017310 (this=EAX, ret AL)
    bool IsInSeries();
    bool IsSplitScreen();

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
typedef char CRaceObj_check_fileDevice[((unsigned)&((CB3Game *)0)->fileDevice == 0x7BFC) ? 1 : -1];
typedef char CRaceObj_check_valueDB[((unsigned)&((CB3Game *)0)->valueDB == 0x83E0) ? 1 : -1];
typedef char CRaceObj_check_playerFlows[((unsigned)&((CB3Game *)0)->playerFlows == 0x28980) ? 1 : -1];
typedef char CRaceObj_check_frameTimer[((unsigned)&((CB3Game *)0)->frameTimer == 0x2E198) ? 1 : -1];
typedef char CRaceObj_check_slot1[((unsigned)&((CB3Game *)0)->slot1Active == 0x28974) ? 1 : -1];
typedef char CRaceObj_check_trackList[((unsigned)&((CB3Game *)0)->trackList == 0x2BE60) ? 1 : -1];
typedef char CRaceObj_check_singleRaceLogic[((unsigned)&((CB3Game *)0)->singleRaceLogic == 0x2D9A0) ? 1 : -1];
typedef char CRaceObj_check_singleChallenge[((unsigned)&((CB3Game *)0)->singleChallenge == 0x2E068) ? 1 : -1];
typedef char CRaceObj_check_b2CE62[((unsigned)&((CB3Game *)0)->pollWhileLoading == 0x2CE62) ? 1 : -1];
typedef char CRaceObj_check_setup2P[((unsigned)&((CB3Game *)0)->splitScreenStage == 0x2D5F8) ? 1 : -1];
typedef char CRaceObj_check_series[((unsigned)&((CB3Game *)0)->series == 0x2E070) ? 1 : -1];
typedef char CRaceObj_check_headBank[((unsigned)&((CB3Game *)0)->headBank == 0x2E190) ? 1 : -1];
typedef char CRaceObj_check_current[((unsigned)&((CB3Game *)0)->current == 0x2E1D0) ? 1 : -1];
typedef char CRaceObj_check_frameDt[((unsigned)&((CB3Game *)0)->frameDt == 0x2e210) ? 1 : -1];
typedef char CRaceObj_check_state[((unsigned)&((CB3Game *)0)->state == 0x2e214) ? 1 : -1];

extern struct CAppState g_app;  // 0x004A4B90
#define g_gameRunning IN_OBJECT(g_app, 0, bool *)  // 0x004A4B90 (first byte of another global)
extern CB3Game g_game;                 // 0x004A71A0

#endif
