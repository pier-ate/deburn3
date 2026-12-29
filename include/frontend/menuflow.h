// The menu flow: which menu follows which. CB3MenuFlowFSM (g_menuFlow, 0x00567170, built by 0x00064230) is a state machine
// with one state per step of the menus. The table of the states is in src/frontend/flow/menuflow.cpp, their ids are in
// frontend/menustates.h.
//
// One step, from one state to the next:
//   1. g_menuFlow.SetState(id, arg) sends LEAVE to the current state and ENTER to the new one, at once.
//   2. On ENTER the state opens its screen, one of g_screenMgr (frontend/screenmgr.h). The screen makes itself the current one
//      (g_frontEndShared.m_screen) and opens the widgets that it consists of (g_widgetMgr, frontend/widgetmgr.h).
//   3. CFrontEndShared::Update (frontend/fefade.cpp) fades the screen in and updates it and its widgets. The screen reads the buttons.
//      When the player has decided, it writes g_frontEndShared.m_result and starts the fade-out (PHASE_FORWARD, PHASE_BACK).
//   4. When that is over, CFrontEndShared::Update releases the screen and its widgets and sends NOTIFY with the result to the state,
//      which calls SetState for the next one.
//
// The parameters of OnMessage (cg1/statemachine.h): msg = STATEMSG_..; a = the machine's context, which no state uses.
//   STATEMSG_INIT    once for every state, when the program starts
//   STATEMSG_ENTER   b = the state that was left (a CState *), c = the argument of SetState
//   STATEMSG_LEAVE   b = the state that follows, c = the argument of SetState
//   STATEMSG_NOTIFY  b = the screen's result (CFrontEndShared::RESULT_.., frontend/fefade.h), c = the pad that confirmed (0 from
//                    RESULT_BACK on). Some results come while the screen stays up: a changed option, the on-screen keyboard, a lost
//                    online game, and the events of the save system (SAVEEVENT_.., gamemodes/savestate.h)
//   STATEMSG_UPDATE  in every step of the simulation and once more for each picture, also while something loads
//
// The usual ways (-> goes to, <-> and back):
//   the start    Loading -> LogoVideos -> TitleSequence <-> TitleScreen -> MainMenu; without a profile from there to
//                BootMemoryCard -> ProfileLoad or ProfileCreateNew -> MainMenu
//   an event     MainMenu -> CrashNav, OnePlayerModeSelect or TwoPlayerModeSelect (-> PartyCrashSetup) -> CarSelect ->
//                PreEventVideos (not with several players) -> CEventRequest::Start (game/eventrecords.cpp) enters Loading
//   in it        Loading -> Game (a crash event: -> CrashIntro -> Loading -> Game) -> ChallengeInfo -> Game <-> Pause
//   after it     Game -> EventFinished -> Loading -> Replay <-> PostEvent -> Loading -> AutoSave -> AwardPresentation (not with
//                several players) -> the menu that the event was chosen in. A crash event has no Replay, and a race goes to
//                PostEvent at once when the world for its replay is already there
//   online       MainMenu -> OpenConnection -> LoginToLobby -> OnlineMenu -> OpenLobby -> GameCreate or JoinGame -> Lobby ->
//                Loading -> .. -> OnlineEndOfRace -> Loading -> AutoSave -> LoginToLobby
// Three of these steps are not taken by the state itself. CFrontEndShared::Update enters Loading when something loads and no screen is
// up. Loading is left by CB3MenuFlowFSM::EnterFromGame when the world of an event is there, or by CB3FrontEnd::Prepare when the
// menus are: for the state in g_initialMenuState, which whoever sends the player back to the menus has set. And the game modes
// (src/gamemodes/) enter ChallengeInfo, CrashIntro, EventFinished and OnlineEndOfRace.
//
// A state is a file of its own in src/frontend/flow/, not named after its class:
//
//   the start      BootMemoryCard savesearch, LogoVideos logovideos, TitleSequence titlesequence, TitleScreen title,
//                  LanguageSelect language, MainMenu mainmenu
//   the choice     OnePlayerModeSelect singleevent, TwoPlayerModeSelect twoplayer, PartyCrashSetup partycrash,
//   of an event    CrashNav worldmap (the World Tour), CarSelect carselect, PreEventVideos preeventvideos
//   the event      Loading loading, ChallengeInfo raceintro, CrashIntro crasheventtitle, Event pausewait, Pause pause,
//                  Game inevent, InGameCheat cheatmenu, EventFinished resulttitle, Replay replay
//   after it       PostEvent postevent, AwardPresentation awards, AutoSave autosave, OnlineEndOfRace afterrace
//   the driver     MyBurnout drivermenu; Progress progress, Stats stats, Rewards rewards, Extras films,
//   details        NFSConfirm yesno, Records records, Training training, Videos trainingvideo,
//   (MyBurnout..)  Development debugunlock
//   the profile    Profile profilemenu; ProfileLoad loadprofile, ProfileSave saveprofile, ProfileRename renameprofile,
//                  ProfileCreateNew newprofile, AutoSave autosaveoff
//   the options    Settings optionsmenu, SettingsDetail options, SettingsEATrax soundtrack
//   online         OpenConnection connect, LoginToLobby signin, CreateAccount newaccount, Menu onlinemenu, Optimatch
//                  findgame, OpenLobby lobbyroom, GameCreate creategame, JoinGame joingame, Lobby gamelobby, Buddies
//                  friends, News newsandterms, Rankings rankings, ServerDisconnect connectionfailed
//
// Five states are in the table, but no code enters them: LanguageSelect, Event, InGameCheat, NFSConfirm, ProfileRename.
#ifndef FRONTEND_MENUFLOW_H
#define FRONTEND_MENUFLOW_H

