// The menu screens. g_screenMgr (0x00559390, built by 0x00063B80) holds one instance of every screen class. A screen
// puts widgets (frontend/widgetmgr.h) together when it is opened; the menu flow (frontend/menuflow.h) opens it and
// reads its result. The classes are named after the address of their function table, because their real names are
// not known. The sizes come from the distances between the members, so a class may really be a little smaller.
#ifndef FRONTEND_SCREENMGR_H
#define FRONTEND_SCREENMGR_H

#include "frontend/felist.h"

// The base of the screens. Slot0 is the update of each frame, Slot1 closes the screen.
class CScreen
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;

    // 0x6FC90: makes this screen the current one; `instant` skips
    // the fade-in phase. this arrives on the stack (ret 8).
    bool MakeCurrent(bool instant);
};

// The same two functions, for a few screens that are not derived from CScreen here.
class CScreenI12
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
};

// The base of the online result boards: Slot2 and Slot3 take one argument.
class CScreenItemI14
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2(int arg) = 0;
    virtual void Slot3(int arg) = 0;
};

// The base of the entries of the debug menu.
class CScreenItemI15
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3(int arg) = 0;
};

// size <= 0x10
// The debug-menu items (screens/cheatmenu.cpp) use the four functions as: Slot0 = decrease, Slot1 = increase,
// Slot2 = activate, Slot3 = format the line into a UTF16 buffer (passed as an int).

// An action entry: calls m_func(m_arg) when activated (slots 0/1 are the shared empty 0x20CD0).
class CB3CheatFunctionItem : public CScreenItemI15
{
public:
    void Slot0();
    void Slot1();
    void Slot2();                       // 0x773F0
    void Slot3(int arg);                // 0x77400

    const char *m_name;                 // +0x04
    void      (*m_func)(int arg);       // +0x08
    int         m_arg;                  // +0x0C
};

// size <= 0x18
// A time entry (seconds, FLT_MAX = none), shown as mm:ss:hh.
class CB3CheatTimeItem : public CScreenItemI15
{
public:
    void Slot0();                       // 0x77300
    void Slot1();                       // 0x77320
    void Slot2();
    void Slot3(int arg);                // 0x77340

    const char *m_name;                 // +0x04
    float       m_value;                // +0x08
    float       m_min;                  // +0x0C
    float       m_max;                  // +0x10
    float       m_step;                 // +0x14
};

// size <= 0xc
// A YES/NO entry.
class CB3CheatBoolItem : public CScreenItemI15
{
public:
    void Slot0();                       // 0x772A0
    void Slot1();                       // 0x772B0
    void Slot2();
    void Slot3(int arg);                // 0x772C0

    const char *m_name;                 // +0x04
    bool        m_value;                // +0x08
};

// size <= 0x18
// An integer entry.
class CB3CheatIntItem : public CScreenItemI15
{
public:
    void Slot0();                       // 0x77220
    void Slot1();                       // 0x77240
    void Slot2();
    void Slot3(int arg);                // 0x77260

    const char *m_name;                 // +0x04
    int         m_value;                // +0x08
    int         m_min;                  // +0x0C
    int         m_max;                  // +0x10
    int         m_step;                 // +0x14
};

// One entry of a vertical menu (built for CB3VSelectComponent::Setup).
struct CMenuItem
{
    const unsigned short *text;         // +0x0
    bool                  enabled;      // +0x4
    bool                  highlight;    // +0x5
};

// The debug / cheat menu (at most 0x154 bytes).
class CB3InGameCheatPage : public CScreen
{
public:
    void Slot0();                       // 0x76C90 (this in EBX)
    void Slot1();

    bool Activate();                    // 0x769F0 (this in EAX)
    void AddItem(CScreenItemI15 *item); // 0x76E10 (this EAX, item EDX)
    void RefreshTexts();                // 0x76E30 (this EBX)
    void BuildList();                   // 0x76E80 (this EAX)
    void Apply();                       // 0x771D0 (this EAX)

    CB3CheatFunctionItem   m_item04;   // +0x4
    CB3CheatIntItem   m_item14;   // +0x14
    CB3CheatIntItem   m_item2C;   // +0x2c
    CB3CheatIntItem   m_item44;   // +0x44
    CB3CheatIntItem   m_item5C;   // +0x5c
    CB3CheatTimeItem   m_item74;   // +0x74
    CB3CheatBoolItem   m_item8C;   // +0x8c
    CB3CheatBoolItem   m_item98;   // +0x98
    CB3CheatBoolItem   m_itemA4;   // +0xa4
    CB3CheatBoolItem   m_itemB0;   // +0xb0
    CFeListPos      m_list;     // +0xbc
    CMenuItem       m_menu[9];  // +0xc0
    CScreenItemI15 *m_shown[9]; // +0x108
    int             m_numShown; // +0x12c
    unsigned short *m_texts[9]; // +0x130
};

