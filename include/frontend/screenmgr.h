// The menu screens. g_screenMgr (0x00559390, built by 0x00063B80) holds one instance of every screen class. A screen
// puts widgets (frontend/widgetmgr.h) together when it is opened; the menu flow (frontend/menuflow.h) opens it and
// reads its result. The online screens have their classes in frontend/online/; here CScreenPlace keeps their places.
// The sizes come from the distances between the members, so a class may really be a little smaller.
#ifndef FRONTEND_SCREENMGR_H
#define FRONTEND_SCREENMGR_H

#include <stddef.h>                     // offsetof
#include "core/defs.h"                  // CgsID
#include "core/vec2.h"
#include "frontend/felist.h"
#include "frontend/menuoption.h"        // COption
#include "frontend/fegrid.h"            // CFeGrid
#include "audio/musicpreset.h"          // CMusicEntry, CMusicPreset

// The base of the screens. Update is the update of each frame, Release closes the screen.
class CScreen
{
public:
    virtual void Update() = 0;
    virtual void Release() = 0;

    // 0x6FC90: makes this screen the current one; `slideIn`: the bars slide in first (PHASE_START), then it fades in.
    // this arrives on the stack (ret 8).
    bool MakeCurrent(bool slideIn);
};

// The same two functions, for a few screens that are not derived from CScreen here.
class CScreenPlain
{
public:
    virtual void Update() = 0;
    virtual void Release() = 0;
};

struct SOnlineBoardRow;                 // frontend/online/crashboard.h

// The base of the online result boards. AddRow puts a player's result into the table, ReplaceRow the new result of a player who is in
// it already; the row is copied.
class CResultBoardBase
{
public:
    virtual void Update() = 0;
    virtual void Release() = 0;
    virtual void AddRow(const SOnlineBoardRow *newRow) = 0;
    virtual void ReplaceRow(const SOnlineBoardRow *newRow) = 0;
};

// What the four online result boards share (screens/boardbase.cpp and boardinput.cpp, where the functions are members of
// CB3OnlineCrashResultsPage): the place of the table, the button prompts and the state.
class CResultBoardPage : public CResultBoardBase
{
public:
    // The values of m_state.
    enum EState
    {
        STATE_BOARD,                    // 0 the board is up
        STATE_ASK_QUIT,                 // 1 "are you sure you want to quit?"
        STATE_ASK_LEAVE,                // 2 "not all racers have finished"
        STATE_COUNTDOWN,                // 3 "leaving in .. seconds"
        STATE_WAIT_OTHERS               // 4 "waiting for other players"
    };

    // +0x04: padding (CVec2 is 8-byte aligned)
    CVec2            m_anchor;          // +0x08 of the table
    CVec2            m_pivot;           // +0x10
    CVec2            m_size;            // +0x18
    bool             m_canGoBack;       // +0x20 m_buttons has one of the back buttons
    bool             m_canAccept;       // +0x21 .. of the accept buttons
    char             m_pad22[2];
    int              m_state;           // +0x24 EState
    float            m_shownTime;       // +0x28 the time since every player has finished; after 115 s the board leaves by itself
    float            m_countdown;       // +0x2C the seconds left in STATE_COUNTDOWN
    unsigned short  *m_countdownText;   // +0x30 128 characters
    // +0x34: padding
    unsigned __int64 m_buttons;         // +0x38 the prompts shown (CB3PromptsComponent::Prepare)
};
typedef char CheckLayout_CResultBoardPage[sizeof(CResultBoardPage) == 0x40 && offsetof(CResultBoardPage, m_anchor) == 8 &&
                                          offsetof(CResultBoardPage, m_state) == 0x24 && offsetof(CResultBoardPage, m_buttons) == 0x38 ? 1 : -1];

// The base of the entries of the debug menu (screens/cheatmenu.cpp).
class CCheatItem
{
public:
    virtual void Decrease() = 0;
    virtual void Increase() = 0;
    virtual void Activate() = 0;
    virtual void FormatText(int arg) = 0;       // writes the line; `arg` is the address of a UTF-16 buffer
};

// size <= 0x10
// An action entry: calls m_func(m_arg) when activated (slots 0/1 are the shared empty 0x20CD0).
class CB3CheatFunctionItem : public CCheatItem
{
public:
    void Decrease();
    void Increase();
    void Activate();                       // 0x773F0
    void FormatText(int arg);                // 0x77400

    const char *m_name;                 // +0x04
    void      (*m_func)(int arg);       // +0x08
    int         m_arg;                  // +0x0C
};

// size <= 0x18
// A time entry (seconds, FLT_MAX = none), shown as mm:ss:hh.
class CB3CheatTimeItem : public CCheatItem
{
public:
    void Decrease();                       // 0x77300
    void Increase();                       // 0x77320
    void Activate();
    void FormatText(int arg);                // 0x77340

    const char *m_name;                 // +0x04
    float       m_value;                // +0x08
    float       m_min;                  // +0x0C
    float       m_max;                  // +0x10
    float       m_step;                 // +0x14
};

// size <= 0xc
// A YES/NO entry.
class CB3CheatBoolItem : public CCheatItem
{
public:
    void Decrease();                       // 0x772A0
    void Increase();                       // 0x772B0
    void Activate();
    void FormatText(int arg);                // 0x772C0

    const char *m_name;                 // +0x04
    bool        m_value;                // +0x08
};

// size <= 0x18
// An integer entry.
class CB3CheatIntItem : public CCheatItem
{
public:
    void Decrease();                       // 0x77220
    void Increase();                       // 0x77240
    void Activate();
    void FormatText(int arg);                // 0x77260

    const char *m_name;                 // +0x04
    int         m_value;                // +0x08
    int         m_min;                  // +0x0C
    int         m_max;                  // +0x10
    int         m_step;                 // +0x14
};

// The debug / cheat menu (at most 0x154 bytes).
class CB3InGameCheatPage : public CScreen
{
public:
    void Update();                       // 0x76C90 (this in EBX)
    void Release();

    bool Activate();                    // 0x769F0 (this in EAX)
    void AddItem(CCheatItem *item); // 0x76E10 (this EAX, item EDX)
    void RefreshTexts();                // 0x76E30 (this EBX)
    void BuildList();                   // 0x76E80 (this EAX)
    void Apply();                       // 0x771D0 (this EAX)

    CB3CheatFunctionItem   m_forceCompletion;   // +0x4
    CB3CheatIntItem   m_finPosition;   // +0x14
    CB3CheatIntItem   m_finScore;   // +0x2c
    CB3CheatIntItem   m_finCash;   // +0x44
    CB3CheatIntItem   m_finTakedowns;   // +0x5c
    CB3CheatTimeItem   m_finTime;   // +0x74
    CB3CheatBoolItem   m_roadRageInvincible;   // +0x8c
    CB3CheatBoolItem   m_showPosition;   // +0x98
    CB3CheatBoolItem   m_ltMessages;   // +0xa4
    CB3CheatBoolItem   m_ltCrash;   // +0xb0
    CFeListPos      m_list;     // +0xbc
    CMenuItem       m_menu[9];  // +0xc0
    CCheatItem *m_shown[9]; // +0x108
    int             m_numShown; // +0x12c
    unsigned short *m_texts[9]; // +0x130
};

// size <= 0x8
// An error or another message with a title and button prompts, mostly for the online states of the menu flow.
class CB3ErrorPage : public CScreenPlain
{
public:
    void Update();
    void Release();
    // 0x75DB0 (screens/question.cpp): becomes the current screen, with a title, a message and one or two answers (`prompt`:
    // MSGBOX_, frontend/widgetmgr.h). this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8).
    bool Show(int titleId, int messageId, int prompt);
private:
    char m_data[0x4];
};

// size <= 0xc
// The screen during the replay after an event; it can show a line of text of the game mode.
class CB3ReplayPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Prepare(bool showText);     // 0x89DC0 (this on the stack, showText=AL, ret 4)

    const unsigned short *m_shownText;  // +0x04 the text shown last
    bool                  m_showText;   // +0x08 show the game mode's line of text
};
typedef char CheckSize_CB3ReplayPage[sizeof(CB3ReplayPage) == 0xC ? 1 : -1];

// The layout shared by the menu screens CB3GenericVSelectPage (g_screenMgr+0x214) and CB3MultiplayerModeSelectPage
// (+0x30D0): up to ten items; the flow states fill in the ids and counts, then call the screen's
// Activate. Reset (0x79FF0, this=EDX) is the shared out-of-line copy.
class CMenuScreen : public CScreen
{
public:
    void Reset();                       // 0x79FF0 (tracksetup.cpp)

    int        m_count;                 // +0x04
    int        m_cursor;                // +0x08
    int        m_titleId;               // +0x0C
    int        m_textIds[10];           // +0x10
    bool       m_alwaysDisabled[10];     // +0x38
    bool       m_multiOnly[10];         // +0x42: disabled with fewer than two pads
    bool       m_singlePad;             // +0x4C not more than one pad is connected
    union {
        CFeListPos m_list;              // +0x4E (the menu widget's cursor and count)
        struct { short m_cursorShort, m_countShort; };
    };
    CMenuItem  m_items[10];             // +0x54
};

// size <= 0xa4
// The flow states set m_cursor and call Activate (0x765E0, this in EAX).
class CB3GenericVSelectPage : public CMenuScreen
{
public:
    void Update();
    void Release();
    bool Activate();
};

// size <= 0x8
// Asks whether to go on although progress that is not saved will be lost, titled EXTRAS; YES ends the program, NO goes to the film
// menu (flow/yesno.cpp). No code is known that opens it.
class CB3NFSConfirmPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x7B730 (this on the stack, ret 4)
private:
    char m_data[0x4];
};

// size <= 0xa4
// SELECT MODE for several players on one console: race, road rage, team crush, double impact or party crash. It also shows
// the two sides' wins (CB3MultiplayerWinsComponent).
class CB3MultiplayerModeSelectPage : public CMenuScreen
{
public:
    void Update();                       // 0x7A1C0 (this=ECX; spans to 0x7A4A1)
    void Release();                       // 0x20CD0 (empty)
    bool Activate();                    // 0x7A030 (screens/twoplayermodeselect; this=EAX)
};

// What the screen after an event consists of; CB3PostEventPage adds the two virtual functions.
struct CPostEventView : public CScreen
{
    // The values of m_promptKind.
    enum EPromptKind
    {
        PROMPT_NONE,                    // 0 the results are up
        PROMPT_QUIT,                    // 1 "are you sure you want to quit?"
        PROMPT_LEAVE,                   // 2 "not all racers have finished"
        PROMPT_COUNTDOWN                // 3 "leaving in .. seconds"
    };