#include <stddef.h>
#include "cg1/statemachine.h"
#include "frontend/menustates.h"

// The loading screen is up. This state picks no next state itself: whoever has finished loading moves the machine on.
class CB3LoadingState : public CState       // +0x18, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// An event is being played. When a player pauses it offline, CB3PauseState takes over. Online the event cannot stop: the mode
// opens the pause menu over it, and this state handles the menu's results itself, also those of the option screens.
class CB3GameState : public CState       // +0x30, size <= 0x60
{
public:
    void OnMessage(int msg, int a, int b, int c);
    virtual void OnOptionsResult(int msg, int a, int b, int c);   // 0x67670 (vtable slot 1: the options dialog's result)

    enum { MODE_PAUSE_MENU, MODE_OPTIONS };     // m_mode: the pause menu or one of its option screens is up

    char m_oldOptions[0x40];            // +0x18 the options before the change (an SGameOptions)
    int  m_mode;                        // +0x58
    int  m_pad5C;
};

// The pause menu of an event: go on, start again, leave for the menus, or open one of the option screens.
class CB3PauseState : public CState       // +0x90, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The debug menu titled "CHEATS"; "accept" and "back" both lead to the pause menu.
class CB3InGameCheatState : public CState       // +0xa8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The main menu. Leaving it sets g_gameMode and gives the players their names from the profile. While no profile is in use
// it goes to CB3BootMemoryCardState instead of opening the menu.
class CB3MainMenuState : public CState       // +0xc0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    float m_shownTime;                  // +0x18 clock time the menu was shown
    int   m_pad1C;
};

class CB3OnePlayerModeSelectState : public CState       // +0xe0, size <= 0x20: a single event for one player
{
public:
    void OnMessage(int msg, int a, int b, int c);
    void OpenKindMenu();                   // 0x69FF0 (this EAX): back to step 0, the menu of the four kinds of event
    void OpenEventMenu();                      // 0x6A100 (this EAX): goes on to step 1, the choice of the event

    enum { STEP_KIND, STEP_EVENT };     // m_step: the menu of the kinds of event, then the screen for choosing the event
    enum { ENTRY_RACE, ENTRY_TIME_ATTACK, ENTRY_ROAD_RAGE, ENTRY_CRASH, KIND_ENTRIES };     // the menu

    char m_step;                        // +0x18
    char m_data19[0x7];
};

// Several players on one console: the kind of game (race, road rage, team crush, double impact, party crash), then the event.
// The names of the players are a side step that a button of the menu opens. Party crash goes on in CB3PartyCrashSetupState.
class CB3TwoPlayerModeSelectState : public CState       // +0x100, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { STEP_NAMES, STEP_KIND, STEP_EVENT };     // m_step: the players' names, the kind of game, the event
    // The menu of the kinds of game.
    enum { ENTRY_RACE, ENTRY_ROAD_RAGE, ENTRY_TEAM_CRUSH, ENTRY_DOUBLE_IMPACT, ENTRY_PARTY_CRASH, KIND_ENTRIES };

    char m_step;                        // +0x18
    char m_data19[0x7];
};

// The choice of the cars for an event, one slot of g_eventRequest after the other. It also picks the rivals' cars at random
// and starts the event.
class CB3CarSelectState : public CState       // +0x120, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
    // 0x66AC0 (`this` unused and dropped; ret 0xC): shows the car chosen for the current slot.
    void ShowCar(CgsID car, int colour);
};