// size <= 0x8
class CB3ErrorPage : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
    // 0x75DB0 (screens/scoreboard): becomes the current screen showing a titled message with a button
    // prompt. this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8).
    bool Show(int titleId, int messageId, int prompt);
private:
    char m_data[0x4];
};

// size <= 0x38
class CB3OnlineRankingsMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x34];
};

// size <= 0x470
class CB3OnlineOpenLobbyPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x46c];
};

// size <= 0x3c
class CB3OnlineMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x38];
};

// size <= 0x5c
class CB3OnlineFeedbackPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x58];
};

// size <= 0xc
class CB3ReplayPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Prepare(bool flag);         // 0x89DC0 (this on the stack, flag=AL, ret 4)
private:
    char m_data[0x8];
};

// size <= 0x2c
class CB3OnlineReadMailMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x28];
};

// size <= 0xa4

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
    bool       m_alwaysEnabled[10];     // +0x38
    bool       m_multiOnly[10];         // +0x42: enabled only with fewer than two pads
    bool       m_singlePad;             // +0x4C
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
    void Slot0();
    void Slot1();
    bool Activate();
};

// size <= 0x8
// A message screen: a text with button prompts.
class CB3NFSConfirmPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7B730 (this on the stack, ret 4)
private:
    char m_data[0x4];
};

// size <= 0xa4
class CB3MultiplayerModeSelectPage : public CMenuScreen
{
public:
    void Slot0();                       // 0x7A1C0 (this=ECX; spans to 0x7A4A1)
    void Slot1();                       // 0x20CD0 (empty)
    bool Activate();                    // 0x7A030 (screens/twoplayermodeselect; this=EAX)
};

// size <= 0x394
// The Xbox Live sign-in / account screen.
class CB3OnlineSignInPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x390];
};

// size <= 0x50
// The screen after an event: results and statistics (its members: frontend/posteventpage.h).
class CB3PostEventPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x4c];
};

// size <= 0xc
class CB3OnlineConnectingPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x8];
};

// size <= 0x10
class CB3AutoSavePage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x6FCF0 (this=ESI)
    void Func_709E0();                  // 0x709E0 (this=EAX)
    void OnSaveEvent(int key);           // 0x70400 (this=ESI, key=ECX: 0x2E..0x3C of the save-confirm flow)
private:
    char m_data[0xc];
};

// size <= 0xf0
class CB3OnlineGameCreateOptionsPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xec];
};

// size <= 0x8
class CB3MyBurnoutProfilePage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7E960 (this on the stack, ret 4)

    int  m_selection;                   // +0x04 the selected item
};

// size <= 0xd0
class CB3OnlineUploadResultsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_B4B10();                  // 0xB4B10 (this=EAX; statkeys.cpp)
    int &State() { return *(int *)(m_data + 0xc8); }    // +0xCC
private:
    char m_data[0xcc];
};

// size <= 0xc
// The short screen between the intro of an event and its results.
class CB3EventFinishedPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x76010 (this=ESI)
    void Func_76110();                  // 0x76110 (this=EAX): arms the timer and opens the widgets
private:
    char m_data[0x8];
};

// size <= 0x1950
// The online game browser: a table of games to join.
class CB3OnlineOptimatchMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x194c];
};

// size <= 0x1b20
// The online list of games to join, also those with a password.
class CB3OnlineJoinGamePageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x1b1c];
};

// size <= 0x660
class CB3OnlineSelectTrackPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x65c];
};

// size <= 0x34
class CB3OnlineGameCreatePageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x30];
};

// size <= 0x4
class C_vt_003ABE94 : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
private:
};

// size <= 0x38
// The list of extras.
class CB3MyBurnoutRewardsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x34];
};

// size <= 0x40
// The results board of an online event with lap times.
class CB3RaceResultsPage : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x3c];
};

// size <= 0x730
// The driver details page: a scrolling list of 30 figures from the profile.
class CB3MyBurnoutRewardsStatsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show();                        // 0x818F0 (this in EAX): becomes the current screen
    bool Func_82010();                  // 0x82010 (this ESI)
private:
    char m_data[0x72c];
};
// 0x82290: refreshes the five visible goal names and texts of a CB3MyBurnoutRewardsStatsPage (screen on the
// stack, ret 4).
void __stdcall RefreshGoalTexts(CB3MyBurnoutRewardsStatsPage *screen);