    CFeListPos            m_list;           // +0x04 the menu's cursor and count
    CMenuItem             m_items[4];       // +0x08
    const unsigned short *m_caption;        // +0x28 the title's text; 0 = none
    signed char           m_results[4];     // +0x2C the result (CFrontEndShared::m_result) of each menu item
    unsigned __int64      m_mask;           // +0x30 the prompts shown (CB3PromptsComponent::Prepare)
    int                   m_promptKind;     // +0x38 EPromptKind
    float                 m_finishedTime;   // +0x3C how long all players have been finished
    float                 m_countdown;      // +0x40 the seconds left in PROMPT_COUNTDOWN
    unsigned short       *m_countdownText;  // +0x44 128 characters
    bool                  m_loadingShown;   // +0x48 heading and help say "LOADING"; the screen takes no input
    bool                  m_canGoBack;      // +0x49 m_mask has one of the back buttons
    bool                  m_canAccept;      // +0x4A .. of the accept buttons
    bool                  m_lastPage;       // +0x4B the last of the pages after the event: only this one has the menu
    bool                  m_backToReplay; // +0x4C "back" leads to the replay, so the bars at the top and bottom slide out
    bool                  m_medalPending;   // +0x4D the medal of the whole Grand Prix is shown once the standings have come to rest

    void RefreshButtons();              // 0x87860 (this=EAX)
    // 0x87900 (this=EBX, slideIn=AL, list=ECX, id on the stack, ret 4): opens the screen. `list`: which page of how many (a
    // CFeListPos), `id`: the title's text, `slideIn`: the bars slide in first.
    void Init(bool slideIn, const unsigned short *list, int id);
    // 0x87600 (this=EDI, one stack argument, ret 4).
    void BuildMenu(bool underFigures);
    // The three kinds of page and the two questions, 0x87AD0 / 0x87B40 / 0x87BA0 / 0x87C30 / 0x87CB0 (this=EAX).
    bool OpenResults(const unsigned short *list, bool slideIn);    // list=ECX, slideIn on the stack, ret 4
    bool OpenStats(const unsigned short *list, bool a);    // the same; `a` = slideIn
    bool OpenTotals(bool a, const unsigned short *list);    // both on the stack, ret 8
    bool AskLeave();               // 0x87C30 asks PROMPT_LEAVE
    bool AskQuit();                // 0x87CB0 asks PROMPT_QUIT
    void PromptCountdown();             // 0x88380 (this=EAX): counts the prompt down; ends it when everyone finished
    void UpdateAutoLeave();                  // 0x887C0 (this=ESI): the countdown (115 s) ends the screen
    void UpdateInput(struct CPad *player);   // 0x87F40 (this=EDI, player on the stack, ret 4)
    void UpdateResults(struct CPad *player);   // 0x88490 (this=ESI, player on the stack, ret 4)
    bool PromptCountdownStart();                  // 0x87D30 (this=EAX)
};
typedef char CheckLayout_CMaskScreenView[sizeof(CPostEventView) == 0x50 && offsetof(CPostEventView, m_caption) == 0x28 &&
                                         offsetof(CPostEventView, m_mask) == 0x30 ? 1 : -1];

// size <= 0x50
// The screen after an event: results and statistics.
class CB3PostEventPage : public CPostEventView
{
public:
    void Update();
    void Release();
};

// size <= 0x10
// The autosave after an event (CB3AutoSaveState): saves the profile, or asks whether to, and tells how it went.
class CB3AutoSavePage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x6FCF0 (this=ESI)
    void Restart();                  // 0x709E0 (this=EAX)
    void OnSaveEvent(int key);           // 0x70400 (this=ESI, key=ECX: SAVEEVENT_, gamemodes/savestate.h)

    enum                                // m_state
    {
        STATE_ASK_SAVE         = 0,     // "Would you like to save your profile?"
        STATE_ASK_AUTOSAVE_OFF = 1,     // go on without autosave?
        STATE_SEARCH           = 2,     // looks at the save device, "Autosaving" is shown
        STATE_NOT_FOUND        = 3,     // the device has no saves, too little space or an error; no message
        STATE_SAVING           = 6,
        STATE_SAVED_HOLD       = 7,     // saved, but the "Autosaving" message still stands
        STATE_SAVED            = 8,
        STATE_FAILED           = 9,     // CONTINUE asks again, RETRY starts over
        STATE_WAIT_DEVICE      = 0x10   // until the save device is free, then STATE_NOT_FOUND
    };
    enum                                // EnterAutoSaveState's message
    {
        MESSAGE_AUTOSAVING      = 0,
        MESSAGE_AUTOSAVE_OFF    = 1,
        MESSAGE_HINTS_ONLY      = 2,    // only the button prompts
        MESSAGE_AUTOSAVING_HELP = 5,    // with the line of help too
        MESSAGE_ASK_SAVE        = 6,
        MESSAGE_SAVED           = 7,
        MESSAGE_FAILED          = 8
    };

    int   m_state;                      // +0x04
    float m_stateTime;                  // +0x08 seconds saving, STATE_SAVED_HOLD included; in the online menus also of the question and of "saved"
    unsigned short *m_text;             // +0x0C 0x100 characters
};
typedef char CheckSize_CB3AutoSavePage[sizeof(CB3AutoSavePage) == 0x10 ? 1 : -1];

// size <= 0x8
// The choice of what to do with the profile, in a message box. m_selection: 4 load, 6 save, 7 autosave, 8 a new profile.
class CB3MyBurnoutProfilePage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x7E960 (this on the stack, ret 4)

    int  m_selection;                   // +0x04 the selected item
};

// size <= 0xd0
// "UPDATE RANKINGS": sends the result of an online game to the server's ranking and waits for the answer
// (src/online/uploadresults.cpp).
class CB3OnlineUploadResultsPage : public CScreen
{
public:
    // The values of m_state.
    enum EState
    {
        STATE_LOBBY_BUSY,               // 0 the request that was under way before
        STATE_SUBMITTING,               // 1 the ranking has been sent
        STATE_ERROR                     // 2 a request failed: its message
    };

    void Update();
    void Release();
    void SubmitRanking();                  // 0xB4B10 (this=EAX; src/online/submitranking.cpp)
    __forceinline struct CB3FinishedScore &Result() { return *(struct CB3FinishedScore *)m_data; }  // +0x04 the player's score (score/scorestate.h)
    int &State() { return m_state; }
private:
    char m_data[0xc8];
    int  m_state;                          // +0xCC EState
};

// size <= 0xc
// The short screen between the end of an event and its results: the title of the result, with the medal (screens/resulttitle.cpp).
class CB3EventFinishedPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x76010 (this=ESI)
    void ShowResult();                  // 0x76110 (this=EAX): arms the timer and opens the widgets

    float m_leaveTime;                  // +0x04 when the screen leaves, negative = not set
    float m_commitTime;                 // +0x08 when the result is added to the profile, negative = not set
};
typedef char CheckSize_CB3EventFinishedPage[sizeof(CB3EventFinishedPage) == 0xC ? 1 : -1];

// size <= 0x4
// A screen that only waits for the first player's accept button. No code is known that opens it.
class CWaitForButtonPage : public CScreenPlain
{
public:
    void Update();
    void Release();
private:
};

// size <= 0x38
// The REWARDS menu of the profile: trophies, cars, headlines ..
class CB3MyBurnoutRewardsPage : public CScreen
{
public:
    void Update();
    void Release();

    enum { ENTRY_TROPHIES, ENTRY_GARAGE, ENTRY_SIGNATURES, ENTRY_SPECIAL_EVENTS, ENTRY_HEADLINES, NUM_ENTRIES };

    int         m_cursor;               // +0x04 the selected entry
    int         m_08;                   // +0x08 set to -1 when the screen opens, no reader found
    CFeListPos  m_list;                 // +0x0C
    CMenuItem   m_items[5];             // +0x10
};
typedef char CheckSize_CB3MyBurnoutRewardsPage[sizeof(CB3MyBurnoutRewardsPage) == 0x38 ? 1 : -1];

// size <= 0x40
// The results board of an online event with lap times.
class CB3RaceResultsPage : public CResultBoardPage
{
public:
    void Update();
    void Release();
    void AddRow(const SOnlineBoardRow *newRow);
    void ReplaceRow(const SOnlineBoardRow *newRow);
};

// size <= 0x730
// The driver details page: a scrolling list of 30 figures from the profile.
class CB3MyBurnoutRewardsStatsPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Show();                        // 0x818F0 (this in EAX): becomes the current screen
    bool BuildStatList();                  // 0x82010 (this ESI)

    enum                                // the lines of the list, in the order of g_statNameIds
    {
        STAT_GAME_COMPLETE      = 0,
        STAT_BURNOUT_POINTS     = 1,
        STAT_CRASH_DAMAGE       = 2,
        STAT_TAKEDOWNS_OFFLINE  = 3,
        STAT_TAKEDOWNS_ONLINE   = 4,
        STAT_SLAMS_OFFLINE      = 5,
        STAT_SLAMS_ONLINE       = 6,
        STAT_RACES_OFFLINE      = 7,
        STAT_RACES_ONLINE       = 8,
        STAT_CRASHES_OFFLINE    = 9,    // crash events
        STAT_CRASHES_ONLINE     = 10,
        STAT_EVENTS_UNLOCKED    = 11,
        STAT_EVENTS_COMPLETED   = 12,
        STAT_GOLD_MEDALS        = 13,
        STAT_SPECIAL_GOLD       = 14,
        STAT_MEDALS             = 15,
        STAT_MEDALS_USA         = 16,
        STAT_MEDALS_EUROPE      = 17,
        STAT_MEDALS_FAR_EAST    = 18,
        STAT_FAVORITE_VEHICLE   = 19,
        STAT_ONCOMING           = 20,   // the longest one: how far, on which track, in which car
        STAT_ONCOMING_TRACK     = 21,
        STAT_ONCOMING_CAR       = 22,
        STAT_DRIFT              = 23,
        STAT_DRIFT_TRACK        = 24,
        STAT_DRIFT_CAR          = 25,
        STAT_CAR_COUNT          = 26,
        STAT_SIGNATURES         = 27,
        STAT_HEADLINES          = 28,
        STAT_TARGETS            = 29,   // takedown targets
        NUM_STATS               = 30
    };
    enum { STATTEXT_NAME = 0, STATTEXT_FIGURE = 1 };    // FormatStatText's mode: what it writes about a line

    unsigned short m_valueTexts[5][30]; // +0x004 the texts of the five rows shown: the figure
    CFeStyledCell  m_valueCells[5];     // +0x130
    unsigned short m_nameTexts[5][44];  // +0x2C0 and what it counts
    CFeStyledCell  m_nameCells[5];      // +0x480
    void          *m_workText;          // +0x610 for texts that are too long; nothing sets it
    CFeGrid        m_grid;              // +0x618 the table that shows them
    CFeGridMetric  m_gridRows[5];       // +0x638
    CFeGridMetric  m_gridCols[2];       // +0x674
    CFeGridCell    m_gridCells[5][2];   // +0x68C name, figure
    struct CFeSpriteDef *m_bars[5];     // +0x704 the rows' backgrounds
    char           m_pad718[0x720 - 0x718];
    int            m_firstRow;          // +0x720 the first line shown
};
typedef char CheckLayout_CB3MyBurnoutRewardsStatsPage[sizeof(CB3MyBurnoutRewardsStatsPage) == 0x730 &&
                                                      offsetof(CB3MyBurnoutRewardsStatsPage, m_gridCells) == 0x68C &&
                                                      offsetof(CB3MyBurnoutRewardsStatsPage, m_firstRow) == 0x720 ? 1 : -1];