// DRIVER DETAILS, the menu that leads to the progress, rewards, records, profile, settings, training and extras screens. It can
// be opened from the main menu and from the World Tour.
class CB3MyBurnoutState : public CState       // +0x138, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    // The argument of SetState: where the player comes from. m_mode keeps it, unless it is FROM_OWN_SCREEN (back from one of the
    // menu's own screens), and "back" leads there. Only FROM_WORLD_TOUR is tested.
    enum { FROM_OWN_SCREEN = 0, FROM_WORLD_TOUR = 1, FROM_MAIN_MENU = 2 };
    // The entries of the menu.
    enum { ENTRY_PROGRESS, ENTRY_REWARDS, ENTRY_RECORDS, ENTRY_PROFILE, ENTRY_SETTINGS, ENTRY_TRAINING, ENTRY_EXTRAS };

    int m_mode;                         // +0x18
    int m_pad1C;
};

// The set-up of a party crash: the options, then one crash junction for each round, unless they are drawn at random.
class CB3PartyCrashSetupState : public CState       // +0x158, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
    unsigned char m_index;              // +0x18 the round whose crash junction is being picked
    bool          m_picking;            // +0x19 false: the page of the options, true: picking the rounds' junctions
private:
    char m_data[0x6];
};
typedef char CheckSize_CB3PartyCrashSetupState[sizeof(CB3PartyCrashSetupState) == 0x20 ? 1 : -1];

class CB3StageLogic;                    // gamemodes/stagelogic.h
class CB3PostEventPage;                    // frontend/screenmgr.h

// The time after an online event (src/frontend/flow/afterrace.cpp): opens the result screens and hands them the results of
// the players.
class CB3OnlineEndOfRaceState : public CState       // +0x178, size 0x30
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x6A7C0

    void UpdateFirstPage();         // 0x6A8F0 (this=EDI)
    void Tick();                        // 0x6ADE0 (this=EAX)
    void OpenReplay();                 // 0x6ADB0 (this=ESI)
    unsigned __int64 ButtonsAllAtOnce(CB3StageLogic *mode);  // 0x6B240 (this=EAX, mode=ESI; returns EDX:EAX)
    unsigned __int64 ButtonsTakingTurns(CB3StageLogic *mode);  // 0x6B2D0 (this=EAX, mode=ESI; returns EDX:EAX)
    void AddRaceTimesToSecondResultsPage(CB3PostEventPage *screen, bool turnBased); // 0x6A130 (this on the stack, ret 0xC)
    void OpenFirstPage();                      // 0x6AAC0 (this=EDI)
    void OpenSecondPage();                      // 0x6AC10 (this=EDI)
    void OnSecondPageResult(int result);          // 0x6AF90 (result=EAX, this=ECX)
    void UpdateSecondPage();                  // 0x6A970 (this=EBX)
    void OnFirstPageResult(int result);    // 0x6AE80 (result=EAX, this=ECX)
    void AddRaceTimes(class CResultBoardBase *screen, bool turnBased);  // 0x6A480 (this on the stack, ret 0xC)

    enum                                // m_mode
    {
        MODE_FIRST_PAGE,                // the title of the result, or the player's own figures
        MODE_SECOND_PAGE,               // everybody's results
        MODE_REPLAY_FROM_FIRST,         // the replay; the page it was opened from follows it
        MODE_REPLAY_FROM_SECOND
    };

    int   m_mode;                       // +0x18
    float m_timer;                      // +0x1C seconds since the state was entered, over both pages and the replay
    unsigned char m_sent[8];            // +0x20 per-player "sent" flags
    bool  m_28;                         // +0x28 no reader found
};
typedef char CheckSize_CB3OnlineEndOfRaceState[sizeof(CB3OnlineEndOfRaceState) == 0x30 ? 1 : -1];

// The World Tour: opens the map and turns the event picked there into the event request.
class CB3CrashNavState : public CState       // +0x1a8, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    int m_page;                         // +0x18 the map screen's page when My Burnout was opened from it
    int m_profileResets;                // +0x1C compared with g_profileResets
};

class CB3ChallengeInfoState : public CState       // +0x1c8, size <= 0x18: the title at the start of an event
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The name of a crash event before it starts. When its screen is left, the game mode starts to load the track.
class CB3CrashIntroState : public CState       // +0x1e0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// Waits until a player pauses the game, then opens the pause menu (CB3PauseState). CB3GameState does the same and more; no
// code is known that enters this state.
class CB3EventState : public CState       // +0x1f8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The title of the result right after an event (CB3EventFinishedPage). A crash event has none and goes on to loading.
class CB3EventFinishedState : public CState       // +0x210, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The replay after an event. The results (CB3PostEventState) follow it, and "back" on their first page returns to it.
class CB3ReplayState : public CState       // +0x228, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The pages with the results of an event, in an order that depends on the kind of event. Asks before the event is left or
// started again.
class CB3PostEventState : public CState       // +0x240, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    // The pages of the results, as m_sequence lists them.
    enum { PAGE_STATISTICS, PAGE_RESULTS, PAGE_TOTALS, PAGE_END };

    const unsigned char *m_sequence;          // +0x18 the pages of the current sequence (ends with PAGE_END)
    bool m_asking;                          // +0x1C the question whether to leave or start again is open
    char m_data1D[0x8 - 5];
};

