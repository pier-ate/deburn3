// PC port: the main menu's merged MULTIPLAYER entry and its LOCAL / ONLINE choice (port/include/port/mpmenu.h;
// docs/research/pc-port.md "MULTIPLAYER: LOCAL / ONLINE (the merged main menu)").
//
// The game's main menu is the screen at g_screenMgr+0 (CB3MainMenuPage; vtable 0x3ABFEC). PrepareMainMenuPage 0x77DC0 fills its
// five rows (texts 0xD0 BURNOUT 3 WORLD TOUR, 0xD1 SINGLE EVENT, 0xD2 MULTIPLAYER, 0x90 XBOX LIVE, 0xD3 DRIVER DETAILS,
// help lines 0xD4..0xD8) and UpdateMenu 0x78160 runs it: A on a row stores the row at g_screenMgr+4 and leaves with
// code 0 (on XBOX LIVE, while the g_netSession+0x9A55 flag is clear, it first shows the NTSC / PAL notice 0xF88 in
// the prompt box and sets the flag). The flow state +0xC0 (CB3MainMenuState) hands code 0 to MainMenuNextPage 0x67B40, which
// switches on g_screenMgr+4: 0 World Tour (+0x1A8), 1 Single Event (+0xE0), 2 split screen (+0x100, g_gameMode 2),
// 3 Xbox Live (+0x610, g_gameMode 3), 4 Driver Details (+0x138).
//
// Merged (always, but for tests with $B3_CLASSIC_MENU=1, which get the game's own menu):
// - The main menu is built here with six rows (WORLD TOUR, SINGLE EVENT, MULTIPLAYER, DRIVER DETAILS, PC SETTINGS, QUIT) in the
//   same screen object, so the game's own UpdateMenu runs it. Its row index is the merged one; PortMainMenuResult maps it back
//   (3 -> 4) before MainMenuNextPage sees it. The object has room for five rows, so the widgets get s_rows / s_help; UpdateMenu
//   reads the object's own rows, but only the picked one, and the last two rows are picked here (PortMainMenuUpdate, which runs
//   in front of it).
// - PC SETTINGS leaves with kCodePcSettings; its pages (pcsettings.cpp) then run in this flow state, and B comes back to the row.
// - QUIT (the game's text 0x11F) is not in the browser version. A asks with the game's own question (0x123 "Are you sure you want
//   to quit?", YES / NO in its message box, NO selected); YES leaves through the fade with kCodeQuit, which ends the program.
// - UpdateMenu's notice for row 3 is kept away from DRIVER DETAILS by holding the notice flag set while the merged menu is up;
//   whether the notice is still due is kept in s_noticeDue and the ONLINE row shows it, as XBOX LIVE did.
// - MULTIPLAYER opens the choice screen (CMpChoiceScreen below): the MULTIPLAYER heading (style 0xE with the game's
//   MULTIPLAYER logo: FeTitleMenuNameId 0xC8710 gives 4 for its multiplayer screens), the caption SELECT OPTION
//   (0xC9), a two-row list (LOCAL: a port string; ONLINE: the game's 0x1C0) with the main menu's help lines for the
//   two original rows (0xD6 RACE OR CRASH AGAINST ANOTHER PLAYER, 0xD7 PLAY BURNOUT 3 ONLINE), the Back / Select
//   prompt bar (0x105, as Driver Details > SETTINGS) and the fader. A leaves through the fade with code 0 and
//   g_screenMgr+4 = 2 (LOCAL) or 3 (ONLINE), so MainMenuNextPage starts exactly the flow the original row starts; B leaves
//   with kCodeBack and re-opens the main menu with MULTIPLAYER selected.
// - The LOCAL and ONLINE flows go back to the main menu by entering state +0xC0 (the split-screen flow's Back, the
//   Xbox Live flow's FlowState17C handlers 0x6EC60 / 0x6ED80, quitting a race); with g_screenMgr+4 = 2 / 3 that ENTER
//   opens the choice with the same row selected, so backing out of either flow lands on the choice.
#include "core/consts/screen.h"
#include "frontend/fescreen.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/helpbar.h"           // CFeHelpText
#include "frontend/online/onlinefe.h"   // FeSetPrompt
#include "net/netsession.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "audio/musicplayer.h"