// 0x82290: refreshes the five visible names and figures of a CB3MyBurnoutRewardsStatsPage (screen on the
// stack, ret 4).
void __stdcall RefreshStatTexts(CB3MyBurnoutRewardsStatsPage *screen);

// size <= 0x4cc
// Picks one of the 100 crash junctions from a list: for a single crash event and the crash modes with several players.
class CB3CrashJunctionSelectPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Start(bool withRandomRow, int round, int idLow, int idHigh);   // 0x73CE0 (this ECX, withRandomRow AL, ret 0xC)
    int        m_picked;                    // +0x04 the picked entry
    bool       m_hasRandomRow;          // +0x08 the first row means "random"
    char       m_pad09;
    CFeListPos m_list;                  // +0x0A cursor and count
    char       m_pad0E[2];
    // A junction in the list.
    struct Item                         // 8 bytes, as CMenuItem
    {
        const unsigned short *text;     // +0x0
        bool locked;                    // +0x4 can't be picked
        char pad5[3];
    } m_items[101];                     // +0x10 (entry 0 is the "random" row, if there is one)
    const unsigned short *m_texts[101]; // +0x338 the same texts
};
typedef char CheckSize_CB3CrashJunctionSelectPage[sizeof(CB3CrashJunctionSelectPage) == 0x4cc ? 1 : -1];

// size <= 0x58
// EXTRAS, the menu of the films a profile has unlocked (screens/filmmenu.cpp).
class CB3MyBurnoutExtrasPage : public CScreen
{
public:
    void Update();
    void Release();

    // The menu: the film of each class of cars, of all race events and all crash events complete, and the credits.
    enum { ENTRY_COMPACT, ENTRY_MUSCLE, ENTRY_COUPE, ENTRY_SPORTS, ENTRY_SUPER, ENTRY_RACE_EVENTS, ENTRY_CRASH_EVENTS,
           ENTRY_CREDITS };

    int        m_pad04;
    int        m_result;                // +0x08 the picked entry
    CFeListPos m_list;                  // +0x0C
    CMenuItem  m_items[9];              // +0x10 eight are used
};

// size <= 0x9d0
// The soundtrack screen: which songs play where, or a custom soundtrack.
class CB3MyBurnoutSettingsEATraxPage : public CScreenPlain
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x83500 (this=EBX, no stack arguments; returns true)

    // The three rows shown: the song's number, its artist, title and album, and where it may play between two arrows.
    unsigned short m_rowNumber[3][3];   // +0x004
    CFeStyledCell  m_numberCells[3];    // +0x020
    unsigned short m_rowText[3][0x80];  // +0x110
    CFeTextCell    m_textCells[3];      // +0x410
    CFeTextBoxParams m_textParams;      // +0x4A0 how m_textCells are set
    CFeIconData    m_leftArrows[3];     // +0x4C0
    unsigned short m_rowChoice[3][0x20];    // +0x580
    CFeStyledCell  m_choiceCells[3];    // +0x640
    CFeIconData    m_rightArrows[3];    // +0x730
    void          *m_workText;          // +0x7F0 for texts that are too long; nothing sets it
    CFeGrid        m_grid;              // +0x7F8 the table that shows them
    CFeGridMetric  m_gridRows[3];       // +0x818
    CFeGridMetric  m_gridCols[5];       // +0x83C
    CFeGridCell    m_gridCells[3][5];   // +0x878
    struct CFeSprite *m_rowSprites[3];  // +0x92C the rows' backgrounds
    int  m_song;                        // +0x938 (cleared on entry; the song previewed)
    int  m_soundtrack;                  // +0x93C number of the soundtrack shown (CMusicPlayer::m_soundtrackIndex): 0 the game's songs, then the console's own
    int  m_940;                         // +0x940 written, never read
    char m_pad944[4];
    CMusicEntry  m_entry;               // +0x948 the selected song; its flags change with SetSongChoice
    CMusicPreset m_soundtrackCopy;      // +0x960
    class CMusicPlayer     *m_player;   // +0x9B8 0 while the screen is closed
    struct CSoundtrackInfo *m_preset;   // +0x9BC the soundtrack shown: the player's or m_soundtrackCopy
    int  m_playOrder;                   // +0x9C0 PLAYMODE_IN_ORDER or PLAYMODE_SHUFFLED (g_options.playAtRandom)
    char m_pad9C4[0x9D0 - 0x9C4];

    // The soundtrack helpers (0x849D0..0x84DD0). The song's flags choose one of four settings.
    bool SetSongChoice(int song, int choice);   // 0x84A00 (this=EBX, song=EDX, choice on the stack, ret 4)
};
typedef char CheckLayout_CB3MyBurnoutSettingsEATraxPage[sizeof(CB3MyBurnoutSettingsEATraxPage) == 0x9D0 &&
                                                        offsetof(CB3MyBurnoutSettingsEATraxPage, m_leftArrows) == 0x4C0 &&
                                                        offsetof(CB3MyBurnoutSettingsEATraxPage, m_gridCells) == 0x878 &&
                                                        offsetof(CB3MyBurnoutSettingsEATraxPage, m_rowSprites) == 0x92C ? 1 : -1];

// size <= 0x10
// A question with two answers ("Are you sure you want to quit?"). A yes leaves it with the result m_code, a no with 3.
class CB3ConfirmPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Show(int code, int textId);    // 0x72600 (this=EBX, two stack arguments, ret 8; returns true)

    int  m_code;                        // +0x04 the result the screen is left with
    int  m_textId;                      // +0x08
    bool m_loadingShown;                // +0x0C "LOADING" stands in the place of the question
};
typedef char CheckSize_CB3ConfirmPage[sizeof(CB3ConfirmPage) == 0x10 ? 1 : -1];

// size <= 0x850
// The driver details menu (screens/drivermenu.cpp). Beside it stand the profile's totals, what has been collected, or a
// picture, by the selected entry.
class CB3MyBurnoutPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x7BE00 (this on the stack, ret 4)
    void ShowPanel(int sel);           // 0x7CB90 (this on the stack, sel ESI, ret 4): the figures or the picture for entry `sel`
    void ShowStats(int sel);           // 0x7C210 (this ECX, sel EAX)

    enum { ENTRY_PROGRESS, ENTRY_REWARDS, ENTRY_RECORDS, ENTRY_PROFILE, ENTRY_SETTINGS, ENTRY_TRAINING, ENTRY_EXTRAS, NUM_ENTRIES };

    int  m_selection;                   // +0x04
    // The list of five figures beside the menu: name, icon and figure in each row.
    const unsigned short *m_statNames[5];   // +0x08
    unsigned short m_statTexts[5][16];  // +0x1C the figures
    CFeStyledCell  m_statCells[15];     // +0xC0 the cells with a text (row * 3 + column)
    void          *m_statWorkText;      // +0x570 for texts that are too long; nothing sets it
    CFeIconData    m_statIcons[5];      // +0x580
    CFeGrid        m_statGrid;          // +0x6C0 the table that shows them
    CFeGridMetric  m_statGridRows[5];   // +0x6E0
    CFeGridMetric  m_statGridCols[3];   // +0x71C
    CFeGridCell    m_statGridCells[15]; // +0x740 (row * 3 + column)
    struct CFeSpriteDef *m_statBars[5]; // +0x7F4 the rows' backgrounds
    int  m_808;                         // +0x808 (-1 after Activate) written, never read
    CFeListPos m_list;                  // +0x80C the entry list
    CMenuItem  m_items[7];              // +0x810 seven entries (8 bytes each)
    char m_pad848[8];
};
typedef char CheckLayout_CB3MyBurnoutPage[sizeof(CB3MyBurnoutPage) == 0x850 && offsetof(CB3MyBurnoutPage, m_statGrid) == 0x6C0 &&
                                          offsetof(CB3MyBurnoutPage, m_808) == 0x808 ? 1 : -1];

struct CPad;
class CB3PausePage;
void UpdatePauseMakeChoice(CB3PausePage *screen, CPad *player);   // 0x863F0 (player=EAX, screen=ECX; screen must stay first)
void BuildVoiceRow(CB3PausePage *screen);   // 0x86D90 (screen=EAX): the text of ONLINEROW_VOICE, which names the next mode
void ToggleOnlinePresence(CB3PausePage *screen);   // 0x86E70 (screen=EAX): appear offline or online again, and the row's text

// The pause menu. Its rows depend on the event; in an online game it has a fixed set, with the voice mode, the friends and
// "appear offline".
class CB3PausePage : public CScreen
{
public:
    void Update();                       // 0x86C60
    void Release();                       // 0x86D80
    bool Activate(bool online, bool slideIn); // 0x85F70 (this=EBX, two stack args, ret 8; returns true)
    void UpdateEndSessionPrompt(int player);                // 0x86B50 (this on the stack, ret 4): polls the prompt (Update's result handler)
    void UpdateRetirePrompt(int player);                          // 0x86800 (this on the stack, ret 4)
    void UpdateLeavePrompt(int player);                          // 0x86910 (this on the stack, ret 4)
    void UpdateStartAgainPrompt(int player);                          // 0x86A20 (this ESI)

    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
    enum                                // m_state: the question that is open, "Are you sure you want to ..."
    {
        STATE_ASK_QUIT          = 0,
        STATE_ASK_RETIRE        = 1,
        STATE_ASK_RESTART       = 2,    // the event
        STATE_ASK_RESTART_GP    = 3,    // the Grand Prix
        STATE_ASK_END_SESSION   = 4,
        STATE_MENU              = 6     // none; 5 is set by no code
    };
    enum                                // the rows of the menu in an online game
    {
        ONLINEROW_RESUME        = 0,
        ONLINEROW_RETIRE        = 1,
        ONLINEROW_AUDIO         = 2,
        ONLINEROW_CONTROLLERS   = 3,
        ONLINEROW_QUIT_TO_LOBBY = 4,
        ONLINEROW_VOICE         = 5,    // where the other players' voices come out
        ONLINEROW_PRESENCE      = 6     // appear online or offline
    };
    enum                                // m_action
    {
        ACTION_RESUME           = 0,
        ACTION_RESTART          = 1,
        ACTION_RESTART_GP       = 2,
        ACTION_AUDIO            = 3,
        ACTION_CONTROLLERS      = 4,
        ACTION_QUIT             = 5     // or end the session
    };
    int         m_state;                // +0x40
    int         m_action[7];            // +0x44 what each row of the menu outside an online game does
    bool        m_online;               // +0x60 this is the menu of an online game
    bool        m_canEndSession;        // +0x61 the last row ends the session (it asks question 4)
    bool        m_left;                 // +0x62 the player goes to a settings screen and comes back
    char        m_pad63;
    int         m_voiceMode;            // +0x64 what the voice row was last built for: the mode
    bool        m_headset;              // +0x68 .. and whether there was a headset
};
typedef char CheckSize_CB3PausePage[sizeof(CB3PausePage) == 0x6C ? 1 : -1];