// size <= 0x4cc
// Picks one of the 100 crash junctions from a list, for the crash modes with several players.
class CB3CrashJunctionSelectPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Start(bool flag, int a, int b, int c);   // 0x73CE0 (this ECX, flag AL, ret 0xC)
    int        m_04;                    // +0x04 the picked entry
    char       m_08[2];
    CFeListPos m_list;                  // +0x0A cursor and count
    char       m_0E[2];
    struct Item                         // 8 bytes, as CMenuItem
    {
        const unsigned short *text;     // +0x0
        bool locked;                    // +0x4 can't be picked
        char pad5[3];
    } m_items[101];                     // +0x10 (entry 0 is the optional "any" row)
    const unsigned short *m_texts[101]; // +0x338 the same texts
};
typedef char CheckSize_C_vt_003ABEBC[sizeof(CB3CrashJunctionSelectPage) == 0x4cc ? 1 : -1];

// size <= 0x58
class CB3MyBurnoutExtrasPage : public CScreen
{
public:
    void Slot0();
    void Slot1();

    struct Item                         // 8 bytes
    {
        int  textId;                    // +0x0
        bool locked;                    // +0x4 can't be picked
        char pad5[3];
    };

    int        m_04;
    int        m_result;                // +0x08 the picked entry
    CFeListPos m_list;                  // +0x0C
    Item       m_items[9];              // +0x10
};

// size <= 0x708
// The options of an online game, for setting one up or searching for one.
class CB3OnlineGameOptionsPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x704];
};

// size <= 0x9d0
// The soundtrack screen: which songs play where, or a custom soundtrack.
class CB3MyBurnoutSettingsEATraxPage : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x83500 (this=EBX, no stack arguments; returns true)

    char m_04[0x938 - 0x04];
    int  m_938;                         // +0x938 (cleared on entry; the song previewed)
    int  m_93C;                         // +0x93C option values, cleared by state CB3MyBurnoutSettingsEATraxState
    int  m_940;                         // +0x940
    char m_944[0x95C - 0x944];
    int  m_95C;                         // +0x95C the flags of the selected song (0x84A00)
    char m_960[0x9B8 - 0x960];
    int  m_9B8;                         // +0x9B8
    int  m_9BC;                         // +0x9BC
    int  m_9C0;                         // +0x9C0 (set to 1)
    char m_9C4[0x9D0 - 0x9C4];

    // The soundtrack helpers (0x849D0..0x84DD0). The song's flags choose one of four settings.
    bool SetSongChoice(int song, int choice);   // 0x84A00 (this=EBX, song=EDX, choice on the stack, ret 4)
};
typedef char CheckSize_C_vt_003ABED4[sizeof(CB3MyBurnoutSettingsEATraxPage) == 0x9D0 ? 1 : -1];

// size <= 0x10
class CB3ConfirmPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc];
};

// size <= 0x850
class CB3MyBurnoutPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7BE00 (this on the stack, ret 4)
    void Func_7CB90(int sel);           // 0x7CB90 (this on the stack, sel ESI, ret 4): rebuilds the icon for entry `sel`
    void Func_7C210(int sel);           // 0x7C210 (this ECX, sel EAX)

    int  m_selection;                   // +0x04
    char m_pad08[0x808 - 0x08];
    int  m_808;                         // +0x808 (-1 after Activate)
    CFeListPos m_list;                  // +0x80C the entry list
    CMenuItem  m_items[7];              // +0x810 seven entries (8 bytes each)
    char m_pad848[8];
};
typedef char CheckSize_C_vt_003ABEE4[sizeof(CB3MyBurnoutPage) == 0x850 ? 1 : -1];

// size <= 0x6c
struct COnlinePlayerInput;
class CB3PausePage;
void UpdatePauseMakeChoice(CB3PausePage *screen, COnlinePlayerInput *player);   // 0x863F0 (player=EAX, screen=ECX; screen must stay first)
void Func_86D90(CB3PausePage *screen);   // 0x86D90 (screen=EAX): rebuilds the voice-mode menu
void Func_86E70(CB3PausePage *screen);   // 0x86E70 (screen=EAX): toggles the buddy presence menu

// The online menu inside a game: voice, friends and presence.
class CB3PausePage : public CScreen
{
public:
    void Slot0();                       // 0x86C60
    void Slot1();                       // 0x86D80
    bool Activate(bool a, bool instant); // 0x85F70 (this=EBX, two stack args, ret 8; returns true)
    void UpdateRetirePrompt(int player);                // 0x86B50 (this on the stack, ret 4): polls the prompt (Slot0's result handler)
    void UpdateRestartPrompt(int player);                          // 0x86800 (this on the stack, ret 4)
    void UpdateLeavePrompt(int player);                          // 0x86910 (this on the stack, ret 4)
    void Func_86A20(int player);                          // 0x86A20 (this ESI)
    char m_04[0x62 - 0x04];             // +0x04
    bool m_62;                          // +0x62
    char m_63[0x6c - 0x63];
};

// size <= 0x24
// The profile screen.
class CB3MyBurnoutProfileCreateNewPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x20];
};