#include <port/mpmenu.h>
#include <port/pcsettings.h>
#include <port/testscript.h>            // PortExitRun

#include <stdio.h>
#include <stdlib.h>

bool __stdcall PrepareMainMenuPage(CScreenMgr *mgr);   // 0x77DC0 (src/frontend/screens/mainmenu.cpp): the original main menu

namespace {

typedef unsigned short UChar;

// The original rows (MainMenuNextPage's cases, g_screenMgr+4)
enum { ROW_WORLD_TOUR, ROW_SINGLE_EVENT, ROW_MULTIPLAYER, ROW_XBOX_LIVE, ROW_DRIVER_DETAILS, ROW_COUNT };
const int kMergedToOriginal[] = {ROW_WORLD_TOUR, ROW_SINGLE_EVENT, ROW_MULTIPLAYER, ROW_DRIVER_DETAILS};
const int kMergedRows = sizeof kMergedToOriginal / sizeof kMergedToOriginal[0];
// the port's own rows, below those
enum { MERGED_PC_SETTINGS = kMergedRows, MERGED_QUIT, MERGED_COUNT };
#ifdef __EMSCRIPTEN__
const int kShownRows = MERGED_QUIT;     // a web page is closed by its browser
#else
const int kShownRows = MERGED_COUNT;
#endif
// the choice screen's rows
enum { CHOICE_LOCAL, CHOICE_ONLINE, CHOICE_COUNT };
// result codes of the choice screen (code 0 = A, as the main menu's)
const int kCodeBack = 0x61;
// and of the main menu: YES to QUIT, and A on PC SETTINGS
const int kCodeQuit = 0x62;
const int kCodePcSettings = 0x63;

// The main menu's fields at the front of CScreenMgr (src/frontend/screens/mainmenu.cpp SMainMenuView)
struct SMainMenuView
{
    void          *vtable;              // +0x00
    unsigned short cursor;              // +0x04 the row to start on (the low half of the int MainMenuNextPage reads)
    char           m_06[2];
    bool           disabled[5];         // +0x08 (`disabled` in screens/mainmenu.cpp: set = greyed; the flow clears all five)
    char           m_0D[3];
    int            state;               // +0x10 0 = the prompt box is up, 1 = the list runs
    CFeListPos     list;                // +0x14
    CMenuItem      items[5];            // +0x18
    const UChar   *help[5];             // +0x40
};

SMainMenuView *MainMenu() { return (SMainMenuView *)&g_screenMgr; }
int &OriginalRow() { return *(int *)((char *)&g_screenMgr + 4); }
bool &NoticeShown() { return *(bool *)((char *)&g_netSession + 0x9A55); }   // the NTSC / PAL notice was shown

// Always, except in test runs that drive the original's menu to compare with it (tools/porttest.py)
bool Merged()
{
    static const char *const s_classic = getenv("B3_CLASSIC_MENU");
    return !s_classic || !atoi(s_classic);
}

// The NTSC / PAL notice (text 0xF88) is shown once per Xbox Live session: UpdateMenu shows it on row 3 while the flag
// is clear (CNetSession clears it again, netsession.cpp). In the merged menu row 3 is DRIVER DETAILS, so the flag is
// held set while the merged menu is up and s_noticeDue says whether ONLINE still owes the notice.
bool s_noticeDue;
void HoldNotice()
{
    if (!NoticeShown()) {
        s_noticeDue = true;
        NoticeShown() = true;
    }
}
void ReleaseNotice()
{
    if (s_noticeDue) {
        NoticeShown() = false;
        s_noticeDue = false;
    }
}

// UTF-16 copies of the ASCII texts (the game's text is UTF-16)
void Widen(UChar *dst, size_t n, const char *src)
{
    size_t i = 0;
    for (; src[i] && i + 1 < n; i++)
        dst[i] = (unsigned char)src[i];
    dst[i] = 0;
}

// PrepareMainMenuPage's start (the same steps as SetCurrentScreen: the fade reset after CB3LoadingScreenPage, phase 2)
void StartScreen(void *screen)
{
    SetCurrentScreen(screen);
}

// Leaves the current screen through the fade (phase 3 keeps the selected label, as an accept; 4 slides everything out, as a back)
void LeaveScreen(int code, bool accept)
{
    g_frontEndShared.m_result = code;
    g_frontEndShared.m_pad = g_game.input.acceptPad;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = accept ? 3 : 4;
    if (accept)
        PlayFeStartSound();
    else
        PlayFeBackSound();
}

CMenuItem s_rows[MERGED_COUNT];
const UChar *s_help[MERGED_COUNT];
bool s_quitAsking;                      // the question of the QUIT row is on screen
bool s_pcSettings;                      // PC SETTINGS, opened from here, is on screen: the result codes are its own

// PrepareMainMenuPage with the merged rows: the same widgets, places and texts, XBOX LIVE left out, PC SETTINGS and QUIT added.
// `start`: the merged row to start on; -1 = the one of the original row in g_screenMgr+4.
void OpenMergedMainMenu(int start = -1)
{
    s_quitAsking = false;
    s_pcSettings = false;
    SMainMenuView *v = MainMenu();
    StartScreen(v);
    static const int kText[ROW_COUNT] = {0x340 / 4, 0x344 / 4, 0x348 / 4, 0x240 / 4, 0x34C / 4};
    static const int kHelp[ROW_COUNT] = {0x350 / 4, 0x354 / 4, 0x358 / 4, 0x35C / 4, 0x360 / 4};
    bool disabled[ROW_COUNT];
    for (int i = 0; i < ROW_COUNT; i++)
        disabled[i] = v->disabled[i];
    for (int i = 0; i < kMergedRows; i++) {
        int o = kMergedToOriginal[i];
        v->items[i].text = g_textBank->strings[kText[o]];
        v->items[i].disabled = disabled[o];
        v->items[i].isNew = false;
        v->help[i] = g_textBank->strings[kHelp[o]];
        s_rows[i] = v->items[i];
        s_help[i] = v->help[i];
    }
    static UChar s_pcHelp[64], s_quitHelp[32];
    Widen(s_pcHelp, 64, "CHANGE THE DISPLAY, GRAPHICS, AUDIO AND CONTROLS");
    Widen(s_quitHelp, 32, "RETURN TO THE DESKTOP");
    s_rows[MERGED_PC_SETTINGS].text = PcSettingsMenuLabel();
    s_help[MERGED_PC_SETTINGS] = s_pcHelp;
    s_rows[MERGED_QUIT].text = g_textBank->strings[TEXT_QUIT];
    s_help[MERGED_QUIT] = s_quitHelp;
    for (int i = MERGED_PC_SETTINGS; i < MERGED_COUNT; i++) {
        s_rows[i].disabled = false;
        s_rows[i].isNew = false;
    }
    // the row to start on: the merged index of the original row (XBOX LIVE's is MULTIPLAYER)
    int row = OriginalRow(), pos = 0;
    for (int i = 0; i < kMergedRows; i++)
        if (kMergedToOriginal[i] == row || (row == ROW_XBOX_LIVE && kMergedToOriginal[i] == ROW_MULTIPLAYER))
            pos = i;
    v->list.pos = (unsigned short)(start >= 0 ? start : pos);
    v->list.count = kShownRows;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->list, s_rows, false, 480.0f, false);
    g_widgetMgr.m_heading.SetText(4, g_textBank->strings[TEXT_SELECT_OPTION]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_helpBar.SetHelp((const CFeHelpText *)s_help, 80.0f, &v->list, 0);
    g_widgetMgr.m_prompts.Prepare(0x104, 3);
    g_widgetMgr.m_promptBar.Refresh();
    v->state = 1;
    g_frontEnd.StopMovieSound();
    g_musicPlayer.SetMode(1);
}

class CMpChoiceScreen : public CScreen
{
public:
    void Update();                       // the per-frame input (the front end's screen tick)
    void Release() {}                     // release: the widgets are released by CFrontEndShared::Reset