// size <= 0x24
// A new profile: its name, "save your profile?", the choice of a save slot, and the messages of the save.
class CB3MyBurnoutProfileCreateNewPage : public CScreen
{
public:
    void Update();
    void Release();

    enum                                // m_state
    {
        STATE_SEARCH            = 0,    // looks at the save device before the slots are shown
        STATE_WARN_LOSS         = 1,    // progress that is not saved will be lost: go on?
        STATE_NO_DEVICE         = 2,
        STATE_NO_SPACE          = 3,
        STATE_CHOOSE_SLOT       = 5,
        STATE_SAVING            = 6,
        STATE_SAVED_HOLD        = 7,    // saved, but the "saving" message still stands
        STATE_SAVED             = 8,
        STATE_SAVE_FAILED       = 9,
        STATE_ASK_SAVE          = 0xA,  // "Would you like to save your profile?"
        STATE_ASK_AUTOSAVE_OFF  = 0xB,
        STATE_ASK_OVERWRITE     = 0xC,
        STATE_ASK_FORMAT        = 0xD,  // probably: YES formats the save device
        STATE_FORMATTING        = 0xE,
        STATE_FORMAT_FAILED     = 0xF,
        STATE_UNUSABLE          = 0x10,
        STATE_TYPE_NAME         = 0x11  // the keyboard
    };
    enum                                // FeProfileMenuSetup's mode: which message to show
    {
        MESSAGE_LOADING         = 0,
        MESSAGE_WARN_LOSS       = 1,
        MESSAGE_SAVING          = 3,
        MESSAGE_SAVED           = 4,
        MESSAGE_SAVE_FAILED     = 5,
        MESSAGE_ASK_SAVE        = 6,
        MESSAGE_AUTOSAVE_OFF    = 7,
        MESSAGE_ASK_OVERWRITE   = 8,
        MESSAGE_NO_SPACE        = 9,
        MESSAGE_DASHBOARD       = 10,   // going to the dashboard loses the game's progress
        MESSAGE_FORMAT_FAILED   = 12,   // only the button prompts
        MESSAGE_UNUSABLE        = 14,
        MESSAGE_PROFILE_NEEDED  = 15
    };

    int             m_state;            // +0x04
    int             m_slot;             // +0x08 the used slot (0-2) that STATE_ASK_OVERWRITE is about; -1 at the start
    unsigned short *m_text;             // +0x0C buffer for a message (0x100 characters)
    unsigned short *m_rows[3];          // +0x10 (0x12 characters each)
    int             m_oldAutosave;      // +0x1C g_options.autosave before the save
    float           m_messageTime;      // +0x20 seconds the "saving" message has been shown
};
typedef char CheckSize_ProfileCreateNewPage[sizeof(CB3MyBurnoutProfileCreateNewPage) == 0x24 ? 1 : -1];

typedef char CheckSize_CB3GenericVSelectPage[sizeof(CB3GenericVSelectPage) == 0xA4 ? 1 : -1];

// size <= 0x10
// Plays a film that an event has opened, one of the trophies' films from the rewards or a film of EXTRAS, with a title
// (g_screenMgr+0x37E4).
// The films at the start of the game and the training films are CB3PlayVideoPage's.
class CB3MoviePage : public CScreen
{
public:
    void Update();                       // 0x787C0
    void Release();                       // 0x20CD0 (empty)
    bool Play(int movie, int kind, bool canSkip);    // 0x782F0 (this, kind and canSkip on the stack, movie=EAX, ret 0xC)

    // Play's `kind`, the kind of movie: which list `movie` counts in. CB3AwardTextComponent::Setup has the same kinds, and a 7
    // for a car.
    enum
    {
        KIND_TAKEDOWN_TARGET = 1,       // the trophy of a group of takedown targets
        KIND_SIGNATURE       = 2,       // a signature takedown
        KIND_SPECIAL_EVENT   = 3,       // a special event is open
        KIND_POSTCARD        = 4,       // a special event was won with gold
        KIND_HEADLINE        = 5,       // a crash headline
        KIND_SERIES          = 6,       // a race series is open
        KIND_CAR             = 7,       // a new car: only the text has this kind, there is no movie for it
        KIND_UNLOCKED_FILM   = 8,
        KIND_REGION          = 9,       // a region of the World Tour has a new event
        KIND_REGION_CRASH    = 10,      // the same film, with the title BURNOUT CRASH TOUR; no caller is known
        KIND_CRASH_TOUR      = 11       // the USA's film with that title: a lap of the Crash Tour is completed
    };

    enum { PHASE_LOAD = 0, PHASE_SHOW = 1, PHASE_PLAY = 2, PHASE_ENDED = 3, PHASE_SKIPPED = 4 };
    int   m_phase;                    // +0x04
    float m_fadeTime;                   // +0x08 the second of the film from which the picture darkens, about its end; -1 = never (the credits)
    bool  m_streamReady;                // +0x0C the film's file is open
    bool  m_movieReady;                 // +0x0D the film's sound is open
    bool  m_skippable;                  // +0x0E a button may end the film
    bool  m_keepMusic;                  // +0x0F the credits: the music plays on, and their end ends the film too
};
typedef char CheckSize_CB3MoviePage[sizeof(CB3MoviePage) == 0x10 ? 1 : -1];

// size <= 0x40
// The results board of an online Road Rage, a group for each team (screens/groupboard.cpp).
class CB3RoadRageResultsPage : public CResultBoardPage
{
public:
    void Update();
    void Release();
    void AddRow(const SOnlineBoardRow *newRow);
    void ReplaceRow(const SOnlineBoardRow *newRow);
};

// size <= 0x1c
// The title screen: waits for a button and leaves by itself after 90 seconds without one.
class CB3TitleScreenPage : public CScreen
{
public:
    void Update();
    void Release();

    enum { STATE_PRESS_START = 0, STATE_INVITATION = 1 };       // m_state

    char  m_pad04[0x14 - 0x04];
    int   m_state;                      // +0x14 1: the prompt about a pending Xbox Live invitation is up
    float m_startTime;                  // +0x18 g_audioTime when the screen opened
};
typedef char CheckSize_CB3TitleScreenPage[sizeof(CB3TitleScreenPage) == 0x1C ? 1 : -1];

// The layout shared by the two event set-up screens (CB3SingleEventGameOptionsPage, CB3MultiplayerGameOptionsPage): the
// player picks a region, a track and the number of opponents, or a crash event. "Random" is the first entry of the
// region, track and event lists.
class CEventOptionsScreen : public CScreen
{
public:
    // Which value a row of the menu changes.
    enum ERow { ROW_REGION, ROW_TRACK, ROW_CRASH_EVENT, ROW_OPPONENTS };

    // The values of m_state. No code sets STATE_SCROLL.
    enum EState { STATE_MENU, STATE_SCROLL };

    // The result, read by the flow state that opened the screen.
    CgsID          m_trackId;           // +0x08
    CgsID          m_crashEventId;      // +0x10 0 = not a crash event
    int            m_numOpponents;      // +0x18

    int            m_pad1C;
    int            m_mode;             // +0x20 the kind of event: decides the rows of the menu
    CFeListPos     m_cursor;            // +0x24 the selected row and the number of rows
    COption        m_options[8];        // +0x28 the rows
    unsigned short m_minOpponents;      // +0xC8 the bounds of the opponents' row (a COptionRange)
    unsigned short m_maxOpponents;      // +0xCA
    int            m_regions[4];        // +0xCC ERegion; [0] = REGION_NONE, "random"
    int            m_regionTexts[4];    // +0xDC
    int            m_numRegions;        // +0xEC
    CgsID          m_tracks[20];        // +0xF0 those of the chosen region
    int            m_trackTexts[20];    // +0x190
    int            m_numTracks;         // +0x1E0
    CgsID          m_crashEvents[102];  // +0x1E8
    int            m_crashEventTexts[102];  // +0x518
    int            m_numCrashEvents;    // +0x6B0
    int            m_region;            // +0x6B4 the chosen entry of each list
    int            m_track;             // +0x6B8
    int            m_crashEvent;        // +0x6BC
    int            m_opponents;         // +0x6C0
    int            m_state;             // +0x6C4 EState
};
typedef char CheckLayout_CEventOptionsScreen[sizeof(CEventOptionsScreen) == 0x6C8 &&
                                             offsetof(CEventOptionsScreen, m_crashEvents) == 0x1E8 &&
                                             offsetof(CEventOptionsScreen, m_region) == 0x6B4 ? 1 : -1];

// size <= 0x6c8
// SELECT OPTIONS for a single event of one player. m_mode: 0 race, 1 time attack, 2 road rage, 3 crash (but the menu flow
// opens CB3CrashJunctionSelectPage for those).
class CB3SingleEventGameOptionsPage : public CEventOptionsScreen
{
public:
    void Update();
    void Release();
    bool Start(int mode);               // 0x8C920 (this ESI, mode EAX; returns true)
    void UpdateMenu();                  // 0x8CDF0 (this=EDI)
    void UpdateScroll();                  // 0x8D020 (this on the stack, ret 4)
    // The menus, `selected` = the row to start on (always 0).
    void ShowCrashMenu(unsigned short selected);     // 0x8D590 (this=EDI, selected on the stack, ret 4): one row (crash)
    void ShowBurningLapMenu(unsigned short selected);  // 0x8D490 (this=EDI, selected on the stack, ret 4): two rows (mode 1)
    void ShowRoadRageMenu(unsigned short selected);    // the same code for mode 2 (road rage), at 0x8D490
    void ShowRaceMenu(unsigned short selected);    // 0x8D330 (this=EDI, selected on the stack, ret 4): three rows (race)
};

// size <= 0x2c
// PROGRESS: race, crash and total on the screen itself, stats as a screen of its own.
class CB3MyBurnoutProgressPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Show();                        // 0x80290 (this on the stack, ret 4)
    void RefreshPrompts();                  // 0x806D0 (this on the stack, ret 4): opens the prompts again for the cursor's item
    enum { ENTRY_RACE, ENTRY_CRASH, ENTRY_TOTAL, ENTRY_STATS, NUM_ENTRIES };

    int        m_selection;             // +0x04, cleared by state CB3MyBurnoutProgressState's init
    CFeListPos m_list;                  // +0x08
    CMenuItem  m_items[4];              // +0x0C
};

// size <= 0x4
// One of the award screens after an event: BURNOUT POINTS, TAKEDOWN BREAKDOWN or CRASH $, counted up row by row by
// CB3PostEventComponent. The first press of accept hurries the count, the next one leaves.
class CB3EventPointsPage : public CScreen
{
public:
    void Update();
    void Release();
};

// size <= 0x28
// Saves the profile: choose one of three slots, type a name, save. Also used to switch autosave on.
class CB3MyBurnoutProfileSavePage : public CScreen
{
public:
    void Update();
    void Release();