// size <= 0x10
// Attract/intro movie screen (g_screenMgr+0x37E4): slot 0 is its per-frame update.
typedef char CheckSize_C_vt_003ABE1C[sizeof(CB3GenericVSelectPage) == 0xA4 ? 1 : -1];

class CB3MoviePage : public CScreen
{
public:
    void Slot0();                       // 0x787C0
    void Slot1();                       // 0x20CD0 (empty)

    int   m_phase;                      // +0x04
    float m_fadeTime;                   // +0x08
    bool  m_streamReady;                // +0x0C
    bool  m_movieReady;                 // +0x0D
    bool  m_skippable;                  // +0x0E
    bool  m_keepMusic;                  // +0x0F
};
typedef char CheckSize_C_vt_003ABEFC[sizeof(CB3MoviePage) == 0x10 ? 1 : -1];

// size <= 0x40
// The results board of an online race in two groups.
class CB3RoadRageResultsPage : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x3c];
};

// size <= 0x1c
class CB3TitleScreenPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x18];
};

// size <= 0x6c8
class CB3SingleEventGameOptionsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Start(int mode);               // 0x8C920 (this ESI, mode EAX; returns true)
    void UpdateMenu();                  // 0x8CDF0 (this=EDI)
    void UpdateScroll();                  // 0x8D020 (this on the stack, ret 4)
    void ShowMenu(unsigned short count);    // 0x8D590 (this=EDI, count on the stack, ret 4)
    void ShowMenuTwo(unsigned short count); // 0x8D490 (this=EDI, count on the stack, ret 4): two bodies, columns 2
    void ShowMenuMode2(unsigned short count);   // the same code for mode 2, at 0x8D490
    void ShowMenuThree(unsigned short count);   // 0x8D330 (this=EDI, count on the stack, ret 4): three bodies, columns 3
private:
    char m_data[0x6c4];
};

// size <= 0x13b0
// The online lobby: the players of the joined game.
class CB3OnlineLobbyPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x13ac];
};

// size <= 0xe8
class CB3CreateAccount2MenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xe4];
};

// size <= 0x2c
class CB3MyBurnoutProgressPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show();                        // 0x80290 (this on the stack, ret 4)
    void Func_806D0();                  // 0x806D0 (this on the stack, ret 4): re-opens the +0xD80 prompt for the cursor item at +8
public:
    int  m_selection;                   // +0x04, cleared by state CB3MyBurnoutProgressState's init
private:
    char m_data[0x24];
};

// size <= 0x4
class CB3EventPointsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
};

// size <= 0x28
class CB3MyBurnoutProfileSavePage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x24];
};

// size <= 0x18
class CB3MyBurnoutRewardsCarPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_80FF0();                  // 0x80FF0 (this=ESI): shows the selected car's name once the lobby is idle
private:
    char m_data[0x14];
};

// size <= 0x70
class CB3RecordsSelectPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x6c];
};

// size <= 0x50
// The score table during an online crash game.
class CB3OnlineCrashResultsPageStorage : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x4c];
};

// size <= 0x160
class CB3OnlineBuddiesMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x15c];
};

// size <= 0xf30
// The online leaderboards.
class CB3OnlineRecordsDisplayMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xf2c];
};

// size <= 0x38
class CB3OnlineNewsMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();                       // (Activate 0xA66A0: CB3OnlineNewsMenuPage, frontend/online/newsandterms.h)
private:
    char m_data[0x34];
};

// size <= 0x58
class CB3OnlineDupNameMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x54];
};

// size <= 0xc
// A menu with a "< name >" selector for tracks or crash junctions and a list for the shown one.
class CB3MyBurnoutRecordsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x8];
};

// size <= 0x84
// The debug unlock menu ("Unlock All" / "Lock All" / "Show All Race Awards").
class CB3MyBurnoutDevelopmentPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7ADF0 (this in EAX)
    void BuildItems();                  // 0x7B320 (this ESI)
    int             m_04;               // +0x04 the choice (see CUnlockMenuView): the list's cursor
    int             m_08;               // +0x08
    int             m_0C;               // +0x0C
    int             m_10;               // +0x10 (-1 on activation)
    CFeListPos      m_list;             // +0x14
    CMenuItem       m_menu[9];          // +0x18
    unsigned short *m_texts[9];         // +0x60 (64 UTF-16 units each, from g_feFade.m_strings.m_next)
};
typedef char CheckSize_C_vt_003ABFBC[sizeof(CB3MyBurnoutDevelopmentPage) == 0x84 ? 1 : -1];

// size <= 0x48
// The score board of an online event.
class CB3CrashResultsPage : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x44];
};