    void Open(int cursor);
    void Leave(int code, bool accept);

    CFeListPos m_list;                  // the cursor and row count
    CMenuItem m_items[CHOICE_COUNT];
    const UChar *m_help[CHOICE_COUNT];  // the help bar's texts, one per row (a CFeHelpText view, as the main menu's)
    int m_state;                        // 0 the notice box is up, 1 the list runs
};

CMpChoiceScreen s_choice;
bool s_choiceActive;                    // the choice is on screen or leaving: its result code comes next
UChar s_localLabel[8];

void CMpChoiceScreen::Open(int cursor)
{
    StartScreen(this);
    s_choiceActive = true;
    if (!s_localLabel[0])
        Widen(s_localLabel, 8, "LOCAL");
    m_list.pos = (unsigned short)(cursor == CHOICE_ONLINE ? CHOICE_ONLINE : CHOICE_LOCAL);
    m_list.count = CHOICE_COUNT;
    m_items[CHOICE_LOCAL].text = s_localLabel;
    m_items[CHOICE_ONLINE].text = g_textBank->strings[0x1C0];                // ONLINE
    for (int i = 0; i < CHOICE_COUNT; i++) {
        m_items[i].disabled = false;     // (set = greyed)
        m_items[i].isNew = false;
    }
    m_help[CHOICE_LOCAL] = g_textBank->strings[TEXT_HELP_MULTIPLAYER];       // RACE OR CRASH AGAINST ANOTHER PLAYER
    m_help[CHOICE_ONLINE] = g_textBank->strings[TEXT_HELP_ONLINE];      // PLAY BURNOUT 3 ONLINE
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, 480.0f, false);
    // the heading as the game's multiplayer screens draw it: style 0xE, whose left-hand logo FeTitleMenuNameId
    // 0xC8710 picks by the current screen (4 = MULTIPLAYER for g_screenMgr+0x2A08, 0x55BD98): asked as that screen
    void *self = g_frontEndShared.m_screen;
    g_frontEndShared.m_screen = (char *)&g_screenMgr + 0x2A08;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_SELECT_OPTION]);    // SELECT OPTION
    g_frontEndShared.m_screen = self;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_helpBar.SetHelp((const CFeHelpText *)m_help, 80.0f, &m_list, 0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);                            // Back / Select
    g_widgetMgr.m_promptBar.Refresh();
    m_state = 1;
    g_frontEnd.StopMovieSound();
    g_musicPlayer.SetMode(1);
}