    enum                                // m_step
    {
        STEP_SEARCH           = 0,      // looks at the save device before the slots are shown
        STEP_NO_DEVICE        = 1,
        STEP_NO_SPACE         = 2,
        STEP_CHOOSE_SLOT      = 4,
        STEP_SAVING           = 5,
        STEP_SAVED_HOLD       = 6,      // saved, but the "saving" message still stands
        STEP_SAVED            = 7,
        STEP_SAVE_FAILED      = 8,
        STEP_ASK_FORMAT       = 9,      // probably: YES formats the save device
        STEP_FORMATTING       = 0xA,
        STEP_FORMAT_FAILED    = 0xB,
        STEP_ASK_OVERWRITE    = 0xC,
        STEP_UNUSABLE         = 0xD,
        STEP_TYPE_NAME        = 0xE,    // the keyboard
        STEP_ASK_AUTOSAVE_ON  = 0xF,
        STEP_ASK_SAVE         = 0x10,   // "Would you like to save your profile?"
        STEP_ASK_AUTOSAVE_OFF = 0x11
    };
    enum                                // ShowSaveMessage's kind
    {
        MESSAGE_LOADING         = 0,
        MESSAGE_NONE            = 1,    // only closes the box
        MESSAGE_NO_SPACE        = 2,
        MESSAGE_DASHBOARD       = 3,    // going to the dashboard loses the game's progress
        MESSAGE_SAVING          = 4,
        MESSAGE_SAVED           = 5,
        MESSAGE_SAVE_FAILED     = 6,
        MESSAGE_FORMAT_FAILED   = 9,    // only the button prompts
        MESSAGE_ASK_OVERWRITE   = 10,
        MESSAGE_UNUSABLE        = 11,
        MESSAGE_ASK_AUTOSAVE_ON = 13,
        MESSAGE_ASK_SAVE        = 14,
        MESSAGE_AUTOSAVE_OFF    = 15
    };

    bool            m_askFirst;         // +0x04 ask first, and switch autosave on when it has worked
    char            pad05[3];
    int             m_step;             // +0x08
    int             m_slot;             // +0x0C the chosen slot (0-2)
    unsigned short *m_text;             // +0x10 buffer for a message (0x100 characters)
    unsigned short *m_rows[3];          // +0x14 (0x12 characters each)
    int             m_oldAutosave;      // +0x20 g_options.autosave before the save
    float           m_messageTime;      // +0x24 seconds the "saving" message has been shown
};
typedef char CheckSize_ProfileSavePage[sizeof(CB3MyBurnoutProfileSavePage) == 0x28 ? 1 : -1];

// size <= 0x18
// The car viewer among the rewards: the cars in a row, with the name of the selected one (screens/rewardscarpage.cpp).
class CB3MyBurnoutRewardsCarPage : public CScreen
{
public:
    void Update();
    void Release();
    bool __stdcall Show();              // 0x80BD0 (this on the stack, ret 4; returns true)
    void ShowHowEarned();                  // 0x80FF0 (this=ESI): shows how the selected car is earned once the row stands still

    int  m_numCars;                     // +0x04 cars in the row; none: Update does nothing
    int  m_08, m_0C;                    // +0x08 cleared by Show, no reader found
    bool m_showHowEarned;                    // +0x10 the help text about the car has to be shown again
    char m_pad11[0x18 - 0x11];
};
typedef char CheckSize_CB3MyBurnoutRewardsCarPage[sizeof(CB3MyBurnoutRewardsCarPage) == 0x18 ? 1 : -1];

// size <= 0x70
// Two pages with a menu of three rows each: first what the records are of, then the region.
class CB3RecordsSelectPage : public CScreen
{
public:
    void Update();
    void Release();

    enum { PAGE_KIND = 0, PAGE_REGION = 1 };                        // m_page
    enum { KIND_RACING = 0, KIND_CRASH = 1, KIND_TEAM_CRUSH = 2 };  // m_choiceA and m_firstChoice
    enum { ROW_RACING = 0, ROW_CRASH = 1, ROW_TEAM_CRUSH = 2 };     // the rows of PAGE_KIND
    enum { ROW_USA = 0, ROW_EUROPE = 1, ROW_ASIA = 2 };             // the rows of PAGE_REGION

    int        m_choiceA;               // +0x04 the first choice: the kind of event
    int        m_choiceB;               // +0x08 the second choice: REGION_US, REGION_EU, REGION_AS
    CFeListPos m_list;                  // +0x0C the highlighted row and the number of rows
    CMenuItem  m_items[3];              // +0x10
    char       m_pad28[0x64 - 0x28];
    int        m_page;                  // +0x64 the page that is shown (0 = first choice, 1 = second)
    int        m_openRow;               // +0x68 the row a page opens with
    int        m_firstChoice;           // +0x6C m_choiceA as it was picked: the second page's title, and the row to go back to
};
typedef char CheckSize_CB3RecordsSelectPage[sizeof(CB3RecordsSelectPage) == 0x70 ? 1 : -1];

// size <= 0xc
// A menu with a "< name >" selector for tracks or crash junctions and a list for the shown one.
class CB3MyBurnoutRecordsPage : public CScreen
{
public:
    void Update();
    void Release();

    int  m_kind;                        // +0x04 CB3RecordsSelectPage::KIND_: records of tracks, or of crash junctions
    int  m_region;                       // +0x08 the region whose tracks or junctions it lists
};
typedef char CheckSize_CB3MyBurnoutRecordsPage[sizeof(CB3MyBurnoutRecordsPage) == 0xC ? 1 : -1];

// size <= 0x84
// The debug unlock menu ("Unlock All" / "Lock All" / "Show All Race Awards").
class CB3MyBurnoutDevelopmentPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x7ADF0 (this in EAX)
    void BuildItems();                  // 0x7B320 (this ESI)
    enum                                // the rows
    {
        ROW_UNLOCK_ALL      = 0,
        ROW_LOCK_ALL        = 1,
        ROW_RACE_AWARDS     = 2,        // shows all awards of a race
        ROW_CRASH_AWARDS    = 3,        // shows all awards of a crash event
        ROW_BURNOUT_POINTS  = 4,
        ROW_CRASH_DAMAGE    = 5,
        ROW_TAKEDOWN_TARGET = 6,
        ROW_SIGNATURE       = 7,
        ROW_DNAS_ERROR      = 8,
        NUM_ROWS            = 9
    };
    int             m_startPos;         // +0x04 the row picked, and the one to start on
    int             m_target;           // +0x08
    int             m_signature;             // +0x0C
    int             m_10;               // +0x10 (-1 on activation), no reader found
    CFeListPos      m_list;             // +0x14
    CMenuItem       m_menu[9];          // +0x18
    unsigned short *m_texts[9];         // +0x60 (64 UTF-16 units each, from g_frontEndShared.m_strings.m_next)
};
typedef char CheckSize_CB3MyBurnoutDevelopmentPage[sizeof(CB3MyBurnoutDevelopmentPage) == 0x84 ? 1 : -1];

// size <= 0x48
// The score board of a crash event with several players (screens/scoreboard.cpp). No code is known that opens it.
class CB3CrashResultsPage : public CResultBoardPage
{
public:
    void Update();
    void Release();
    void AddRow(const SOnlineBoardRow *newRow);
    void ReplaceRow(const SOnlineBoardRow *newRow);
private:
    const unsigned short *m_shownTitle; // +0x40 as in CB3OnlineCrashResultsPage, whose Update this class shares
    char m_pad44[4];
};

// size <= 0x58
// The sound options.
class CB3MyBurnoutSettingsAudioPage : public CScreen
{
public:
    void Update();                       // 0x82BB0 (850 bytes)
    void Release();                       // 0x82F10
    bool Prepare(bool paused);       // 0x828F0 (this EBX, paused on the stack, ret 4; returns true)
    void ShowRowValue(int i);             // 0x82F30 (this=EAX, i=ECX)

    enum { ROW_EFFECTS = 0, ROW_MUSIC = 1, ROW_DJ = 2, ROW_NONE = 3 };      // m_rows
    enum                                // m_mode: where the screen was opened from
    {
        MODE_PAUSED_CRASH  = 0,         // the pause menu of a crash event, or with two players: one row
        MODE_PAUSED_ONLINE = 1,         // of an online race: no DJ
        MODE_PAUSED_RACE   = 2,
        MODE_SETTINGS      = 3          // the menu SETTINGS
    };

    CFeListPos m_list;                  // +0x04 the selected row and the number of rows
    COption    m_body0;                 // +0x08 the rows: two volumes and a choice
    COption    m_body1;                 // +0x1C
    COption    m_body2;                 // +0x30
    int        m_rows[3];               // +0x44 what each row does (ShowRowValue switches on it)
    int        m_mode;                  // +0x50
    bool       m_accepted;               // +0x54 left with A or B, not with START (Release)
};
typedef char CheckSize_CB3MyBurnoutSettingsAudioPage[sizeof(CB3MyBurnoutSettingsAudioPage) == 0x58 ? 1 : -1];

// size <= 0x50
// The names of two players at one console, typed on the on-screen keyboard.
class CB3MultiplayerNamesPage : public CScreen
{
public:
    void Update();                       // 0x7A6C0 (1220 bytes)
    void Release();
    void StoreName();                   // 0x7AB90 (this=ESI): copies the typed name out and hides the keyboard
    void HideKeyboard();                // 0x7AC20 (this=EAX)

    enum { ROW_NAME_1, ROW_NAME_2, ROW_CONTINUE, NUM_ROWS };
    enum { KEYBOARD_HIDDEN = 0, KEYBOARD_SHOWN = 1 };           // m_keyboard

    COption         m_rows[3];          // +0x04 the two names and CONTINUE
    unsigned short *m_names[2];         // +0x40
    CFeListPos      m_list;             // +0x48 the selected row and the number of rows
    char            m_keyboard;         // +0x4C 1 while the on-screen keyboard is up
};
typedef char CheckSize_CB3MultiplayerNamesPage[sizeof(CB3MultiplayerNamesPage) == 0x50 ? 1 : -1];

// size <= 0x1c
// The TRAINING menu of the driver details: race training or crash training, a film each.
class CB3MyBurnoutTrainingPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x85440 (this in EAX): becomes the current screen

    enum { ENTRY_RACE = 0, ENTRY_CRASH = 1 };
    int        m_selection;             // +0x04
    CFeListPos m_list;                  // +0x08
    CMenuItem  m_items[2];              // +0x0C
};

// size <= 0x54
// The main menu. Its five entries are named at m_items; a message can stand in front of the menu (m_state).
class CB3MainMenuPage : public CScreen
{
public:
    void Update();
    void Release();
    bool PollPrompt();                  // 0x780D0 (tail-called by Update phase 0; ignores this)
    bool UpdateMenu();                  // 0x78160 (this EAX; Update phase 1; returns true)