// What an event won, one after the other: films, cars, points, trophies. There are three orders: A after an event
// whose results count takedowns, B after another race, C after a crash event. An event that does not count for the
// profile shows nothing.
class CB3AwardPresentationState : public CState       // +0x260, size <= 0x30
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { ORDER_TAKEDOWNS, ORDER_RACE, ORDER_CRASH };      // m_mode: A, B or C

    // What each step shows. STEP._CARS_..: the new cars that are earned that way (ECarUnlock, profile/calculateddata.h).
    // A step with nothing to show is passed over.
    enum                                // m_stepA
    {
        STEPA_VIDEOS,                   // films that were unlocked
        STEPA_SERIES,                   // the film of a new race series
        STEPA_CARS_RACE_OPEN,
        STEPA_CARS_ALL_GOLD,
        STEPA_CARS_ALL_RACES_GOLD,
        STEPA_CARS_SERIES_GOLD,
        STEPA_CARS_RACE_GOLD,
        STEPA_CARS_GOLD_RACES,
        STEPA_POSTCARDS,                // special events won with gold
        STEPA_CARS_ALL_SPECIAL,
        STEPA_POINTS,                   // BURNOUT POINTS
        STEPA_CARS_POINTS,
        STEPA_TAKEDOWNS,                // TAKEDOWN BREAKDOWN
        STEPA_CARS_TAKEDOWNS,
        STEPA_SIGNATURES,               // signature takedowns
        STEPA_CARS_ALL_SIGNATURES,
        STEPA_TARGETS,                  // the takedown targets, and the film of a trophy
        STEPA_CARS_ALL_TARGETS,
        STEPA_SPECIAL_EVENTS,           // new special events
        STEPA_REGION                    // the film of another region that has a new event
    };
    enum                                // m_stepB
    {
        STEPB_VIDEOS, STEPB_CARS_ALL_GOLD, STEPB_CARS_ALL_RACES_GOLD, STEPB_CARS_SERIES_GOLD, STEPB_CARS_RACE_GOLD,
        STEPB_CARS_GOLD_RACES, STEPB_POSTCARDS, STEPB_CARS_ALL_SPECIAL, STEPB_POINTS, STEPB_CARS_POINTS,
        STEPB_SPECIAL_EVENTS, STEPB_REGION
    };
    enum                                // m_stepC
    {
        STEPC_VIDEOS, STEPC_CARS_ALL_GOLD, STEPC_CARS_ALL_CRASH_GOLD,
        STEPC_CRASH_TOTAL,              // CRASH $
        STEPC_CARS_CRASH_DAMAGE,
        STEPC_HEADLINES,                // crash headlines
        STEPC_CARS_ALL_HEADLINES,
        STEPC_REGION = 8
    };

    int  m_mode;                        // +0x18 which order runs
    int  m_stepA;                       // +0x1C
    int  m_stepB;                       // +0x20
    int  m_stepC;                       // +0x24
    int  m_item;                        // +0x28 the entry of the step's list that is shown; -1 = none yet
    char m_groupShown;                  // +0x2C
    bool m_toMainMenu;                  // +0x2D
    bool m_done;                        // +0x2E the screens finished
    char m_pad2F;
};

class CB3MyBurnoutExtrasState : public CState       // +0x290, size <= 0x20: the menu of films
{
public:
    void OnMessage(int msg, int a, int b, int c);

    char m_filmRunning;                 // +0x18 a film is running; 0 again when the menu is reopened after it
    char m_data19[0x7];
};

// Asks whether to go on although unsaved progress will be lost. Yes ends the program, no goes back to the menu of films. By
// its name probably meant for starting a Need for Speed demo from there; no code is known that enters this state.
class CB3NFSConfirmState : public CState       // +0x2b0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The player's own records: first what the records are of (CB3RecordsSelectPage), then the lists (CB3MyBurnoutRecordsPage).
class CB3MyBurnoutRecordsState : public CState       // +0x2c8, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { MODE_CHOICE, MODE_RECORDS }; // m_mode: choosing, or the lists of a choice are up

    int m_mode;                         // +0x18
    int m_pad1C;
};

// The PROGRESS screen, a part of the driver details. Its entry "stats" leads to CB3MyBurnoutStatsState.
class CB3MyBurnoutProgressState : public CState       // +0x2e8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The scrolling list of the driver's figures (takedowns, distances, medals ..); "back" returns to PROGRESS.
class CB3MyBurnoutStatsState : public CState       // +0x300, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3MyBurnoutRewardsState : public CState       // +0x318, size <= 0x20: the REWARDS menu
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { PHASE_MENU, PHASE_SUB_SCREEN, PHASE_MOVIE };     // m_phase
    // The entries of the menu.
    enum { ENTRY_TROPHIES, ENTRY_GARAGE, ENTRY_SIGNATURES, ENTRY_SPECIAL_EVENTS, ENTRY_HEADLINES };

    int m_phase;                        // +0x18
    int m_pad1C;