void CMpChoiceScreen::Leave(int code, bool accept)
{
    LeaveScreen(code, accept);
}

// As the main menu's Update 0x782C0 / UpdateMenu 0x78160 and the SETTINGS menu's Update 0x852B0
void CMpChoiceScreen::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (m_state == 0) {
        // the notice box (CB3MainMenuPage::PollPrompt 0x780D0): dismissed -> on into the Xbox Live flow
        if (g_widgetMgr.m_messageBox.Poll(0, true) == 0)
            Leave(0, true);
        return;
    }
    if (g_game.input.MenuAccept(0)) {
        if (m_list.pos == CHOICE_ONLINE && s_noticeDue) {
            // XBOX LIVE's notice (UpdateMenu: text 0xF88 in prompt 2, style 15), shown once as on the original
            s_noticeDue = false;
            NoticeShown() = true;
            m_state = 0;
            FeSetPrompt(2, g_textBank->strings[TEXT_EUROPEAN_PLAYERS_WARNING], 15, false);
            return;
        }
        Leave(0, true);
        return;
    }
    if (g_game.input.MenuBack(0)) {
        Leave(kCodeBack, false);
        return;
    }
    if (g_game.input.MenuUp(0)) {
        if (m_list.pos != 0)
            m_list.pos--;
        return;
    }
    if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count)
        m_list.pos++;
}

} // namespace