    enum { ENTRY_WORLD_TOUR, ENTRY_SINGLE_EVENT, ENTRY_MULTIPLAYER, ENTRY_XBOX_LIVE, ENTRY_DRIVER_DETAILS };
    int        m_entry;                 // +0x04 the picked entry, and the one to start on
    bool       m_disabled[5];           // +0x08 per entry: it can't be picked
    enum { STATE_LIVE_WARNING = 0, STATE_MENU = 1 };
    int        m_state;                 // +0x10
    CFeListPos m_list;                  // +0x14
    CMenuItem  m_items[5];              // +0x18 WORLD TOUR, SINGLE EVENT, MULTIPLAYER, XBOX LIVE, DRIVER DETAILS
    const unsigned short *m_helpTexts[5];   // +0x40 (handed to the help bar as a CFeHelpText)
};
typedef char CheckSize_CB3MainMenuPage[sizeof(CB3MainMenuPage) == 0x54 ? 1 : -1];

// size <= 0x10
// The car-unlock screen: the new car in the showroom (src/frontend/screens/caraward.cpp).
class CB3CarAwardPage : public CScreen
{
public:
    void Update();
    void Release();
    // 0x71000 (this=EAX, the rest on the stack, ret 0x10): returns true. headingStyle: the picture beside the title: HEADING_ICON_1
    // for medals, _2 crash events, _3 Burnout points, _4 takedowns.
    bool Show(CgsID car, int colour, int headingStyle);

    class CAudioStream *m_stream;       // +0x04 plays once the intro is over (volume "Movie Gain")
    class CAudioStream *m_introStream;  // +0x08 plays during the camera's intro (volume "Intro Gain")
    int m_streamsInit;                  // +0x0C 999 once the two pointers have been cleared
};
typedef char CheckSize_CB3CarAwardPage[sizeof(CB3CarAwardPage) == 0x10 ? 1 : -1];

// size <= 0x4
// A screen without any behaviour. No code is known that opens it.
class CB3OnlineWaitPage : public CScreen
{
public:
    void Update();                       // 0x20CD0 (empty)
    void Release();                       // 0x20CD0 (empty)
};

// A second screen class with both functions empty; the game shares one table (0x3ABFFC) between the two.
class CB3OnlineWaitingForPlayersPage : public CScreen
{
public:
    void Update();
    void Release();
};

// size <= 0x10
// The takedown trophies among the rewards, four groups of five goals. A group with all its goals met can be opened; the menu
// flow then plays its film.
class CB3MyBurnoutRewardsTrophiesPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Show();                        // 0x82350 (this=EAX; returns true)
    bool AllGoalsMet();                 // 0x828C0 (this EAX): all five goals of group m_group done

    enum { PHASE_CHOOSING = 0, PHASE_VIEWING = 1 };

    int  m_group;                       // +0x04 the selected group of goals 0..3, and the number of its movie
    int  m_phase;                       // +0x08 PHASE_; no code sets PHASE_VIEWING
    bool m_allMet;                      // +0x0C every goal of the selected group is done
};
typedef char CheckSize_CB3MyBurnoutRewardsTrophiesPage[sizeof(CB3MyBurnoutRewardsTrophiesPage) == 0x10 ? 1 : -1];

// size <= 0x4
// The name of a crash event, shown before it starts.
class CB3CrashIntroPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x73AE0 (screens/crasheventtitle; this on the stack, ret 4)
};

// size <= 0x10
// The loading screen: a picture of Data/LoadScrn.bin with the hint that belongs to it. It stays the current screen until
// another one is opened, which then clears the front end (SetCurrentScreen below).
class CB3LoadingScreenPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x778D0 (this on the stack, ret 4)
private:
    char m_data[0xc];
};

// size <= 0x94
// The language select screen (g_screenMgr+0x3200, languageselect.cpp): picks English, Dutch (Du) or
// Spanish and loads Data/Global??.bin and Data/Head??.bin into the two text-bank buffers.
class CB3LanguageSelectPage : public CScreen
{
public:
    void Update();                       // 0x776D0
    void Release();                       // 0x778C0: restart the loads (state 0x18)
    bool Activate();                    // 0x774B0 (this in EBX)

    unsigned short m_title[0x40];       // +0x04 the prompt text
    void          *m_globalBuf;         // +0x84 destination of Data/Global??.bin
    void          *m_headBuf;           // +0x88 destination of Data/Head??.bin
    bool           m_chosen;            // +0x8C a language has been picked
    bool           m_globalLoaded;      // +0x8D
    bool           m_headLoaded;        // +0x8E
    char           m_pad8F;
    enum                                // m_state
    {
        STATE_START     = 1,            // a language is picked: starts the loads
        STATE_LOADING   = 2,
        STATE_DONE      = 0x17,
        STATE_RELEASED  = 0x18          // the screen has gone; would start the loads as well
    };
    int            m_state;             // +0x90
};
typedef char CheckSize_CB3LanguageSelectPage[sizeof(CB3LanguageSelectPage) == 0x94 ? 1 : -1];

// size <= 0x10
// A collection among the rewards as a row of pictures with a text: 0 crash headlines, 1 special event postcards,
// 2 signature takedowns.
class CB3MyBurnoutRewardsHeadlinesPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Show(int mode);                // 0x81090 (this and mode on the stack, ret 8)
    void SetCollection(int mode);          // 0x812A0 (this=ECX, mode=EAX): stores the mode, sets the title text
    void ShowEntry(int index);         // 0x81320 (this=EAX, index=ESI): shows the list entry's text

    int  m_collection;                  // +0x04 which collection is shown (0..2)
    char m_pad08[0x10 - 0x08];
};
typedef char CheckSize_CB3MyBurnoutRewardsHeadlinesPage[sizeof(CB3MyBurnoutRewardsHeadlinesPage) == 0x10 ? 1 : -1];

// size <= 0x38
// The car selection: a carousel of cars, the car on its stage and its stats.
class CB3CarSelectPage : public CScreen
{
public:
    void Update();
    void Release();
    void RefreshPrompts();                  // 0x720B0 (this=EAX): the button prompts and the help text for the selected car

    enum { CLASS_ALL = 9 };             // m_class: the cars of all classes

    int   m_pad04;                         // not used by the code that is known
    CgsID m_car;                        // +0x08 the car chosen (0 = none)
    CgsID m_onlyCar;                    // +0x10 only this car can be chosen (0 = any): the car that a series prescribes
    int   m_player;                     // +0x18 local player who chooses (0 or 1)
    int   m_class;                      // +0x1C car class to choose from
    int   m_shownClass;                 // +0x20 class and place in it of the car last chosen: where the carousel starts
    int   m_shownIndex;                 // +0x24
    int   m_colour;                     // +0x28 colour of m_car
    int   m_prompts;                    // +0x2C the prompts the screen opened with
    int   m_numCars;                    // +0x30 cars in the carousel's page (0 = none: only back works)
    bool  m_canGoBack;                  // +0x34
    bool  m_helpStale;                  // +0x35 the help text is stale
    char  m_pad36[2];
};
typedef char CheckSize_CB3CarSelectPage[sizeof(CB3CarSelectPage) == 0x38 ? 1 : -1];

// size <= 0x3c
// The GAMEPLAY settings: takedown camera, crash mode impact time (screens/gameplaysettings.cpp).
class CB3MyBurnoutSettingsGameplayPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Prepare();                  // 0x84E20 (this EAX; returns true)

    enum { ROW_TAKEDOWN_CAMERA, ROW_IMPACT_TIME, NUM_ROWS };

    CFeListPos m_list;                  // +0x04 the selected row and the number of rows
    COption    m_body0;                 // +0x08 the two rows
    COption    m_body1;                 // +0x1C
    char       m_pad30[0x3C - 0x30];
};
typedef char CheckSize_CB3MyBurnoutSettingsGameplayPage[sizeof(CB3MyBurnoutSettingsGameplayPage) == 0x3C ? 1 : -1];

// size <= 0x8
// The start of an event: names the kind of event, or the crash event, and shows its targets (CB3EventSummaryComponent). The
// pause menu is CB3PausePage.
class CB3ChallengeInfoPage : public CScreen
{
public:
    void Update();
    void Release();
    // 0x722C0 (screens/raceintro; this=ECX, waitForAccept on the stack, closesItself=AL, ret 4): opens the screen
    // (called by the flow state CB3ChallengeInfoState).
    bool Open(bool closesItself, bool waitForAccept);

    bool m_waitForAccept;               // +0x4
    bool m_closesItself;                // +0x5 before a rolling start: the screen goes by itself
    char m_pad06[2];
};

// size <= 0x4
// Asks whether to switch autosave off.
class CB3MyBurnoutAutoSavePage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x7AC40 (this on the stack, ret 4)
private:
};

// size <= 0x8
// After an event: "EASY TAKEDOWN ACHIEVED" and the three trophies above it (screens/newtrophy.cpp).
class CB3AwardPresentationPage : public CScreenPlain
{
public:
    void Update();
    void Release();
    // 0x70B40 (screens/newtrophy; this=EAX, index=ESI): becomes the current screen and shows the takedown targets of group
    // `index` (flow/awards.cpp).
    bool Show(int index);

    bool m_flag;                        // +0x04 (cleared on activation)
};
extern const int g_targetGroupTitles[];     // 0x0038E9BC

// size <= 0x18
// Plays a film: the logos and the title film at the start, the training films (screens/playvideo.cpp).
class CB3PlayVideoPage : public CScreen
{
public:
    void Update();
    void Release();
    // 0x86F70 (this in ECX, textId in EAX, the rest on the stack, ret 0xC): becomes the
    // current screen and plays film number `film`. Returns true (`mov al,1` on both exits; no caller tests it).
    bool Show(int textId, int film, bool canSkip, float seconds);

    enum { STEP_LOAD = 0, STEP_SHOW = 1, STEP_PLAY = 2, STEP_ENDED = 3, STEP_SKIPPED = 4 };
    int   m_step;                       // +0x04 Update's state
    float m_length;                     // +0x08 the film's length in seconds; then the picture fades
    bool  m_canSkip;                 // +0x0C a button may end the film
    bool  m_streaming;                  // +0x0D the movie's file is open (g_frontEnd.OpenMovieFile)
    bool  m_loaded;                     // +0x0E the movie's sound is open (g_frontEnd.OpenMovieSound)
    bool  m_message;                    // +0x0F a training film: it has a heading
    char  m_pad10[0x18 - 0x10];
};
typedef char CheckSize_CB3PlayVideoPage[sizeof(CB3PlayVideoPage) == 0x18 ? 1 : -1];

// size <= 0x4
// Another name for the profile, typed on the on-screen keyboard.
class CB3MyBurnoutProfileRenamePage : public CScreen
{
public:
    void Update();
    void Release();
    bool Show();                        // 0x7EB60 (this on the stack, ret 4; returns true)
    void OnKeyboardDone();                  // 0x7EE90 (this unused): answers RESULT_KEYBOARD_DONE
    void OnKeyboardCancel();                  // 0x7EF80 (this unused): answers RESULT_KEYBOARD_LEFT
private:
};