// size <= 0x58
// The sound options.
class CB3MyBurnoutSettingsAudioPage : public CScreen
{
public:
    void Slot0();                       // 0x82BB0 (850 bytes)
    void Slot1();                       // 0x82F10
    bool Prepare(bool x);            // 0x828F0 (this EBX, x on the stack, ret 4; returns true)
    void Func_82F30(int i);             // 0x82F30 (this=EAX, i=ECX)
    char m_04[0x54 - 0x04];             // +0x04
    bool m_54;                          // +0x54 (set while the screen is being left)
    char m_55[3];
};

// size <= 0x50
// Typing a name on the on-screen keyboard.
class CB3MultiplayerNamesPage : public CScreen
{
public:
    void Slot0();                       // 0x7A6C0 (1220 bytes)
    void Slot1();
    void StoreName();                   // 0x7AB90 (this=ESI): copies the typed name out and hides the keyboard
    void HideKeyboard();                // 0x7AC20 (this=EAX)

    char            m_04[0x40 - 0x04];
    unsigned short *m_name0;            // +0x40 destination of the first text
    unsigned short *m_name1;            // +0x44 destination of the second text
    unsigned short  m_field;            // +0x48 which text is being edited (0, 1; 2 = done)
    char            m_4a[2];
    char            m_keyboard;         // +0x4C 1 while the on-screen keyboard is up
    char            m_4d[3];
};

// size <= 0x1c
// A list with two entries to pick from.
class CB3MyBurnoutTrainingPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x85440 (this in EAX): becomes the current screen

    int  m_selection;                   // +0x04
private:
    char m_data[0x14];
};

// size <= 0x54
class CB3MainMenuPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool PollPrompt();                  // 0x780D0 (tail-called by Slot0 phase 0; ignores this)
    bool Func_78160();                  // 0x78160 (this EAX; Slot0 phase 1; returns true)
private:
    char m_data[0x50];
};

// size <= 0x10
// The movie / music volume screen.
class CB3CarAwardPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc];
};

// size <= 0x4
class C_vt_003ABFFC : public CScreen
{
public:
    void Slot0();                       // 0x20CD0 (empty)
    void Slot1();                       // 0x20CD0 (empty)
};

// A second screen class with both functions empty; the game shares one table (0x3ABFFC) between the two.
class C_vt_003ABFFC_2 : public CScreen
{
public:
    void Slot0();
    void Slot1();
};

// size <= 0x10
class CB3MyBurnoutRewardsTrophiesPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool AllGoalsMet();                 // 0x828C0 (this EAX): all five goals of group m_data[0] done
private:
    char m_data[0xc];
};

// size <= 0x4
class CB3CrashIntroPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x73AE0 (screens/crasheventtitle; this on the stack, ret 4)
};

// size <= 0x10
class CB3LoadingScreenPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x778D0 (this on the stack, ret 4)
private:
    char m_data[0xc];
};

// size <= 0xcc
class CB3CreateAccount1MenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc8];
};

// size <= 0x94
// The language select screen (g_screenMgr+0x3200, headdu.cpp): picks English, German (Du) or
// Spanish and loads Data/Global??.bin and Data/Head??.bin into the two text-bank buffers.
class CB3LanguageSelectPage : public CScreen
{
public:
    void Slot0();                       // 0x776D0
    void Slot1();                       // 0x778C0: restart the loads (state 0x18)
    bool Activate();                    // 0x774B0 (this in EBX)

    unsigned short m_title[0x40];       // +0x04 the prompt text
    void          *m_globalBuf;         // +0x84 destination of Data/Global??.bin
    void          *m_headBuf;           // +0x88 destination of Data/Head??.bin
    bool           m_chosen;            // +0x8C a language has been picked
    bool           m_globalLoaded;      // +0x8D
    bool           m_headLoaded;        // +0x8E
    char           m_8F;
    int            m_state;             // +0x90 1/0x18 = start the loads, 2 = loading, 0x17 = done
};
typedef char CheckSize_C_vt_003AC034[sizeof(CB3LanguageSelectPage) == 0x94 ? 1 : -1];

// size <= 0x10
class CB3MyBurnoutRewardsHeadlinesPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show(int mode);                // 0x81090 (this and mode on the stack, ret 8; was CExtrasMode::Show)
    void Func_812A0(int mode);          // 0x812A0 (this=ECX, mode=EAX): stores the mode, sets the title text
    void Func_81320(int index);         // 0x81320 (this=EAX, index=ESI): shows the list entry's text
private:
    char m_data[0xc];
};

// size <= 0x38
// The car selection: a carousel of cars, the car on its stage and its stats.
class CB3CarSelectPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_720B0();                  // 0x720B0 (this=EAX): refreshes the lobby prompt overlay's flags
    char  m_04[0x10 - 0x04];
    unsigned __int64 m_id;                        // +0x10 (0 = none)
    char  m_18[0x35 - 0x18];
    bool  m_35;                         // +0x35 the help text is stale
    char  m_36[2];
};
typedef char CheckSize_C_vt_003AC044[sizeof(CB3CarSelectPage) == 0x38 ? 1 : -1];

