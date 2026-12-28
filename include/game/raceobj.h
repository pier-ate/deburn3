// CB3Game: the game itself, one global object g_game at 0x004A71A0 (over 0x2E220 bytes). It is constructed by
// 0x00015790 at start-up and owns the input, the frame clock, the start-up loading, the race set-ups, the 16
// game-mode objects and the active task (`current`): the front end or a race.
// src/game/gameobj.cpp has its functions; the names of this file and of "ConstructGame" are from a time when it was taken for the race.
// Many member names are still offsets or guesses.
#ifndef GAME_RACEOBJ_H
#define GAME_RACEOBJ_H

#include "core/inobject.h"
#include "core/defs.h"                 // CgsID
#include "assets/idlist.h"              // CIdList (trackList)
#include "game/eventrequest.h"          // CRaceSetup (crashSetup2P)
#include "app/feloader.h"
#include "game/input.h"
#include "gamemodes/task.h"
#include "track/crashtournament.h"

class CB3StageLogic;                        // the rules of a game mode (include/gamemodes/gamemode.h)

// What CB3Game::current points at: the active task, a race or the front end (0x004D4798 g_special is
// one, and the front-end loader g_frontEnd is stored there too). Its `mode` (+0x1B8) holds the rules of the
// game mode being played; +0x1BC is the owning task. The same class as CStageBase (app/stagebase.h), seen from outside.
class CLink
{
public:
    virtual void Reset();
    virtual void Start();
    virtual void Update();
    virtual void Render();
    virtual void Stop();
    virtual void IsFinished();
    virtual int  GetLapCount();         // slot 6 (+0x18)

    // +0x70: the vehicle's CgsID (passed to FindCrashEventIndex by 0x73AE0). Not a CgsID member: an
    // __int64 would make the class 8-aligned and pad the vptr to 8 bytes, moving every field.
    CgsID      VehicleId() const { return *(const CgsID *)(pad004 + 0x70 - 4); }

    // +0x08: the track, the cars and the files of the race (track/series.h). Not a member for the same reason.
    __forceinline struct CLinkSetup *Setup() { return (struct CLinkSetup *)(pad004 + 8 - 4); }

    char       pad004[0x1B8 - 4];
    CB3StageLogic *mode;                    // +0x1B8
    CTask     *owner;                   // +0x1BC (e.g. CB3Game::series), or 0
};

// The event being played in a series; only its id is known.
struct CEventInfo
{
    char             pad[8];
    unsigned __int64 id;                // 0x08
};

// +0x2E070: the task that runs a series of events, track/series.h's CB3ChampionshipChallenge (vtable 0x3A962C). This is a view
// of its data only, so that CB3Game does not need the class; comparisons with CLink::owner cast its address.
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