// size <= 0x17c
// The results of an event, counted up row by row.
class CB3CrashAftermathPage
{
public:
    virtual void Update();
    virtual void Release();
    virtual void UpdateCrashScore();
    bool StartNextRow();                  // 0x72FE0 (this=ESI): steps the tally rows; true when finished
    void QueueMedalRow();                  // 0x73950 (this=EAX): queues the row with the medal, if there is one
    void QueueCashBonusRows();                  // 0x732E0 (this=ESI): queues the rows of the cash bonuses
    void QueueTwoPlayerRows(bool scoreStolen);  // 0x739F0 (this=EAX, scoreStolen=DL): queues the last rows, which of the two has won
    void QueueRows();                  // 0x73060 (this=EAX): queues all the result rows
    void QueueMultiplierRows(bool scoreStolen);  // 0x73490 (this=ESI, scoreStolen on the stack, ret 4)

    // m_phase: the crash score still counts up, the rows are shown, leaving
    enum { PHASE_SCORE = 0, PHASE_ROWS = 1, PHASE_DONE = 2 };
    enum { ROWS = 29 };

    // The queue of the rows that the screen shows one after the other. A row has a kind and one or two figures.
    int  m_kind[ROWS];                  // +0x004 TALLYSTEP_ (frontend/crashtally.h)
    int  m_arg[ROWS];                   // +0x078 TALLYAWARD_ of the first player
    int  m_value[ROWS];                 // +0x0EC and of the second
    int  m_pos[2];                      // +0x160 PHASE_SCORE: the amount each player's bar shows
    int  m_limit[2];                    // +0x168 and the amount it counts up to
    float m_170;                        // +0x170 -1 at the start, no reader found
    unsigned char m_count;              // +0x174 rows queued
    unsigned char m_next;               // +0x175 next row to start
    unsigned char m_phase;              // +0x176 PHASE_
    bool m_started;                     // +0x177 PHASE_SCORE: accept was pressed; PHASE_DONE: the screen is being left
    char m_splitScreen;                 // +0x178 (not a bool: 0x72A30 sets it with byte moves)
    char m_179;                         // +0x179 no reader found
    char m_pad17A[2];
};
typedef char CheckSize_CB3CrashAftermathPage[sizeof(CB3CrashAftermathPage) == 0x17C ? 1 : -1];

// size <= 0xc
// The LOAD PROFILE screen.
class CB3MyBurnoutProfileLoadPage : public CScreen
{
public:
    void Update();
    void Release();

    enum                                // m_state
    {
        STATE_WARN_LOSS   = 0,          // progress that is not saved will be lost: go on?
        STATE_SEARCH      = 1,          // reads the profiles
        STATE_NO_DEVICE   = 2,          // the message is "too little space for a profile"
        STATE_CHOOSE_SLOT = 4,
        STATE_LOADED      = 6,
        STATE_LOAD_FAILED = 8
    };

    int             m_state;            // +0x04
    unsigned short *m_text;             // +0x08 buffer for a message (0x100 characters)
};
typedef char CheckSize_ProfileLoadPage[sizeof(CB3MyBurnoutProfileLoadPage) == 0xC ? 1 : -1];

// size <= 0x54
// What kind of online game to look for: the game mode, how far the others' rank may be, and the language. The list of the
// games found is CB3OnlineOptimatchMenuPage.
class CB3OnlineOptimatchOptionsPage : public CScreen
{
public:
    enum ERow { ROW_MODE, ROW_RANK_LIMIT, ROW_LANGUAGE, ROWS };

    void Update();
    void Release();
    bool Prepare(const struct SLobbyFilter *filter);    // 0xAB320 (both on the stack, ret 8; returns true): opens it with `filter`'s values
    void ChangeValue();                // 0xAB750 (this=EBX)

    int        m_languageRow;           // +0x04 the chosen language: an index into the third row's choices (0..10)
    int        m_rankLimit;             // +0x08 the second row's value (0..3)
    int        m_gameMode;              // +0x0C the first row's value (0..5)
    CFeListPos m_list;                  // +0x10 the selected row and the number of rows
    COption    m_rows[3];               // +0x14
    const struct SLobbyFilter *m_filter;    // +0x50 (frontend/menuflow.h) where the result goes
};
typedef char CheckSize_CB3OnlineOptimatchOptionsPage[sizeof(CB3OnlineOptimatchOptionsPage) == 0x54 ? 1 : -1];

// size <= 0x20
// The place of CB3OnlineLoginToLobbyPage (frontend/online/terms.h). A class of its own and not a CScreenPlace, because the
// symbol of OnlineTermsShow (0xA52F0) contains this name.
class CB3OnlineLoginToLobbyPageStorage : public CScreen
{
public:
    void Update();
    void Release();
private:
    char m_data[0x1c];
};

// size <= 0x28
// SETTINGS: gameplay, audio, controllers, EA Games Trax (screens/optionsmenu.cpp).
class CB3MyBurnoutSettingsPage : public CScreen
{
public:
    void Update();
    void Release();
    // 0x85170 (this=EAX): resets the cursor and sets the item count to 4; returns true.
    bool Activate();

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[4];              // +0x08
};
typedef char CheckSize_CB3MyBurnoutSettingsPage[sizeof(CB3MyBurnoutSettingsPage) == 0x28 ? 1 : -1];

// size <= 0x60
// The controller (vibration) options screen (g_screenMgr+0x22C0).
class CB3MyBurnoutSettingsControllerPage : public CScreen
{
public:
    void Update();                       // 0x83270
    void Release();                       // 0x834F0
    bool Prepare(bool inGame);       // 0x82FC0 (this EAX, inGame on the stack, ret 4; returns true)

    enum { MODE_MENUS = 0, MODE_IN_GAME = 1 };                  // m_mode

    unsigned short m_cursor;            // +0x04
    unsigned short m_count;             // +0x06
    COption        m_options[4];        // +0x08 one row per controller
    int            m_mode;              // +0x58 (1: in game, one player's pad only)
    bool           m_accepted;          // +0x5C left with A or B, not with START (Release)
    char           m_pad5D[3];
};

// size <= 0x30
// The World Tour: picks a region on the globe (CB3GlobeComponent), then a place on its map and an event there
// (CB3SatNavComponent). The car comes afterwards, on CB3CarSelectPage.
class CB3CrashNavPage : public CScreen
{
public:
    void Update();                       // 0x74C60 (2412 bytes)
    void Release();                       // 0x755D0
    void ShowTexts(bool blank, bool title);   // 0x74750 (this=EAX, blank=CL, title on the stack, ret 4)
    // 0x74940 (this and 3 arguments on the stack, ret 0x10): mode = PAGE_, location = CB3SatNavComponent::START_
    bool Prepare(int region, int mode, int location);
    enum { PAGE_GLOBE = 0, PAGE_REGION_MAP = 1, PAGE_JUNCTION = 2, PAGE_TRACK = 4 };
    int  m_page;                          // +0x04 0 the globe, 1 a region's map, 2 a junction's events, 4 a track's
    int  m_region;                          // +0x08
    int  m_mapState;                          // +0x0C the map's state in the last frame (m_satNav.m_viewState)
    bool m_mapPrepared;                          // +0x10 (cleared by Release)
    char m_regionMenuShown;                          // +0x11 the list of regions beside the globe has been set up
    bool m_textBlank;                          // +0x12 title and help are empty while the picture moves
    char m_pad13;                          // +0x13
    short m_listPos;                         // +0x14 the selected row of the list of regions (m_region as a short)
    short m_listCount;                         // +0x16 number of items (3)
    // An entry of the menu of the regions.
    struct SItem {
        const unsigned short *text;     // +0x00 region name
        bool locked;                    // +0x04 region not available
        bool hasContent;                // +0x05 a race or crash event in it is new
        short pad06;
    } m_items[3];                       // +0x18..0x30
};
typedef char CheckSize_CB3CrashNavPage[sizeof(CB3CrashNavPage) == 0x30 ? 1 : -1];

// size <= 0xbc
// The options of a party crash, the crash game for up to eight players who take turns on one console.
class CB3PartyCrashSetupPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Activate();                    // 0x85700 (this in EBX)
    void LayoutRows(int selected);      // 0x85880 (this EAX, selected on the stack, ret 4): the menu, with row `selected` chosen
    void UpdateMenu();                  // 0x85AC0 (this EDI)
    void UpdateScroll();                  // 0x85DB0 (this ESI)

    enum { ROW_PARTY_TYPE, ROW_PLAYERS, ROW_ROUNDS, ROW_LOCK_CAR_TYPE, ROW_RANDOM_JUNCTIONS, NUM_ROWS };
    enum { STATE_MENU, STATE_SCROLL };  // m_state; no code sets STATE_SCROLL

    // The result, read by the flow state (flow/partycrash.cpp) when the screen is left.
    int            m_coop;              // +0x04 1: in pairs, 0: everyone alone
    int            m_changeCars;        // +0x08 0: the car type picked first is kept
    unsigned char  m_numPlayers;      // +0x0C
    unsigned char  m_rounds;            // +0x0D the number of rounds
    bool           m_random;            // +0x0E the junctions are drawn at random

    CFeListPos     m_list;              // +0x10 the selected row and the number of rows
    COption        m_options[5];        // +0x14 PARTY TYPE, PLAYERS, ROUNDS, LOCK CAR TYPE, RANDOM JUNCTIONS
    unsigned short m_minPlayers;        // +0x78 the bounds of the players' row (a COptionRange)
    unsigned short m_maxPlayers;        // +0x7A
    unsigned short m_minRounds;         // +0x7C those of the rounds' row
    unsigned short m_maxRounds;         // +0x7E
    unsigned short m_coopPlayersText[3][3];     // +0x80 the players' numbers of the co-op game, as text
    unsigned short *m_coopPlayersTexts[3];      // +0x94
    int            m_typeChoice;        // +0xA0 the chosen value of each row
    int            m_lockChoice;        // +0xA4 0 = yes
    int            m_playersChoice;     // +0xA8 the number itself; in pairs an index into m_coopPlayersTexts
    int            m_roundsChoice;      // +0xAC the number itself
    int            m_randomChoice;      // +0xB0 0 = yes
    int            m_state;             // +0xB4
    bool           m_severalPads;       // +0xB8
};
typedef char CheckSize_CB3PartyCrashSetupPage[sizeof(CB3PartyCrashSetupPage) == 0xBC &&
                                              offsetof(CB3PartyCrashSetupPage, m_typeChoice) == 0xA0 ? 1 : -1];

// size <= 0x10
// The search for saved games at the start of the game; then "load a profile or make a new one", or a warning about too little space
// (screens/savesearch.cpp).
class CB3BootMemoryCardPage : public CScreen
{
public:
    void Update();                       // 0x70CB0
    void Release();                       // 0x7F9C0 (screens/saveprofile: tail jump to ResetSaveFlows)
    bool Show();                        // 0x70BF0 (this=ESI; returns true)
    void Notify(int id);                // 0x70E60 (this=ECX, id on the stack, ret 4)
    void Start();                       // 0x70ED0 (this on the stack, ret 4)

    enum                                // m_message
    {
        MESSAGE_SEARCH       = 0,
        MESSAGE_SEARCH_1     = 1,       // the same; no code sets it
        MESSAGE_LOAD_OR_NEW  = 2,       // the search is over: load a profile or make a new one
        MESSAGE_NO_SPACE     = 3,       // free some in the dashboard?
        MESSAGE_ASK_DASHBOARD = 4       // that loses the game's progress: are you sure?
    };