// size <= 0x3c
// An options menu with two items.
class CB3MyBurnoutSettingsGameplayPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Prepare();                  // 0x84E20 (this EAX; returns true)
private:
    char m_data[0x38];
};

// size <= 0x8
// The pause menu.
class CB3ChallengeInfoPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0x722C0 (screens/raceintro; this=ECX, b on the stack, canRestart=AL, ret 4): opens the pause menu
    // (called by the flow state CB3ChallengeInfoState).
    bool Open(bool canRestart, bool b);

    bool m_04;                          // +0x4 (b)
    bool m_05;                          // +0x5 (canRestart)
    char m_06[2];
};

// size <= 0x4
class CB3MyBurnoutAutoSavePage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7AC40 (this on the stack, ret 4)
private:
};

// size <= 0x8
class CB3AwardPresentationPage : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
    // 0x70B40 (screens/titledpage; this=EAX, index=ESI): becomes the current screen showing the text
    // g_feStepTextIds[index] under the 0x555A88 widget (flow state 0x64BD0).
    bool Show(int index);

    bool m_flag;                        // +0x04 (cleared on activation)
};
extern const int g_feStepTextIds[];     // 0x0038E9BC

// size <= 0x18
// A notice: the legal text before the intro movies, or a message.
class CB3PlayVideoPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0x86F70 (this in ECX, textId in EAX, the rest on the stack, ret 0xC): becomes the
    // current screen showing a message. Returns true (`mov al,1` on both exits; no caller tests it).
    bool Show(int textId, int style, bool arg, float value);
private:
    char m_data[0x14];
};

// size <= 0x18
class CB3OnlineCrashRecordsMenuPageStorage : public CScreen
{
public:
    void Slot0();                       // 0x968F0
    void Slot1();                       // 0x20CD0 (empty)
private:
    char m_data[0x14];
};

// The same screen under another class; the game shares one table (0x3AC084) between the two.
class CB3OnlineTrackRecordsMenuPageStorage : public CB3OnlineCrashRecordsMenuPageStorage
{
};

// size <= 0x1790
class CB3OnlineLobbySelectPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x178c];
};

// size <= 0xc20
class CB3OnlinePlayerStatsPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc1c];
};

// size <= 0x4
class CB3MyBurnoutProfileRenamePage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show();                        // 0x7EB60 (this on the stack, ret 4; returns true)
    void OnKeyboardDone();                  // 0x7EE90 (this unused; result 0x1B)
    void OnKeyboardCancel();                  // 0x7EF80 (this unused; result 0x1A; plays a sound)
private:
};

// size <= 0x17c
// The results of an event, counted up row by row.
class CB3CrashAftermathPage
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    bool StartNextRow();                  // 0x72FE0 (this=ESI): steps the tally rows; true when finished
    void QueueSeriesRow();                  // 0x73950 (this=EAX): queues the result row for the race state
    void QueueCrashBreakerRows();                  // 0x732E0 (this=ESI): queues the crash-breaker award rows
    void QueueTwoPlayerRows(bool flag);         // 0x739F0 (this=EAX, flag=DL): queues the result rows
    void QueueRows();                  // 0x73060 (this=EAX): queues all the result rows
    void QueueTakedownRows(bool flag);         // 0x73490 (this=ESI, flag on the stack, ret 4)
private:
    char m_data[0x178];
};

// size <= 0xc
// Asks whether to delete a saved profile.
class CB3MyBurnoutProfileLoadPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x8];
};

// size <= 0x54
class CB3OnlineOptimatchOptionsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0xAB320 (this on the stack, filter on the stack, ret 8; returns true) and
    // 0xAB750 (this=EBX): the options-style game filter screen.
    bool Prepare(const struct SLobbyFilter *filter);
    void UpdateScroll();
private:
    char m_data[0x50];
};

// size <= 0x20
class CB3OnlineLoginToLobbyPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x1c];
};

// size <= 0x28
class CB3MyBurnoutSettingsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0x85170 (this=EAX): resets the cursor and sets the item count to 4; returns true.
    bool Activate();

    unsigned short m_cursor;            // +0x04
    short          m_count;             // +0x06
private:
    char m_data[0x24 - 4];
};

// size <= 0x60
// The controller (vibration) options screen (g_screenMgr+0x22C0).
class CB3MyBurnoutSettingsControllerPage : public CScreen
{
public:
    void Slot0();                       // 0x83270
    void Slot1();                       // 0x834F0
    bool Prepare(bool x);            // 0x82FC0 (this EAX, x on the stack, ret 4; returns true)

    unsigned short m_cursor;            // +0x04
    unsigned short m_count;             // +0x06
    char           m_08[0x58 - 0x08];
    int            m_mode;              // +0x58 (1: in game, one player's pad only)
    bool           m_accepted;          // +0x5C
    char           m_5D[3];
};