private:
    void ResultMenu(int result);        // 0x69340 (result=EAX, this on the stack, ret 4)
    void ResultSub(int result);         // 0x693F0 (result=EAX, this=ESI)
    void ResultMovie(int result);       // 0x69440 (result=EAX, this=ECX)
};

// The menu of what to do with the profile: load, save, autosave on or off, make a new one. Each has a state of its own.
class CB3MyBurnoutProfileState : public CState       // +0x338, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3MyBurnoutProfileLoadState : public CState       // +0x350, size <= 0x18: loads a saved profile
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3MyBurnoutProfileSaveState : public CState       // +0x368, size <= 0x18: saves the profile under a name
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// Typing another name for the profile on the on-screen keyboard; "back" returns to the profile menu.
class CB3MyBurnoutProfileRenameState : public CState       // +0x380, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3MyBurnoutProfileCreateNewState : public CState       // +0x398, size <= 0x18: makes a new profile
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3MyBurnoutDevelopmentState : public CState       // +0x3b0, size <= 0x18: the debug unlock menu
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// SETTINGS, the menu of the option screens. Gameplay, audio and controllers open in CB3MyBurnoutSettingsDetailState, the
// songs in CB3MyBurnoutSettingsEATraxState.
class CB3MyBurnoutSettingsState : public CState       // +0x3c8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The soundtrack screen: which songs play where. Only opened from SETTINGS, not from the pause menu.
class CB3MyBurnoutSettingsEATraxState : public CState       // +0x3e0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class CB3MyBurnoutSettingsDetailState : public CState       // +0x400, size <= 0x60: the options screens
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { SCREEN_GAMEPLAY = 0, SCREEN_AUDIO = 1, SCREEN_CONTROLLERS = 3 };     // SetState's argument: which one to open

    char m_oldOptions[0x40];            // +0x18 the options before the change (an SGameOptions)
    bool m_fromPause;                  // +0x58 opened from the pause menu, not from My Burnout
    char pad59[7];
};

// Asks whether to switch autosave off. While it is off, the profile menu goes to CB3MyBurnoutProfileSaveState instead, which
// switches it on.
class CB3MyBurnoutAutoSaveState : public CState       // +0x460, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// The TRAINING menu: race or crash training. It picks the film in the player's language; CB3MyBurnoutVideosState plays it.
class CB3MyBurnoutTrainingState : public CState       // +0x478, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// Plays the training film named by g_flowFilm, then returns to the state that entered it.
class CB3MyBurnoutVideosState : public CState       // +0x490, size <= 0x28
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    int              m_pad18;
    unsigned __int64 m_returnId;        // +0x20: id of the state that entered this one
};

class CB3PreEventVideosState : public CState       // +0x4b8, size <= 0x20: the training film before the first event of a kind
{
public:
    void OnMessage(int msg, int a, int b, int c);

    bool m_showing;                     // +0x18 the film is running
    bool m_racesHintSeen;               // +0x19 the film before a race ("RACE TRAINING") was shown
    bool m_crashHintSeen;               // +0x1A the film before a crash event ("CRASH TRAINING") was shown
    char m_data1B[0x5];
};

// Saves the profile after an event, or offers to, if anything in it changed. Then it picks what follows: the awards, the
// online sign-in or the menu for several players.
class CB3AutoSaveState : public CState       // +0x4d8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

// Looks for saved games at the start of the game and goes on to loading a profile or making a new one.
class CB3BootMemoryCardState : public CState       // +0x4f0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3LogoVideosState : public CState       // +0x508, size <= 0x20: the logo films at the start
{
public:
    void OnMessage(int msg, int a, int b, int c);

    int  m_pad18;
    bool m_makersLogoNext;                  // +0x1C the second film is still to come
    char m_data1D[0x3];
};

// The title screen. A button leads to the main menu; without one the title film (CB3TitleSequenceState) plays again.
class CB3TitleScreenState : public CState       // +0x528, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    float m_shownTime;                  // +0x18 clock time the title was shown
    int   m_pad1C;
};

// The choice of the language. Goes on to the main menu, also after ten seconds without input.
class CB3LanguageSelectState : public CState       // +0x548, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    float m_shownTime;                  // +0x18 clock time the language screen was shown
    int   m_pad1C;
};

// Plays the title film, which a button skips; the title screen follows.
class CB3TitleSequenceState : public CState       // +0x568, size <= 0x28
{
public:
    void OnMessage(int msg, int a, int b, int c);

    CgsID m_from;                       // +0x18 id of the state that entered this one
    int   m_pad20, m_pad24;
};