bool PortMainMenuOpen(CScreenMgr *mgr)
{
    if (!Merged()) {
        ReleaseNotice();                // back to the game's own bookkeeping of the notice
        s_choiceActive = s_pcSettings = false;
        return PrepareMainMenuPage(mgr);
    }
    HoldNotice();
    int row = OriginalRow();
    if (row == ROW_MULTIPLAYER || row == ROW_XBOX_LIVE) {
        s_choice.Open(row == ROW_XBOX_LIVE ? CHOICE_ONLINE : CHOICE_LOCAL);   // back from the LOCAL / ONLINE flow
        return true;
    }
    s_choiceActive = false;
    OpenMergedMainMenu();
    return true;
}

bool PortMainMenuUpdate()
{
    SMainMenuView *v = MainMenu();
    if (!Merged() || g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return false;
    if (s_quitAsking) {
        int answer = g_game.input.MenuBack(0) ? ANSWER_NO : g_widgetMgr.m_messageBox.Poll(0, true);
        if (answer == ANSWER_NONE)
            return true;
        s_quitAsking = false;
        g_widgetMgr.m_messageBox.DoRelease();
        if (answer == ANSWER_YES) {
            LeaveScreen(kCodeQuit, true);
        } else {
            g_widgetMgr.m_prompts.Prepare(0x104, 3);        // the menu's own button hints again
            PlayFeBackSound();
        }
        return true;
    }
    if (v->state != 1 || v->list.pos < MERGED_PC_SETTINGS || !g_game.input.MenuAccept(0))
        return false;
    if (v->list.pos == MERGED_PC_SETTINGS) {
        LeaveScreen(kCodePcSettings, true);
        return true;
    }
    s_quitAsking = true;
    FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_QUIT], ANSWER_NO, false);
    return true;
}

bool PortMainMenuResult(int code)
{
    if (s_pcSettings) {
        if (!PcSettingsResult(code) && code == kPcSettingsDone)     // (else a page change)
            OpenMergedMainMenu(MERGED_PC_SETTINGS);
        return true;
    }
    if (code == kCodePcSettings) {
        s_pcSettings = true;
        PcSettingsEnter(false);
        return true;
    }
    if (code == kCodeQuit) {
        fprintf(stderr, "deburn3: QUIT chosen in the main menu\n");
        PortExitRun(0);
    }
    if (s_choiceActive) {
        s_choiceActive = false;
        if (code == kCodeBack) {
            OriginalRow() = ROW_MULTIPLAYER;            // the main menu again, MULTIPLAYER selected
            HoldNotice();
            OpenMergedMainMenu();
            return true;
        }
        if (code == 0) {
            OriginalRow() = s_choice.m_list.pos == CHOICE_ONLINE ? ROW_XBOX_LIVE : ROW_MULTIPLAYER;
            ReleaseNotice();                            // LOCAL: the flag as the game left it (ONLINE showed it)
        }
        return false;
    }
    if (!Merged() || code != 0)
        return false;
    // the merged main menu: UpdateMenu stored the merged row
    int pos = OriginalRow();
    if (pos < 0 || pos >= kMergedRows)
        return false;
    int row = kMergedToOriginal[pos];
    if (row == ROW_MULTIPLAYER) {
        s_choice.Open(CHOICE_LOCAL);
        return true;
    }
    OriginalRow() = row;
    ReleaseNotice();                                    // leaving for another flow: the flag as the game left it
    return false;
}

void *PortMpChoiceScreen() { return &s_choice; }
unsigned short *PortMpChoiceCursor() { return &s_choice.m_list.pos; }