    int  m_answer;                        // +0x04 the message box's last answer (PROFILEANSWER_LOAD, PROFILEANSWER_NEW)
    int  m_message;                      // +0x08 the message shown: 0 / 1 searching, 2 the result, 3 too little space, 4 start the dashboard?
    int  m_saveCount;                   // +0x0C saves counted by Show, before the search; no reader found
};
typedef char CheckSize_CB3BootMemoryCardPage[sizeof(CB3BootMemoryCardPage) == 0x10 ? 1 : -1];

// size <= 0x6c8
// The set-up of an event for two players on one console; like CB3SingleEventGameOptionsPage, but without the
// point-to-point tracks. For the crash modes the menu flow opens CB3CrashJunctionSelectPage instead (flow/twoplayer.cpp).
class CB3MultiplayerGameOptionsPage : public CEventOptionsScreen
{
public:
    void Update();
    void Release();
    bool Prepare(int mode);             // 0x78DD0 (this=EBX, mode=EAX): becomes the current screen; returns true
    void UpdateMenu();                  // 0x79360 (this=EDI)
    void UpdateScroll();                  // 0x79590 (this on the stack, ret 4)
    // The menus, `selected` = the row to start on.
    void ShowMenuTwoRows(unsigned short selected);   // 0x79A00 (this=EDI, selected on the stack, ret 4): two rows (mode 1)
    void ShowMenuThreeRows(unsigned short selected); // 0x79880 (this=EDI, selected on the stack, ret 4): three rows (mode 0)
    void ShowMenuOneRow(unsigned short selected);    // 0x79B20 (this=EDI, selected on the stack, ret 4): one row (modes 2 and 3)
};

#include "core/vec4.h"
#include "frontend/fefade.h"            // CFrontEndShared g_frontEndShared (0x557880): the running screen, its fade, the colours

// The place of an online screen in CScreenMgr, SIZE bytes. Who uses the screen includes its header and casts the address:
// `(CB3OnlineLobbyPage *)&g_screenMgr.m_onlineLobby`. Without this every file with a menu would read all the online headers.
template <class SCREEN, int SIZE> class CScreenPlace : public CScreen
{
public:
    void Update();                      // SCREEN's, never called through this class
    void Release();
private:
    char m_data[SIZE - 4];
};
#ifdef SCREENMGR_REAL_SCREENS   // frontend/screenmgr.cpp only: the real classes, so that the vtables name their functions
#include "frontend/online/screenclasses.h"
#define ONLINE_SCREEN(SCREEN, SIZE) SCREEN
#else
#define ONLINE_SCREEN(SCREEN, SIZE) CScreenPlace<class SCREEN, SIZE>
#endif

// All the screens, g_screenMgr (0x559390).
class CScreenMgr
{
public:
    CScreenMgr();

    CB3MainMenuPage  m_mainMenu;
    CB3PausePage  m_pause;
    CB3InGameCheatPage  m_inGameCheat;
    CB3GenericVSelectPage  m_genericVSelect;
    CB3CarSelectPage  m_carSelect;
    CB3MyBurnoutPage  m_myBurnout;
    CB3PartyCrashSetupPage  m_partyCrashSetup;
    CB3LoadingScreenPage  m_loadingScreen;
    CB3ChallengeInfoPage  m_challengeInfo;
    CB3CrashIntroPage  m_crashIntro;
    CB3RaceResultsPage  m_raceResults;
    CB3CrashResultsPage  m_crashResults;
    CB3RoadRageResultsPage  m_roadRageResults;
    CB3CrashNavPage  m_crashNav;
    CB3EventFinishedPage  m_eventFinished;
    CB3ReplayPage  m_replay;
    CB3PostEventPage  m_postEvent;
    CB3ConfirmPage  m_confirm;
    CB3AwardPresentationPage  m_awardPresentation;
    CB3CrashAftermathPage  m_crashAftermath;
    CB3ErrorPage  m_error;
    CB3MyBurnoutDevelopmentPage  m_myBurnoutDevelopment;
    CB3MyBurnoutExtrasPage  m_myBurnoutExtras;
    CB3NFSConfirmPage  m_nfsConfirm;
    CB3MyBurnoutRecordsPage  m_myBurnoutRecords;
    CB3MyBurnoutProgressPage  m_myBurnoutProgress;
    CB3MyBurnoutRewardsPage  m_myBurnoutRewards;
    CB3MyBurnoutRewardsTrophiesPage  m_myBurnoutRewardsTrophies;
    CB3MyBurnoutRewardsCarPage  m_myBurnoutRewardsCar;
    CB3MyBurnoutRewardsHeadlinesPage  m_myBurnoutRewardsHeadlines;
    CB3MyBurnoutRewardsStatsPage  m_myBurnoutRewardsStats;
    CB3MyBurnoutProfilePage  m_myBurnoutProfile;
    CB3MyBurnoutProfileLoadPage  m_myBurnoutProfileLoad;
    CB3MyBurnoutProfileSavePage  m_myBurnoutProfileSave;
    CB3MyBurnoutProfileRenamePage  m_myBurnoutProfileRename;
    CB3MyBurnoutProfileCreateNewPage  m_myBurnoutProfileCreateNew;
    CB3MyBurnoutSettingsPage  m_myBurnoutSettings;
    CB3MyBurnoutSettingsAudioPage  m_myBurnoutSettingsAudio;
    CB3MyBurnoutSettingsGameplayPage  m_myBurnoutSettingsGameplay;
    CB3MyBurnoutSettingsEATraxPage  m_myBurnoutSettingsEATrax;
    CB3MyBurnoutSettingsControllerPage  m_myBurnoutSettingsController;
    CB3MyBurnoutAutoSavePage  m_myBurnoutAutoSave;
    CB3MyBurnoutTrainingPage  m_myBurnoutTraining;
    CB3SingleEventGameOptionsPage  m_singleEventGameOptions;
    CB3MultiplayerGameOptionsPage  m_multiplayerGameOptions;
    CB3MultiplayerModeSelectPage  m_multiplayerModeSelect;
    CB3AutoSavePage  m_autoSave;
    CB3BootMemoryCardPage  m_bootMemoryCard;
    CB3MultiplayerNamesPage  m_multiplayerNames;
    CB3TitleScreenPage  m_titleScreen;
    CB3LanguageSelectPage  m_languageSelect;
    CB3RecordsSelectPage  m_recordsSelect;
    CB3CrashJunctionSelectPage  m_crashJunctionSelect;
    CB3CarAwardPage  m_carAward;
    CB3EventPointsPage  m_eventPoints;
    CB3MoviePage  m_movie;
    CWaitForButtonPage  m_waitForButton;
    CB3PlayVideoPage  m_playVideo;
    ONLINE_SCREEN(CB3OnlineLobbyPage, 0x13B0)  m_onlineLobby;                   // the players of the joined game
    ONLINE_SCREEN(CB3OnlineMenuPage, 0x3C)  m_onlineMenu;
    ONLINE_SCREEN(CB3OnlineGameCreateOptionsPage, 0xF0)  m_onlineGameCreateOptions;
    ONLINE_SCREEN(CB3OnlineGameCreatePage, 0x34)  m_onlineGameCreate;
    ONLINE_SCREEN(CB3OnlineJoinGamePage, 0x1B20)  m_onlineJoinGame;             // the list of games, also those with a password
    ONLINE_SCREEN(CB3OnlineConnectingPage, 0xC)  m_onlineConnecting;
    ONLINE_SCREEN(CB3OnlineSignInPage, 0x394)  m_onlineSignIn;                  // the Xbox Live account
    ONLINE_SCREEN(CB3OnlineFeedbackPage, 0x5C)  m_onlineFeedback;
    CB3OnlineLoginToLobbyPageStorage  m_onlineLoginToLobby;
    ONLINE_SCREEN(CB3OnlineBuddiesMenuPage, 0x160)  m_onlineBuddiesMenu;
    ONLINE_SCREEN(CB3OnlineRankingsMenuPage, 0x38)  m_onlineRankingsMenu;
    ONLINE_SCREEN(CB3OnlineReadMailMenuPage, 0x2C)  m_onlineReadMailMenu;
    ONLINE_SCREEN(CB3OnlineCrashRecordsMenuPage, 0x18)  m_onlineTrackRecordsMenu;
    char           m_pad6E38[0x8];
    ONLINE_SCREEN(CB3OnlineRecordsDisplayMenuPage, 0xF30)  m_onlineRecordsDisplayMenu;  // the leaderboards
    ONLINE_SCREEN(CB3OnlineLobbySelectPage, 0x1790)  m_onlineLobbySelect;
    ONLINE_SCREEN(CB3OnlineTrackRecordsMenuPageObject, 0x18)  m_onlineCrashRecordsMenu; // shares its function table (0x3AC084) with CB3OnlineCrashRecordsMenuPage
    ONLINE_SCREEN(CB3OnlineNewsMenuPage, 0x38)  m_onlineNewsMenu;
    ONLINE_SCREEN(CB3OnlineOptimatchMenuPage, 0x1950)  m_onlineOptimatchMenu;   // a table of games to join
    CB3OnlineOptimatchOptionsPage  m_onlineOptimatchOptions;
    ONLINE_SCREEN(CB3CreateAccount1MenuPage, 0xCC)  m_createAccount1Menu;
    ONLINE_SCREEN(CB3CreateAccount2MenuPage, 0xE8)  m_createAccount2Menu;
    ONLINE_SCREEN(CB3OnlineDupNameMenuPage, 0x58)  m_onlineDupNameMenu;
    ONLINE_SCREEN(CB3OnlineOpenLobbyPage, 0x470)  m_onlineOpenLobby;
    ONLINE_SCREEN(CB3OnlineGameOptionsPage, 0x708)  m_onlineGameOptions;        // for setting a game up or changing it in the lobby
    CB3OnlineWaitPage  m_onlineWait;
    CB3OnlineWaitingForPlayersPage  m_onlineWaitingForPlayers;
    ONLINE_SCREEN(CB3OnlineCrashResultsPage, 0x50)  m_onlineCrashResults;       // the results of an online crash game; no code is known that opens it
    CB3OnlineUploadResultsPage  m_onlineUploadResults;
    ONLINE_SCREEN(CB3OnlinePlayerStatsPage, 0xC20)  m_onlinePlayerStats;
    ONLINE_SCREEN(CB3OnlineSelectTrackPage, 0x660)  m_onlineSelectTrack;
    ONLINE_SCREEN(CB3OnlinePlayersMenuPage, 0xD50)  m_onlinePlayersMenu;
};

typedef char CheckLayout_CScreenMgr[(sizeof(CScreenMgr) == 0xDD70 && offsetof(CScreenMgr, m_onlinePlayersMenu) == 0xD020) ? 1 : -1];

extern CScreenMgr g_screenMgr;         // 0x00559390


// Inlined at the top of every screen's activation (0x85440, 0x86F70, 0x765E0, ...).
inline void SetCurrentScreen(void *screen)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
}

#endif