struct CB3Game
{
    CB3Game() {}                        // must stay: it places g_game among the start-up objects; the real constructor 0x15790 is ConstructGame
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
    // The list of tracks. It and crashSetup2P must be members here (0x5FB20).
    CIdList     trackList;              // 0x2BE60 (0x004D3000) Tracks/tlist.bin
    char        pad2CA68[0x2CE60 - 0x2BE60 - sizeof(CIdList)];
    bool        vehicleListLoaded;      // 0x2CE60
    bool        trackListLoaded;        // 0x2CE61
    bool        pollWhileLoading;                 // 0x2CE62
    char        pad2CE63[5];
    // The program's tasks, then the rules of the game modes, then the challenges. Only their place is declared: other files
    // reach them by IN_OBJECT macros (g_frontEnd, g_tracker, g_onlineSetup, g_singleRaceLogic ...). g_special (CLink,
    // 0x004D4798) is crashSetup2P's address.
    char        frontEnd[0x2D0F0 - 0x2CE68];            // 0x2CE68 CB3FrontEnd
    char        carViewer[0x2D430 - 0x2D0F0];           // 0x2D0F0 CCarViewer (g_tracker, g_carViewerStage)
    char        crashSetup1P[0x2D5F8 - 0x2D430];        // 0x2D430 the race of one player
    CRaceSetup  crashSetup2P;           // 0x2D5F8 (0x004D4798) two-player team-crash set-up
    char        pad2D7B8[0x2D7C8 - 0x2D5F8 - sizeof(CRaceSetup)];
    char        onlineSetup[0x2D9A0 - 0x2D7C8];         // 0x2D7C8 CB3OnlineStage
    char        singleRaceLogic[0x2D9EC - 0x2D9A0];     // 0x2D9A0
    char        burningLapLogic[0x2DA38 - 0x2D9EC];     // 0x2D9EC
    char        lapEliminatorLogic[0x2DA88 - 0x2DA38];  // 0x2DA38
    char        roadRageLogic[0x2DAFC - 0x2DA88];       // 0x2DA88
    char        singleCrashLogic[0x2DB54 - 0x2DAFC];    // 0x2DAFC
    char        teamCrashLogic[0x2DBAC - 0x2DB54];      // 0x2DB54 crash with two players at once
    char        modeNoGoalsB[0x2DC04 - 0x2DBAC];        // 0x2DBAC g_modeNoGoalsB
    char        crashRules2P[0x2DC5C - 0x2DC04];        // 0x2DC04 crash with two controllers in turn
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
    CLink      *current;                // 0x2e1d0 (0x004D5370)
    CB3FrontEnd  *nextTask;                  // 0x2e1d4 (pending task; set to &g_frontEnd)
    bool        quit;                   // 0x2e1d8 (0x004D5378; main() ends when it is set)
    char        pad5[0x2e1dc - 0x2e1d9];
    int         pausedBy;          // 0x2e1dc (0x004D537C; -1 = none)
    int         pauseRequest;                // 0x2e1e0 (0x004D5380; cleared by CModeSlots::Update 0x27700 after 300 s idle)
    int         resumeRequest;               // 0x2e1e4 (0x004D5384)
    // Start-up loading and the screen saver. Must be members: accesses through a cast compile differently (0x16D00).
    int         loadStep;               // 0x2e1e8 (0x004D5388) LoadStep 0x15F10 state
    bool        loading;                // 0x2e1ec (0x004D538C) entity load in progress
    bool        saverRequest;           // 0x2e1ed (0x004D538D) screen-saver request
    bool        saverOn;                // 0x2e1ee (0x004D538E) screen-saver state mirrored to render state 0x7F
    char        pad2E1EF;
    int         stepSaver;              // 0x2e1f0 (0x004D5390) frame step while the saver is on
    int         stepNormal;             // 0x2e1f4 (0x004D5394)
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
    // What the program is doing. `mode` is this frame's state, `state` the one asked for the next frame (Update copies it):
    //   1  start-up is done, make `nextTask` the stage     2, 3  leaving the program (main)
    //   4  load the world of the stage (PrepareWorld)      5     the stage runs
    //   6  leave the stage for `nextTask`                  7     start the stage (BeginTask), then 4
    //   8  start the same stage with another track: 9 (BeginTask), then 4
    //   10 as 8 for an online replay with another track or other racers: 11 (BeginTask), then 12
    //   12 the race is over: the stage sets up its replay (slot 5, IsFinished), then 4
    int         state;                  // 0x2e214
    int         mode;                   // 0x2e218
    bool        worldRunning;                   // 0x2e21c
    bool        stopWorldRequest;                 // 0x2e21d (0x004D53BD; set by the flow camera 0x1659A0, cleared by 0x15F10)
    bool        runWorldRequest;                 // 0x2e21e (0x004D53BE; set by flow handlers)

    int  IsHeld();
    void LeaveFor(CB3FrontEnd *t);
    bool IsCrashMode();             // 0x00017310 (this=EAX, ret AL)
    bool IsInSeries();
    bool IsTeamCrashTwoPlayer();

    // src/game/gameobj.cpp.
    void Init();                        // 0x00015A60 (this on the stack, ret 4)
    bool StartTask();                   // 0x00016E00 (this=EDI): sound service, current->Start(), frame step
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
#define g_special IN_OBJECT(g_game, 0x2d5f8, CLink *)  // 0x004D4798
extern CB3Game g_game;                 // 0x004A71A0

#endif