// size <= 0x30
// The World Tour: picks a region, then an event or a vehicle on its map (CB3GlobeComponent, CB3SatNavComponent).
class CB3CrashNavPage : public CScreen
{
public:
    void Slot0();                       // 0x74C60 (2412 bytes)
    void Slot1();                       // 0x755D0
    void Func_74750(bool state, bool title);   // 0x74750 (this=EAX, state=CL, title on the stack, ret 4)
    bool Prepare(int a, int mode, int b);   // 0x74940 (this and 3 arguments on the stack, ret 0x10)
    int  m_04;                          // +0x04 the page (0-4)
    int  m_08;                          // +0x08
    int  m_0C;                          // +0x0C (the picker's state, set by 0x74940)
    bool m_10;                          // +0x10 (cleared by Slot1)
    char m_11;                          // +0x11
    bool m_12;                          // +0x12
    char m_13;                          // +0x13
    short m_14;                         // +0x14 the page's selection (m_08 as a short)
    short m_16;                         // +0x16 number of items (3)
    struct SItem {
        const unsigned short *text;     // +0x00 region name
        bool locked;                    // +0x04 region not available
        bool hasContent;                // +0x05 vehicles or events in it
        short pad06;
    } m_items[3];                       // +0x18..0x30
};
typedef char CheckSize_C_vt_003AC0D8[sizeof(CB3CrashNavPage) == 0x30 ? 1 : -1];
typedef char CheckSize_C_vt_003AC0D8[sizeof(CB3CrashNavPage) == 0x30 ? 1 : -1];

// size <= 0xbc
class CB3PartyCrashSetupPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x85700 (this in EBX)
    void Func_85880(int a);             // 0x85880 (this EAX, a on the stack, ret 4)
    void UpdateMenu();                  // 0x85AC0 (this EDI)
    void UpdateScroll();                  // 0x85DB0 (this ESI)
private:
    char m_data[0xb8];
};

// size <= 0x10
// The memory-card / save prompt.
class CB3BootMemoryCardPage : public CScreen
{
public:
    void Slot0();                       // 0x70CB0
    void Slot1();                       // 0x7F9C0 (screens/saveprofile: tail jump to ResetSaveFlows)
private:
    char m_data[0xc];
};

// size <= 0xd50
class CB3OnlinePlayersMenuPageStorage : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xd4c];
};

// size <= 0x6c8
class CB3MultiplayerGameOptionsPage : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void UpdateMenu();                  // 0x79360 (this=EDI)
    void UpdateScroll();                  // 0x79590 (this on the stack, ret 4)
    void ShowMenuTwoCols(unsigned short count);   // 0x79A00 (this=EDI, count on the stack, ret 4): two columns, 2 items
    void ShowMenuThreeCols(unsigned short count); // 0x79880 (this=EDI, count on the stack, ret 4): three columns, 3 items
    void ShowMenuOneCol(unsigned short count);    // 0x79B20 (this=EDI, count on the stack, ret 4): one column, 1 item (modes 2 and 3)
    int  Mode() const { return m_mode; }   // +0x6C4 (0 or 1 while the screen is idle)
private:
    char m_data[0x6c0];
    int  m_mode;
};

#include "core/vec4.h"
#include "frontend/fefade.h"            // CFeFade g_feFade (0x557880): the running screen, its fade, the colours

#ifdef SCREENMGR_REAL_SCREENS   // frontend/screenmgr.cpp only: the online screens' real classes, so that the vtables name their functions
#include "frontend/online/screenclasses.h"
#endif

// All the screens; a member's name ends in its offset.
class CScreenMgr
{
public:
    CScreenMgr();