// The lobby of an online game the player made or joined: the players, their cars, the options and the start of the race.
class CB3OnlineLobbyState : public CState       // +0x590, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    // m_openScreen.
    enum
    {
        SCREEN_CAR,                     // the car choice
        SCREEN_LOBBY,
        SCREEN_GAME_OPTIONS,
        SCREEN_MESSAGE,                 // why the game is gone
        SCREEN_PLAYER,                  // a report on a player, or a player's statistics
        SCREEN_PLAYER_5                 // the same; nobody sets it
    };

    // The results of the lobby page and of the screens opened from it (src/frontend/flow/gamelobby.cpp).
    void ApplyOptionsResult(int result);       // 0x6DD70 (this EDX, result EAX)
    void PlayerScreenResult(int result);    // 0x6E060 (result EAX, this on the stack, ret 4)
    void PlayerScreenResult2(int result);   // also 0x6E060: does the same as PlayerScreenResult, but must stay a function of its own (OnMessage 0x6D4C0)
    void ShowLobbyCar();                // 0x6DE50 (this on the stack, ret 4): shows the lobby car pick for the game's class
    void ApplyCarResult(int result);    // 0x6D9C0 (this ESI, result EAX)
    void HandleResult(int result);      // 0x6DAC0 (this EAX, result ECX): acts on a lobby screen result code (0..0x2C)

    char m_openScreen;                  // +0x18
    char m_pad19[7];
};

class CB3OnlineMenuState : public CState       // +0x5b0, size <= 0x20: online sub-screens
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { MODE_MENU, MODE_LOBBIES, MODE_PLAYERS, MODE_REPORT, MODE_STATISTICS };       // m_mode: the screen that is up
    // The entries of the menu.
    enum { ENTRY_QUICK_MATCH, ENTRY_OPTIMATCH, ENTRY_LOBBIES, ENTRY_RANKINGS, ENTRY_NEWS, ENTRY_PLAYERS };

    int m_mode;                         // +0x18
    int m_pad1C;
};

// Making an online game: its name and password, then its options, then the wait until the server has made it.
class CB3OnlineGameCreateState : public CState       // +0x5d0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { MODE_SETTINGS, MODE_OPTIONS, MODE_WAITING };     // m_mode: the screen that is up

    int m_mode;                         // +0x18
    int m_pad1C;
};

// The list of online games to join, also those with a password.
class CB3OnlineJoinGameState : public CState       // +0x5f0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { MODE_LIST = 0 };             // nothing sets another one
    int m_mode;                         // +0x18 the screen that is up
    int m_pad1C;
};

class CB3OnlineOpenConnectionState : public CState       // +0x610, size <= 0x20: connecting to the online lobby
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { MODE_LINK_ERROR = 2 };       // the message about what is wrong with the link; nothing sets 1 and 3
    int m_mode;                        // +0x18 the screen that is up
    int m_pad1C;
};

class CB3OnlineLoginToLobbyState : public CState       // +0x630, size <= 0x90: the Xbox Live sign-in
{
public:
    void OnMessage(int msg, int a, int b, int c);

    char m_name[0x32];                  // +0x18 the account's name (the gamertag), shown on the terms screen
    char m_password[0x32];              // +0x4A
    int  m_lobbyId;                     // +0x7C (0x56781C) the lobby entered last, set by the screens that choose one; SUB_LOBBIES goes back to it
    bool m_gamertagCopied;                          // +0x80 (0x567820) the gamertag was copied
    bool m_uploadResults;                          // +0x81 (0x567821)
    bool m_returnToLobby;                          // +0x82 (0x567822)
    char m_pad83;
    enum { FAILURE_NONE = 0 };          // m_failure: no message is shown
    int  m_failure;                     // +0x84 the lobby's error code (CNetSession::ErrorTextId) that chooses the message; nothing sets it
    enum                                // m_sub: the screen that is up
    {
        SUB_CONNECTING,
        SUB_SIGN_IN,
        SUB_TERMS,                      // the terms, then the login
        SUB_LOGIN_FAILED,               // a message
        SUB_UPLOADING,                  // results of the last game are sent to the lobby
        SUB_LOBBIES,                    // the screen of the lobbies, on its way to m_lobbyId
        SUB_LINK_ERROR,                 // a question
        SUB_LOBBY_ERROR                 // a message
    };
    int  m_sub;                         // +0x88
    int  m_pad8C;
};
typedef char CheckLayout_CB3OnlineLoginToLobbyState[offsetof(CB3OnlineLoginToLobbyState, m_returnToLobby) == 0x82 &&
                                                    sizeof(CB3OnlineLoginToLobbyState) == 0x90 ? 1 : -1];

// The NEWS screen of the online menu: EA's news and terms, downloaded when they are chosen.
class CB3OnlineNewsState : public CState       // +0x6c0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class CB3OnlineRankingsState : public CState       // +0x6d8, size <= 0x20: the online rankings (leaderboards)
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum                                // m_mode: the screen that is up
    {
        MODE_MENU,
        MODE_CHOICE,                    // the choice of a track or a crash event
        MODE_TRACK_MENU,                // which table of the track
        MODE_CRASH_MENU,                // which table of the crash event
        MODE_TABLE,                     // a table from the menu
        MODE_TRACK_TABLE,
        MODE_CRASH_TABLE,
        MODE_ERROR,                     // a message
        MODE_STATISTICS                 // a player's
    };
    // The entries of the menu, and of the menus for a track and for a crash event.
    enum { ENTRY_TOP_DRIVERS, ENTRY_CRASH_MASTERS, ENTRY_TAKEDOWNS, ENTRY_ONCOMING, ENTRY_DRIFT, ENTRY_BY_EVENT };
    enum { ENTRY_TRACK_TAKEDOWNS, ENTRY_LAP_TIME };
    enum { ENTRY_CRASH, ENTRY_TEAM_CRUSH };

    char m_mode;                        // +0x18
    char m_returnMode;                        // +0x19 the table to return to from the statistics
    char m_data1A[0x6];
};

class CB3OnlineBuddiesState : public CState       // +0x6f8, size <= 0x110: messages to online friends
{
public:
    void OnMessage(int msg, int a, int b, int c);

    CgsID         m_prev;               // +0x18 id of the state that was left (restored on the "back" result)
    int           m_arg;                // +0x20 SetState's arg of the entry
    enum { SUB_FRIENDS, SUB_MESSAGE, SUB_JOINING, SUB_LOBBIES, SUB_STATISTICS, SUB_REPORT };    // m_sub: the screen that is up
    unsigned char m_sub;                // +0x24
    unsigned char m_returnSub;          // +0x25 sub-state to return to
    char          m_name[0x10];         // +0x26 the selected buddy's name
    char          m_text[0xC8];         // +0x36 the message text
    char          m_date[0x12];         // +0xFE the message date
};

// The player's wishes for an online game: the values of the three rows of CB3OnlineOptimatchOptionsPage.
struct SLobbyFilter
{
    int   language;                     // +0x00 one of the 11 values of the third row
    short rankLimit;                    // +0x04 value of the second row, RANKLIMIT_ (online/onlinescreens.h): how far the rank may differ
    short gameMode;                     // +0x06 value of the first row, 5 = any
};

class CB3OnlineOptimatchState : public CState       // +0x808, size <= 0x28: the filter for the list of online games
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { SCREEN_GAMES, SCREEN_FILTER };
    enum { SEARCH_QUICK_MATCH = 1 };    // any game at once, without the filter

    int          m_screen;              // +0x18 the screen that is up
    int          m_searchMode;          // +0x1C SetState's argument
    SLobbyFilter m_filter;              // +0x20 the filter screen edits it
};

class CB3OnlineCreateAccountState : public CState       // +0x830, size <= 0xf8: creating an EA online account
{
public:
    void OnMessage(int msg, int a, int b, int c);

    int  m_month;                       // +0x18 the date of birth; from here on also the forms' SEaAccount
    int  m_day;                         // +0x1C
    int  m_year;                        // +0x20
    char m_name[0x20];                  // +0x24 account name
    char m_password[0x20];              // +0x44
    char m_email[0x40];                 // +0x64
    char m_parentEmail[0x40];           // +0xA4
    char m_country[3];                  // +0xE4 e.g. "us"
    char m_language[3];                 // +0xE7 e.g. "en"
    char m_contactMe;                       // +0xEA
    char m_shareInfo;                       // +0xEB
    char m_male;                        // +0xEC
    char m_termsAccepted;               // +0xED
    char m_pad_ee[2];
    char m_created;                     // +0xF0 account was created
    char m_pad_f1[3];
    enum { SCREEN_FIRST_PAGE, SCREEN_SECOND_PAGE, SCREEN_OTHER_NAME, SCREEN_MESSAGE };     // m_screen: the screen that is up
    int  m_screen;                      // +0xF4
};

class CB3OnlineOpenLobbyState : public CState       // +0x928, size <= 0x20: the online lobby menu
{
public:
    void OnMessage(int msg, int a, int b, int c);

    enum { MODE_LOBBY, MODE_REPORT, MODE_STATISTICS };      // m_mode: the screen that is up

    int m_mode;                         // +0x18
    int m_pad1C;
};

class CB3ServerDisconnectState : public CState       // +0x948, size <= 0x20: what follows when the lobby fails
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

// The machine itself. It holds all its states; ms_states gives the place of each.
class CB3MenuFlowFSM : public CStateMachine
{
public:
    CB3MenuFlowFSM();