    CB3MainMenuPage  m_s0000;
    CB3PausePage  m_s0054;
    CB3InGameCheatPage  m_s00C0;
    CB3GenericVSelectPage  m_s0214;
    CB3CarSelectPage  m_s02B8;
    CB3MyBurnoutPage  m_s02F0;
    CB3PartyCrashSetupPage  m_s0B40;
    CB3LoadingScreenPage  m_s0BFC;
    CB3ChallengeInfoPage  m_s0C0C;
    CB3CrashIntroPage  m_s0C14;
    CB3RaceResultsPage  m_s0C18;
    CB3CrashResultsPage  m_s0C58;
    CB3RoadRageResultsPage  m_s0CA0;
    CB3CrashNavPage  m_s0CE0;
    CB3EventFinishedPage  m_s0D10;
    CB3ReplayPage  m_s0D1C;
    CB3PostEventPage  m_s0D28;
    CB3ConfirmPage  m_s0D78;
    CB3AwardPresentationPage  m_s0D88;
    CB3CrashAftermathPage  m_s0D90;
    CB3ErrorPage  m_s0F0C;
    CB3MyBurnoutDevelopmentPage  m_s0F14;
    CB3MyBurnoutExtrasPage  m_s0F98;
    CB3NFSConfirmPage  m_s0FF0;
    CB3MyBurnoutRecordsPage  m_s0FF8;
    CB3MyBurnoutProgressPage  m_s1004;
    CB3MyBurnoutRewardsPage  m_s1030;
    CB3MyBurnoutRewardsTrophiesPage  m_s1068;
    CB3MyBurnoutRewardsCarPage  m_s1078;
    CB3MyBurnoutRewardsHeadlinesPage  m_s1090;
    CB3MyBurnoutRewardsStatsPage  m_s10A0;
    CB3MyBurnoutProfilePage  m_s17D0;
    CB3MyBurnoutProfileLoadPage  m_s17D8;
    CB3MyBurnoutProfileSavePage  m_s17E4;
    CB3MyBurnoutProfileRenamePage  m_s180C;
    CB3MyBurnoutProfileCreateNewPage  m_s1810;
    CB3MyBurnoutSettingsPage  m_s1834;
    CB3MyBurnoutSettingsAudioPage  m_s185C;
    CB3MyBurnoutSettingsGameplayPage  m_s18B4;
    CB3MyBurnoutSettingsEATraxPage  m_s18F0;
    CB3MyBurnoutSettingsControllerPage  m_s22C0;
    CB3MyBurnoutAutoSavePage  m_s2320;
    CB3MyBurnoutTrainingPage  m_s2324;
    CB3SingleEventGameOptionsPage  m_s2340;
    CB3MultiplayerGameOptionsPage  m_s2A08;
    CB3MultiplayerModeSelectPage  m_s30D0;
    CB3AutoSavePage  m_s3174;
    CB3BootMemoryCardPage  m_s3184;
    CB3MultiplayerNamesPage  m_s3194;
    CB3TitleScreenPage  m_s31E4;
    CB3LanguageSelectPage  m_s3200;
    CB3RecordsSelectPage  m_s3294;
    CB3CrashJunctionSelectPage  m_s3304;
    CB3CarAwardPage  m_s37D0;
    CB3EventPointsPage  m_s37E0;
    CB3MoviePage  m_s37E4;
    C_vt_003ABE94  m_s37F4;
    CB3PlayVideoPage  m_s37F8;
    CB3OnlineLobbyPageStorage  m_s3810;
    CB3OnlineMenuPageStorage  m_s4BC0;
    CB3OnlineGameCreateOptionsPageStorage  m_s4BFC;
    CB3OnlineGameCreatePageStorage  m_s4CEC;
    CB3OnlineJoinGamePageStorage  m_s4D20;
    CB3OnlineConnectingPageStorage  m_s6840;
    CB3OnlineSignInPageStorage  m_s684C;
    CB3OnlineFeedbackPageStorage  m_s6BE0;
    CB3OnlineLoginToLobbyPageStorage  m_s6C3C;
    CB3OnlineBuddiesMenuPageStorage  m_s6C5C;
    CB3OnlineRankingsMenuPageStorage  m_s6DBC;
    CB3OnlineReadMailMenuPageStorage  m_s6DF4;
    CB3OnlineCrashRecordsMenuPageStorage  m_s6E20;
    char           m_pad6E38[0x8];
    CB3OnlineRecordsDisplayMenuPageStorage  m_s6E40;
    CB3OnlineLobbySelectPageStorage  m_s7D70;
    CB3OnlineTrackRecordsMenuPageStorage  m_s9500;
    CB3OnlineNewsMenuPageStorage  m_s9518;
    CB3OnlineOptimatchMenuPageStorage  m_s9550;
    CB3OnlineOptimatchOptionsPage  m_sAEA0;
    CB3CreateAccount1MenuPageStorage  m_sAEF4;
    CB3CreateAccount2MenuPageStorage  m_sAFC0;
    CB3OnlineDupNameMenuPageStorage  m_sB0A8;
    CB3OnlineOpenLobbyPageStorage  m_sB100;
    CB3OnlineGameOptionsPageStorage  m_sB570;
    C_vt_003ABFFC  m_sBC78;
    C_vt_003ABFFC_2  m_sBC7C;
    CB3OnlineCrashResultsPageStorage  m_sBC80;
    CB3OnlineUploadResultsPage  m_sBCD0;
    CB3OnlinePlayerStatsPageStorage  m_sBDA0;
    CB3OnlineSelectTrackPageStorage  m_sC9C0;
    CB3OnlinePlayersMenuPageStorage  m_sD020;
};

extern CScreenMgr g_screenMgr;         // 0x00559390


// Inlined at the top of every screen's activation (0x85440, 0x86F70, 0x765E0, ...).
inline void SetCurrentScreen(void *screen)
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
}

#endif