    void Init(int context, const CStateEntry *table, CStateClock *clock);
    virtual const CStateEntry *GetStates();     // slot 6, new in this class

    // 0x64490 (this in ESI): the step from the loading screen into an event or its replay, once the world is loaded.
    void EnterFromGame();

    static const CStateEntry ms_states[];       // 0x0038A8F0 (public: CB3Game's start-up passes it to Init, 0x15A60)

    // Public: a state's OnMessage compares the state it was entered from with these.
    CB3LoadingState  m_loading;
    CB3GameState  m_game;
    CB3PauseState  m_pause;
    CB3InGameCheatState  m_inGameCheat;
    CB3MainMenuState  m_mainMenu;
    CB3OnePlayerModeSelectState  m_onePlayerModeSelect;
    CB3TwoPlayerModeSelectState  m_twoPlayerModeSelect;
    CB3CarSelectState  m_carSelect;
    CB3MyBurnoutState  m_myBurnout;
    CB3PartyCrashSetupState  m_partyCrashSetup;
    CB3OnlineEndOfRaceState  m_onlineEndOfRace;
    CB3CrashNavState  m_crashNav;
    CB3ChallengeInfoState  m_challengeInfo;
    CB3CrashIntroState  m_crashIntro;
    CB3EventState  m_event;
    CB3EventFinishedState  m_eventFinished;
    CB3ReplayState  m_replay;
    CB3PostEventState  m_postEvent;
    CB3AwardPresentationState  m_awardPresentation;
    CB3MyBurnoutExtrasState  m_myBurnoutExtras;
    CB3NFSConfirmState  m_nfsConfirm;
    CB3MyBurnoutRecordsState  m_myBurnoutRecords;
    CB3MyBurnoutProgressState  m_myBurnoutProgress;
    CB3MyBurnoutStatsState  m_myBurnoutStats;
    CB3MyBurnoutRewardsState  m_myBurnoutRewards;
    CB3MyBurnoutProfileState  m_myBurnoutProfile;
    CB3MyBurnoutProfileLoadState  m_myBurnoutProfileLoad;
    CB3MyBurnoutProfileSaveState  m_myBurnoutProfileSave;
    CB3MyBurnoutProfileRenameState  m_myBurnoutProfileRename;
    CB3MyBurnoutProfileCreateNewState  m_myBurnoutProfileCreateNew;
    CB3MyBurnoutDevelopmentState  m_myBurnoutDevelopment;
    CB3MyBurnoutSettingsState  m_myBurnoutSettings;
    CB3MyBurnoutSettingsEATraxState  m_myBurnoutSettingsEATrax;
    CB3MyBurnoutSettingsDetailState  m_myBurnoutSettingsDetail;
    CB3MyBurnoutAutoSaveState  m_myBurnoutAutoSave;
    CB3MyBurnoutTrainingState  m_myBurnoutTraining;
    CB3MyBurnoutVideosState  m_myBurnoutVideos;
    CB3PreEventVideosState  m_preEventVideos;
    CB3AutoSaveState  m_autoSave;
    CB3BootMemoryCardState  m_bootMemoryCard;
    CB3LogoVideosState  m_logoVideos;
    CB3TitleScreenState  m_titleScreen;
    CB3LanguageSelectState  m_languageSelect;
    CB3TitleSequenceState  m_titleSequence;
    CB3OnlineLobbyState  m_onlineLobby;
    CB3OnlineMenuState  m_onlineMenu;
    CB3OnlineGameCreateState  m_onlineGameCreate;
    CB3OnlineJoinGameState  m_onlineJoinGame;
    CB3OnlineOpenConnectionState  m_onlineOpenConnection;
    CB3OnlineLoginToLobbyState  m_onlineLoginToLobby;
    CB3OnlineNewsState  m_onlineNews;
    CB3OnlineRankingsState  m_onlineRankings;
    CB3OnlineBuddiesState  m_onlineBuddies;
    CB3OnlineOptimatchState  m_onlineOptimatch;
    CB3OnlineCreateAccountState  m_onlineCreateAccount;
    CB3OnlineOpenLobbyState  m_onlineOpenLobby;
    CB3ServerDisconnectState  m_serverDisconnect;
public:
    int            m_menuFlowType;               // +0x968 cleared by CB3FrontEnd::Construct too; written, never read
};

typedef char CheckLayout_CMenuFlow_state630[offsetof(CB3MenuFlowFSM, m_onlineLoginToLobby) == 0x630 ? 1 : -1];
typedef char CheckLayout_CMenuFlow_968[offsetof(CB3MenuFlowFSM, m_serverDisconnect) == 0x948 && offsetof(CB3MenuFlowFSM, m_menuFlowType) == 0x968 ? 1 : -1];

extern CB3MenuFlowFSM g_menuFlow;            // 0x00567170

#endif
