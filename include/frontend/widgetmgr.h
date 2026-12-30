// The front end's widgets: the building blocks (menus, text boxes, panels, prompts) that the menu screens put
// together. g_widgetMgr (0x0054FF30, built by 0x000603A0) holds one instance of every widget class
// (CWidgetMgr, further down). The sizes
// come from the distances between the members, so a class may really be a little smaller.
#ifndef FRONTEND_WIDGETMGR_H
#define FRONTEND_WIDGETMGR_H

#include "cg1/gtcamera.h"
#include "frontend/feheap.h"            // CFeWidget, the base class
#include "frontend/rewardtext.h"
#include "frontend/eventsummary.h"
#include "frontend/scrolltext.h"
#include "frontend/resultheading.h"
#include "frontend/helpbar.h"
#include "frontend/voptionsselect.h"
#include "frontend/satnav.h"
#include "frontend/carousel.h"
#include "frontend/vlist.h"
#include "frontend/chatdisplay.h"
#include "frontend/tip.h"
#include "frontend/buddydisplay.h"
#include "frontend/trackselector.h"
#include "frontend/totalwins.h"
#include "frontend/replaysymbol.h"
#include "frontend/onscreenkeyboard.h"
#include "frontend/postevent.h"
#include "frontend/pictures.h"
#include "frontend/carstatbars.h"
#include "frontend/controllerremoved.h"
#include "frontend/carview.h"
#include "frontend/crashtally.h"
#include "frontend/medalprogress.h"
#include "frontend/scrollbar.h"
#include "frontend/felist.h"            // CFeListPos, CMenuItem
#include "frontend/textboxparams.h"
#include "frontend/fegrid.h"

// Every widget has two virtual functions: UpdateFrame, called each frame, and Release, which frees its sprites. The larger
// widgets have their own headers (included above).
#define DECLARE_WIDGET_METHODS public:     void UpdateFrame(int arg);     void Release();

// The kinds of CB3ProfileMessageBoxComponent (the second argument of Open).
enum
{
    PROFILEBOX_TEXT           = 0,      // only the text, no answers
    PROFILEBOX_YES_NO         = 1,
    PROFILEBOX_CONTINUE       = 2,
    PROFILEBOX_CONTINUE_RETRY = 3,
    PROFILEBOX_LOAD_NEW       = 4,      // load a profile, or make a new one
    PROFILEBOX_PROFILE_MENU   = 5,      // load, save, autosave, new; without a text
    PROFILEBOX_SAVE_SLOTS     = 6
};

// What its GetAnswer returns.
enum
{
    PROFILEANSWER_YES      = 0,
    PROFILEANSWER_NO       = 1,
    PROFILEANSWER_CONTINUE = 2,
    PROFILEANSWER_RETRY    = 3,
    PROFILEANSWER_LOAD     = 4,
    PROFILEANSWER_NEW      = 5,         // of PROFILEBOX_LOAD_NEW
    PROFILEANSWER_SAVE     = 6,
    PROFILEANSWER_AUTOSAVE = 7,
    PROFILEANSWER_MENU_NEW = 8,         // "new" of PROFILEBOX_PROFILE_MENU
    PROFILEANSWER_SLOT_1   = 9,
    PROFILEANSWER_SLOT_2   = 10,
    PROFILEANSWER_SLOT_3   = 11,
    PROFILEANSWER_BACK     = 12,
    PROFILEANSWER_NONE     = 13         // nothing chosen yet
};

// The kinds of the smaller CB3MessageBoxComponent (SetPrompt, FeSetPrompt), after g_promptButtons.
enum
{
    MSGBOX_TEXT           = 0,          // only the text, no answers
    MSGBOX_TEXT_USUAL_PANEL = 1,        // the same on a panel with the usual corners, without FEPANEL_OTHER_TEX; no caller with it found
    MSGBOX_OK             = 2,
    MSGBOX_CANCEL         = 3,
    MSGBOX_OK_CANCEL      = 4,
    MSGBOX_RETRY_CANCEL   = 5,
    MSGBOX_RETRY_CONTINUE = 6,
    MSGBOX_YES_NO         = 7,
    MSGBOX_LANGUAGES      = 8,          // the answers are icons, one for each language
    MSGBOX_CUSTOM         = 9           // two answers with texts of the caller
};

// What its Poll returns; also the answer that is under the cursor at first (SetPrompt's `answer`).
enum
{
    ANSWER_OK             = 0,
    ANSWER_CANCEL         = 1,
    ANSWER_RETRY          = 2,
    ANSWER_CONTINUE       = 3,
    ANSWER_YES            = 4,
    ANSWER_NO             = 5,
    ANSWER_FIRST_LANGUAGE = 6,          // to 8
    ANSWER_CUSTOM_1       = 13,
    ANSWER_CUSTOM_2       = 14,
    ANSWER_NONE           = 15          // nothing chosen yet
};

// The button prompts at the bottom of the screen: the bits of CB3PromptsComponent::Prepare's 64-bit mask, named after their
// texts. The bits from 0x80000000 on are #defines: as an enumerator that one would be negative, and give another mask, and the
// others do not fit. 0x200 and 0x400000 have no name: both show "CHANGE VOICE OUTPUT" (CreateTalkPrompt, widgets/prompts.cpp).
enum
{
    HINT_BACK              = 0x1,
    HINT_CANCEL            = 0x2,
    HINT_SELECT            = 0x4,
    HINT_CONFIRM           = 0x8,
    HINT_CONTINUE          = 0x10,
    HINT_PROFILE           = 0x20,
    HINT_FRIENDS           = 0x40,
    HINT_RESUME            = 0x80,
    HINT_CHANGE            = 0x100,     // the direction pad; its arrows are the second argument, PADARROW_
    HINT_START_GAME        = 0x400,
    HINT_YES               = 0x800,
    HINT_NO                = 0x1000,
    HINT_RETRY             = 0x2000,    // with the button of "select"
    HINT_OK                = 0x4000,
    HINT_BACK_RETRY        = 0x8000,    // "retry" with the button of "back"
    HINT_DELETE            = 0x10000,
    HINT_QUIT              = 0x20000,
    HINT_REPLAY            = 0x40000,
    HINT_WINNING_REPLAY    = 0x80000,
    HINT_LEAVE_GAME        = 0x100000,
    HINT_CONTINUE_TO_LOBBY = 0x200000,
    HINT_QUIT_TO_LOBBY     = 0x800000,
    HINT_SIGN_OUT          = 0x1000000,
    HINT_SWITCH_TEAMS      = 0x2000000,
    HINT_COLOUR            = 0x4000000,
    HINT_PLAYS_IN_ORDER    = 0x8000000,     // the order that is set now: "play tracks sequentially"; the button changes it
    HINT_PLAYS_RANDOMLY    = 0x10000000,    // "play tracks randomly"
    HINT_NEXT_SOUNDTRACK   = 0x20000000,
    HINT_CLOSE             = 0x40000000
};
#define HINT_CHANGE_NAMES   0x80000000
#define HINT_APPEAR_OFFLINE 0x100000000ui64
#define HINT_APPEAR_ONLINE  0x200000000ui64
#define HINT_SEARCH         0x400000000ui64
#define HINT_DRIVER_DETAILS 0x800000000ui64
#define HINT_OPTIONS        0x1000000000ui64
#define HINT_CHAT           0x2000000000ui64
#define HINT_CREATE_GAME    0x4000000000ui64    // the button of "select", as the next two
#define HINT_NEXT_ROUND     0x8000000000ui64
#define HINT_OPTIMATCH      0x10000000000ui64

// All the prompts of B and all those of A: a screen that shows none of them does not answer the button.
#define HINTS_ON_B (HINT_BACK | HINT_CANCEL | HINT_NO | HINT_BACK_RETRY | HINT_QUIT | HINT_REPLAY | HINT_WINNING_REPLAY | \
                    HINT_LEAVE_GAME | HINT_QUIT_TO_LOBBY | HINT_SIGN_OUT | HINT_CLOSE)
#define HINTS_ON_A (HINT_SELECT | HINT_CONFIRM | HINT_CONTINUE | HINT_YES | HINT_RETRY | HINT_OK | HINT_CONTINUE_TO_LOBBY | \
                    HINT_CREATE_GAME | HINT_NEXT_ROUND | HINT_OPTIMATCH)

// Which arrows of the direction pad light up beside HINT_CHANGE.
enum
{
    PADARROW_UP         = 1,
    PADARROW_DOWN       = 2,
    PADARROW_LEFT       = 4,
    PADARROW_RIGHT      = 8,
    PADARROW_UP_DOWN    = 3,
    PADARROW_LEFT_RIGHT = 0xC,
    PADARROW_ALL        = 0xF
};

// The styles of the heading (m_style): what stands beside the title.
enum
{
    HEADING_GOLD         = 0,           // a medal, which comes in with its sound
    HEADING_SILVER       = 1,
    HEADING_BRONZE       = 2,
    HEADING_MEDAL_LATER  = 3,           // nothing yet; ShowMedal brings the medal
    HEADING_WIDE_PICTURE = 4,
    HEADING_PLAIN        = 5,           // nothing
    HEADING_ICON_1       = 6,           // 6 to 9: one of four pictures
    HEADING_ICON_2       = 7,
    HEADING_ICON_3       = 8,
    HEADING_ICON_4       = 9,
    HEADING_DRAW         = 10,          // who has won
    HEADING_PLAYER1_WINS = 11,          // online: the player at this console
    HEADING_PLAYER2_WINS = 12,
    HEADING_WINNER_LATER = 13,          // not known yet; ShowWinnerCaption changes it to one of the three before
    HEADING_MENU         = 14           // the name of the menu that the screen belongs to
};

// The title at the top of a screen.
class CB3HeadingComponent : public CFeWidget       // size <= 0x2c
{
    DECLARE_WIDGET_METHODS
public:
    bool SetText(int style, const unsigned short *text);   // 0xC9240 (this ECX, style EAX; returns true)
    void ShowMedal(int medal, int textId);                  // 0xC8BF0 (this=EBX, ret 8)

    struct CFeSpriteDef *m_text;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_backdrop;          // +0x10
    struct CFeSpriteDef *m_icon;          // +0x14 (layer + 2)
    struct CFeSpriteDef *m_textNode;          // +0x18 its rectangle cuts the title off; it moves, the title does not
    float                m_slideTime;         // +0x1C covering and uncovering the title for a new text, 0 to 0.4 (-1 = not now)
    const unsigned short *m_newText;          // +0x20 the title to change to, or 0
    short                m_newTextId;         // +0x24 the same as a text id (0xF90 = none)
    signed char          m_style;             // +0x26 the style, or the medal / the winner shown later
    bool                 m_medalToPlace;      // +0x27 the medal still has the sprite it rolls in with
    bool                 m_medalRolling;      // +0x28 a medal comes in with the new title
    char                 m_pad29[3];
};

// 0xC8F10 (heading.cpp; widget and style on the stack, ret 8, returns true): sets the title
// widget's style up and activates it.
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int style);

// The panel along the bottom of the screen, behind the button prompts (widgets/bottompanel.cpp). It has no prompts of its
// own: those are CB3PromptsComponent.
class CB3PromptBarComponent : public CFeWidget       // size <= 0x1c
{
    DECLARE_WIDGET_METHODS
public:
    bool Refresh();                                         // 0xD3AF0 (this EDI; returns true)

    struct CFeSpriteDef *m_upperPanel;          // +0x0C
    struct CFeSpriteDef *m_upperPanelCopy;          // +0x10 (layer + 1)
    struct CFeSpriteDef *m_lowerPanel;          // +0x14 (layer + 1)
    struct CFeSpriteDef *m_root;          // +0x18 root node
};

// A table (a CFeGrid) with a panel or a bar per line behind it, and on request two arrows at its right that say that it
// can be scrolled (g_widgetMgr+0x49D0 = 0x554900; widgets/table.cpp).
class CB3TableComponent : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    // `grid`, here and below, is a CFeGrid (frontend/fegrid.h) or an STable (frontend/online/onlinetable.h): the same record,
    // declared twice.
    // 0xECA20 (this and four pointers on the stack, ret 0x14)
    bool PrepareSplitBackground(const CVec2 *anchorArg, const CVec2 *pivotArg, const CVec2 *sizeArg, const void *grid);
    // 0xECB60 (this and five arguments on the stack, arrows=EAX, sizeArg=ECX, ret 0x18); returns true. The parameters must
    // stay in this order.
    bool PrepareRowBackgrounds(const CVec2 *anchorArg, const CVec2 *sizeArg, int arrows, const CVec2 *pivotArg, bool fromFirst,
                               const void *grid, struct CFeSpriteDef **bars);
    void FitToText();                  // 0xED6C0 (this on the stack, ret 4)
    enum                                // SetArrows: which arrows are bright
    {
        ARROWS_BOTH = 0,
        ARROWS_UP   = 1,
        ARROWS_DOWN = 2
    };
    // 0xED8A0 (thiscall, ret 4): lights the arrows while g_feArrowsEnabled is set.
    void SetArrows(int which);
    void DoRelease();                  // 0xED140 (this ECX)
    // 0xECE60 (this and five arguments on the stack, grid=EAX, ret 0x18): a panel behind line 0, a bar behind every other.
    // `rows` has no effect.
    bool OpenHeadingAndBars(const void *grid, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int rows, struct CFeSpriteDef **sprites);
    // 0xED090 (this=EDI, panel=CL, five on the stack, ret 0x14)
    bool Prepare(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *grid, bool panelFitsText);

    enum                                // m_flags
    {
        PANEL           = 1,            // one panel behind the whole table (also set with BARS, where there is none)
        PANEL_FITS_TEXT = 2,            // which has the size of the text
        HEADING_STRIP   = 4,            // a strip behind line 0
        BARS            = 8,            // a bar behind every line
        BARS_FROM_FIRST = 0x10          // from line 0 on (else from line 1)
    };

    struct CFeSpriteDef *m_text;        // +0x0C draws the table (layer + 1)
    struct CFeSpriteDef *m_panel;       // +0x10
    struct CFeSpriteDef *m_headingStrip;    // +0x14 (PrepareSplitBackground)
    struct CFeSpriteDef **m_bars;       // +0x18
    struct CFeSpriteDef *m_headingPanel;    // +0x1C (OpenHeadingAndBars), or 0
    struct CFeGrid      *m_table;       // +0x20 with bars only
    char                 m_pad24[0x30 - 0x24];
    unsigned int         m_flags;       // +0x30
    struct CFeSpriteDef *m_arrow0;      // +0x34
    struct CFeSpriteDef *m_arrow1;      // +0x38
    int                  m_pad3C;
};

// The box for a code of four characters (g_widgetMgr+0x7634, the last widget): a panel and a text ("****" while it is laid
// out, then blanks). Size unknown (>= 0x24).
class CB3PassCodeComponent : public CFeWidget
{
    DECLARE_WIDGET_METHODS
public:
    bool Init();                        // 0xD06F0 (this EDI)

    struct Text { unsigned short c[5]; };   // four characters and a terminator
    Text                    m_text;     // +0x0C
    struct CFeSpriteDef    *m_panel;    // +0x18
    int                     m_numTyped;
    struct CFeSpriteDef    *m_textSprite;   // +0x20
    char                    m_pad24[4];
};

// The background behind the menus, which also fades the picture in and out.
class CB3BackgroundComponent : public CFeWidget       // size <= 0x70
{
    DECLARE_WIDGET_METHODS
public:
    // Open's `mode`, m_style: what is behind the screen.
    enum
    {
        STYLE_DARK_MOVIE    = 0,        // the menu movie, darkened
        STYLE_MOVIE         = 1,        // the same movie clear
        STYLE_FULL_MOVIE    = 2,        // the open movie over the full screen
        STYLE_BLACK         = 3,
        STYLE_PATTERN       = 4,        // the tiled picture and the fine pattern alone
        STYLE_STILL_PICTURE = 5,
        STYLE_LOADING_SCREEN = 6,       // black too; the loading screen sets it itself (screens/loadingscreen.cpp)
        STYLE_NOTHING       = 7,
        STYLE_LOADING       = 8,        // as STYLE_PATTERN while the game loads (g_frontEndShared.m_loading), else nothing
        STYLE_DARK_MIDDLE   = 9,        // the bars and a dark middle, full while the game loads
        STYLE_FADING_MOVIE  = 10,       // the open movie, which darkens at m_fadeTime
        STYLE_BARS          = 11        // the bars only; the car is drawn between them
    };

    void Init();                                            // 0xB95B0 (this EAX; src/frontend/widgets/rewardtext.cpp)
    bool Open(int mode);                                    // 0xB9620 (this on the stack)
    void BeginOpen(char style);                             // inline, frontend/backgroundstart.h
    void Close();                                           // 0xBA990 (this EAX)
    void FadeTo(float target);                              // 0xB9D10 (this ESI)
    void Start(int mode);                                   // 0xB9C30 (this ESI)
    void LayPattern();                                          // 0xBA100 (this ESI)
    void FadePatternTo(float alpha);                              // 0xBA1C0 (this ESI, alpha on the stack, ret 4)

    // The screens read and write these directly.
    char   m_pad0C[0x10 - 0x0c];
    CVec4  m_movieColour;               // +0x10
    struct CFeSpriteDef *m_picture;     // +0x20 the movie, the still picture or a black rectangle
    struct CFeSpriteDef *m_borders[5];  // +0x24 top bar, its edge, the edge of the bottom bar, bottom bar, middle
    struct CFeSpriteDef *m_pattern[5];  // +0x38 the pattern over them, in the same order
    struct CFeSpriteDef *m_extraSprites[4];       // +0x4C (nothing makes them; Close frees them)
    float  m_fade;                      // +0x5C
    float  m_fadeTime;                  // +0x60
    bool   m_loadingShown;                        // +0x64
    bool   m_movieBoxPending;                        // +0x65
    bool   m_movieLoaded;                        // +0x66
    bool   m_movieStarted;                        // +0x67
    bool   m_68;                        // +0x68 only cleared, when the background opens; no reader found
    char   m_style;                     // +0x69 STYLE_
    char   m_pad6A[6];
};

// A caption that follows a list's position: shows the text of the selected entry
// (g_widgetMgr+0xCE8).
class CB3ItemNameComponent : public CFeWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
public:
    // An entry of the list; the layout of a CMenuItem, of which only the text is read.
    struct Entry                        // 8 bytes
    {
        const unsigned short *text;
        int                   m_pad04;
    };

    const CFeListPos   *m_list;         // +0x0C
    const Entry        *m_entries;      // +0x10
    struct CFeSpriteDef *m_sprite;      // +0x14
    int                 m_shown;        // +0x18 the position shown
    int                 m_pad1C;
};

// CB3PostEventComponent (size 0x208): include/frontend/postevent.h

// A message from another player, with its sender and date (screen CB3OnlineReadMailMenuPage).
class CB3BuddyReadMailComponent : public CFeWidget       // size <= 0x50
{
    DECLARE_WIDGET_METHODS
public:
    // 0xBC4F0 (this=EDI, ret 0xC; the three arguments are strings in g_menuFlow).
    bool Prepare(const char *sender, const char *date, const char *message);
    unsigned short      *m_sender;      // +0x0C
    unsigned short      *m_date;        // +0x10
    unsigned short      *m_message;     // +0x14
    CVec2                m_position;    // +0x18 of the panel
    CVec2                m_pivot;       // +0x20
    CVec2                m_size;        // +0x28
    struct CFeSpriteDef *m_panel;       // +0x30
    struct CFeSpriteDef *m_items[5];    // +0x34 (layer + 1)
    struct CFeSpriteDef *m_root;        // +0x48
    int                  m_pad4C;
};

// What stands on the title screen: the logo, the makers' lines and the blinking prompt.
class CB3TitleScreenComponent : public CFeWidget       // size <= 0x30
{
    DECLARE_WIDGET_METHODS
public:
    void PlacePrompt(float t);           // 0xEEF50 (this=EAX, t on the stack, ret 4)
    bool Prepare();                  // 0xEE710 (this=EBX; returns true)
    struct CFeSpriteDef *m_root;       // +0x0C the parent of all the sprites
    struct CFeSpriteDef *m_promptClip;       // +0x10 under it: a node whose rectangle clips the prompt (layer + 1)
    struct CFeSpriteDef *m_criterionText;          // +0x14
    struct CFeSpriteDef *m_eaText;          // +0x18
    struct CFeSpriteDef *m_promptText;          // +0x1C (layer + 1)
    struct CFeSpriteDef *m_bottomTextLeft;          // +0x20
    struct CFeSpriteDef *m_bottomTextRight;          // +0x24
    struct CFeSpriteDef *m_logo;          // +0x28
    float                m_openTime;    // +0x2C g_audioTime when the screen was opened
};

// The credits that scroll up over the last movie.
class CB3CreditsComponent : public CFeWidget       // size <= 0xb4
{
    DECLARE_WIDGET_METHODS
public:
    bool IsDone();                                          // 0xC3C70 (this EAX)
    void NextSprite();                  // 0xC3CA0 (this=ESI): the next of the 32 cached sprites, allocated on first use
    void UpdateScroll(int arg);           // 0xC36F0 (this=EAX, arg on the stack, ret 4)
    // 0xC3370 (this=ECX, atFourthLine=AL) resets and registers the widget's root node;
    // 0xC3E90 (this=EBX, style=EAX, id on the stack, ret 4) lays out the next cached sprite.
    bool Prepare(bool atFourthLine);
    struct CGt2dFrame *AddLine(unsigned short style, int id);

    enum                                // m_state
    {
        STATE_SCROLL = 0,
        STATE_HOLD   = 1,               // the last lines stand still
        STATE_FADE   = 2,
        STATE_END    = 3
    };
    struct CFeSpriteDef *m_sprites[32]; // +0x0C used in turn, one per line
    struct CFeSpriteDef *m_current;     // +0x8C the newest line
    struct CGt2dFrame   *m_root;        // +0x90 the parent of the lines: cuts them off at the edges, does not move
    int                  m_nextLine;    // +0x94 the next line of the table, -1 = no more
    unsigned int         m_counter;     // +0x98 lines so far
    float                m_lineTime;    // +0x9C seconds until the next line
    float                m_endTime;     // +0xA0 the clock of the end, -1 = not running
    float                m_speed;       // +0xA4 pixels per second
    float                m_targetSpeed; // +0xA8 the speed it changes to
    int                  m_state;       // +0xAC STATE_
    char                 m_padB0[4];
};
void __stdcall AddNextCreditsLine(CB3CreditsComponent *w);            // 0xC3D00 (this on the stack, ret 4)

// The records and trophies: a list of categories on the left, and on the right the page of the chosen one (the five best of a
// track or crash junction, or the five targets of a trophy). widgets/recordlist.cpp.
class CB3TabbedDisplayComponent : public CFeWidget       // size <= 0x1c8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xE9DA0 (this and six arguments on the stack, ret 0x1C): (re)builds the widget; returns true.
    bool Setup(int mode, int idLow, int idHigh, int selected, int useHeap, int fitPanel);
    enum                                // Setup's `mode` and m_mode
    {
        LIST_TRACK_RECORDS = 0,         // four rows: lap times, takedowns, drift, oncoming
        LIST_CRASH_RECORDS = 1,         // of a crash junction
        LIST_TEAM_RECORDS  = 2,         // its Team Crush records
        LIST_TROPHIES      = 3,
        LIST_NEW_TROPHIES  = 4          // after an event: begins at the first target that was just met
    };
    void Init();                        // 0xE9D20 (this=EAX): registers the widget (2 layers), clears its lists
    void Select(int index);            // 0xEAA10 (this=EDI, index on the stack, ret 4): clamps and highlights
    void SelectPrev();                  // 0xEA950 (this=EAX): one up, with the VERTICAL cue
    void SelectNext();                  // 0xEA9B0 (this=EAX): one down, with the VERTICAL cue
    void BuildPage(int cur);         // 0xEAC60 (this=ESI, cur on the stack, ret 4)

    // The three sprites of a row of the page on the right. A target has an icon and its text in `text`; `label` is only
    // used by the tables.
    struct SRow { struct CFeSpriteDef *icon, *text, *label; };

private:
    char                 m_pad0C[0x10 - 0x0C];
public:
    int                  m_id[2];           // +0x10 the CgsID of the track or crash event in two halves
private:
    char                 m_pad18[0x30 - 0x18];
public:
    struct CFeSpriteDef *m_panel;           // +0x30 on the right
    struct CFeSpriteDef *m_bars[6];         // +0x34 one bar per row
    struct CFeSpriteDef *m_sideLines[2];    // +0x4C along the panel's left edge
    struct CFeSpriteDef *m_acrossLine;      // +0x54 across to the panel's right edge
    int                  m_numSideLines;    // +0x58
    struct CFeSpriteDef *m_titleStrip;      // +0x5C under the column titles
    int                  m_numRows;         // +0x60
    int                  m_selected;        // +0x64
    struct CFeSpriteDef *m_labels[6];       // +0x68 one per row
    SRow                 m_page[6];         // +0x80
    int                  m_mode;            // +0xC8 see Setup
    unsigned short     (*m_cellTexts)[16];  // +0xCC in the front end's string buffer
    struct CGt2dFrame   *m_root;            // +0xD0
    struct CGt2dFrame   *m_trophyRoot;      // +0xD4 mode 4: of the trophy, the part that pulses
    struct CGt2dFrame   *m_iconNodes[5];    // +0xD8 mode 4: a node for each target's icon
    struct CGt2dFrame   *m_textNodes[5];    // +0xEC and text
    float                m_pulseTime;       // +0x100 -1 = no pulse
    int                  m_lineMode;        // +0x104 the mode again, for the lines
    int                  m_fitPanel;        // +0x108 the panel is as high as the rows
    bool                 m_10C;             // +0x10C set by Setup, no reader known
    char                 m_newTarget;       // +0x10D the target that pulses, -1 = none left
    unsigned short       m_fittedNames[5][2][9];    // +0x10E written by FeFitText
private:
    char                 m_pad1C2[0x1c8 - 0x1c2];
};
typedef char CheckSize_CB3TabbedDisplayComponent[sizeof(CB3TabbedDisplayComponent) == 0x1c8 ? 1 : -1];

// The turning globe of the World Tour, which moves from one region to the next.
class CB3GlobeComponent : public CFeWidget       // size <= 0xc0
{
    DECLARE_WIDGET_METHODS
public:
    bool Show();                        // 0xC6690 (this ESI)
    bool Prepare(int sel);            // 0xC5B20 (this EBX, sel on the stack, ret 4; returns true)
    // 0xC7C20 (this=ECX, target=EDX): starts a
    // transition from m_region to `target`, the direction/step code goes to m_state.
    void __fastcall TurnTo(int target);

    enum                                // m_state
    {
        STATE_ARRIVE       = 0,         // the globe and the strip fade in
        STATE_ARRIVED      = 1,         // for one frame
        STATE_CHOOSE       = 2,         // the player chooses a region
        STATE_TURN_FORWARD = 3,         // to the next region
        STATE_TURN_BACK    = 4,
        STATE_ZOOM_IN      = 5,         // towards the chosen region
        STATE_ZOOM_NEAR    = 6,         // the same, near enough for the map of the region to open
        STATE_ZOOMED       = 7,         // the globe is gone, the map has taken over
        STATE_SPIN         = 8          // turns on its own, to the side; not on the map screen
    };
private:
    char m_pad0C[0x10 - 0x0C];
public:
    CVec4 m_globePos;                   // +0x10 where the globe stands
    struct CFeSpriteDef *m_sprite;      // +0x20 the globe
private:
    char m_pad24[0x30 - 0x24];
public:
    struct CFeSpriteDef *m_strip[9];    // +0x30 the strip at the bottom: its bar, then icon, tick, "n/" and total twice
                                        //       (the region's, all regions')
    int   m_state;                      // +0x54
    int   m_region;                     // +0x58
    int   m_targetRegion;               // +0x5C
    float m_stateTime;                  // +0x60
    float m_spinAngle;                  // +0x64
private:
    char m_pad68[0x6c - 0x68];
public:
    float m_stripTime;                  // +0x6C the strip's own clock (it fades in while below 0.25)
    int   m_regionGolds[3];          // +0x70 events and junctions finished with gold, per region
    int   m_regionTotal[3];             // +0x7C all of them, per region
    int   m_golds;                   // +0x88 the same for the whole world; Prepare counts it anew for each region
    int   m_total;                      // +0x8C
    unsigned short m_regionGoldsText[6];     // +0x90 "n/"
    unsigned short m_regionTotalText[6];        // +0x9C
    unsigned short m_goldsText[6];           // +0xA8 "n/"
    unsigned short m_totalText[6];              // +0xB4
};
typedef char CheckSize_CB3GlobeComponent[sizeof(CB3GlobeComponent) == 0xc0 ? 1 : -1];

// The larger message box, with up to five answers; also the list of the three save slots (widgets/profilemessagebox.cpp). Most
// questions of the menus use the smaller CB3MessageBoxComponent below.
class CB3ProfileMessageBoxComponent : public CFeWidget       // size <= 0x5e0
{
    DECLARE_WIDGET_METHODS
public:
    // 0xD0890 (this=EBX, flag=CL, four on the stack, ret 0x10): lays out a text message box; returns true.
    bool Open(bool flag, int mode, const unsigned short *text, int sel, bool otherTexture);
    // 0xD1660 (this=EDI, two stack arguments, ret 8): polls the message box; returns the choice.
    int  GetAnswer(int pad, bool accept);
    void ShowSaveSlot(int pos);                               // 0xD2020 (this=ECX, pos=EAX): the message / statistics box of save slot `pos`
    // 0xD0860 (this=EBX, textId=EDX, the rest on the stack, ret 0x10): Open with a text-bank string.
    void OpenTextId(int textId, int mode, int sel, bool flag, bool otherTexture);
    // 0xD1830 (this=EAX, selected=DL, index=EDI, x on the stack, ret 4): lays out the label of item `index`.
    void LayoutLabel(bool selected, int index, float x);
    // 0xD1930 (this=EAX, t on the stack, ret 4): closes the bar's two arrows t (0..1) of the way around the chosen label.
    void MoveBar(float t);
    // 0xD19F0 (this on the stack, sel=EAX, ret 4): fills the item table for the box mode; returns the item count.
    int  FillItems(unsigned sel);
    // 0xD1E10 (this=EDI, text=ECX, hidden CVec2 return slot and n on the stack, ret 8):
    // returns the size of the panel for the text and n items, and sets m_itemsTop.
    CVec2 PanelSize(const unsigned short *text, int n);

    enum                                        // the items of each kind of box from the top, as FillItems makes them
    {
        ITEM_YES = 0, ITEM_NO = 1,                                                  // PROFILEBOX_YES_NO
        ITEM_CONTINUE = 0, ITEM_RETRY = 1,                                          // _CONTINUE (the first only), _CONTINUE_RETRY
        ITEM_LOAD = 0, ITEM_NEW = 1,                                                // _LOAD_NEW
        ITEM_MENU_LOAD = 0, ITEM_MENU_SAVE = 1, ITEM_MENU_AUTOSAVE = 2, ITEM_MENU_NEW = 3,      // _PROFILE_MENU
        ITEM_SLOT_1 = 0, ITEM_SLOT_2 = 1, ITEM_SLOT_3 = 2                           // _SAVE_SLOTS
    };
    CFeListPos            m_list;               // +0x0C the item under the cursor, the number of items
    CMenuItem             m_items[5];           // +0x10
    struct CFeSpriteDef  *m_labels[5];          // +0x38
    struct CFeSpriteDef  *m_bar;                // +0x4C
    int                   m_shownItem;          // +0x50 the item shown as selected (-1 = none)
    char                  m_pad54[0x64 - 0x54];
    float                 m_pulseTime;          // +0x64 of the selected label (-1 = none)
    int                   m_saveSlot;           // +0x68
    bool                  m_showGreyed;         // +0x6C
    CFeTextBoxParams      m_textParams;         // +0x70
    struct CFeSpriteDef  *m_panel;              // +0x88
    struct CFeSpriteDef  *m_text;               // +0x8C
    char                  m_mode;               // +0x90 PROFILEBOX_
    unsigned short        m_slotNames[3][16];   // +0x92
    float                 m_itemsTop;           // +0xF4 where the items begin, from the top of the panel
    CFeGrid               m_grid;               // +0xF8 the statistics of a save slot: five rows of a label and a value
    CFeGridMetric         m_rowMetrics[5];      // +0x118
    CFeGridMetric         m_colMetrics[2];      // +0x154
    CFeGridCell           m_gridCells[5][2];    // +0x16C [row][label / value]
    CFeStyledCell         m_cells[2][5];        // +0x1F0 [label / value][row]
    char                  m_pad510[4];
    const unsigned short *m_labelTexts[5];      // +0x514
    const unsigned short *m_valueTexts[5];      // +0x528
    unsigned short        m_dateText[20];       // +0x53C
    unsigned short        m_timeText[20];       // +0x564
    unsigned short        m_eventsText[20];     // +0x58C
    unsigned short        m_medalsText[20];     // +0x5B4
    unsigned short       *m_textBuffer;         // +0x5DC
};

// A text with a panel behind it.
class CB3TextComponent : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    // 0xEDA80: builds the text (ShowText)
    // and a panel sprite behind it (this=EDI, flags=EAX, eleven arguments on the stack, ret 0x2C).
    bool ShowPanelText(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                    const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                    int text, float height, bool wrap, float wrapWidth, int boxFlags, int withEffects);
    // 0xEDAF0 (this on the stack, wrap=AL, text=ECX, wrapWidth=XMM6, five more on the stack, ret 0x18).
    // wrapWidth and boxFlags are for SetupTextBox, so only used with `wrap`. wrapWidth must stay before the last two, and
    // text after textPos/textPivot.
    bool ShowText(bool wrap, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                    float height, float wrapWidth, int boxFlags, int withEffects);
    // The same two functions for the online screens, where the game has them inlined (frontend/textpanel.h).
    inline bool ShowTextPanel(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                              const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                              int text, float height, bool wrap, const float &wrapWidth, int boxFlags, int withEffects);
    inline bool BuildText(bool wrap, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                          float height, const float &wrapWidth, int boxFlags, int withEffects);
    // Release 0xEDD80 where the game has it inlined (frees the text and panel sprites), frontend/textpanel.h.
    inline void ReleaseInline();
    // 0xEDC70 (this=EDI, height=XMM2, anchor/pivot/textId on the stack,
    // ret 0xC): allocates the caption sprite on first use and lays the string out in it.
    bool ShowCaption(const CVec2 *anchor, const CVec2 *pivot, int textId, float height);

    char                 m_pad0C[0x10 - 0x0C];
    CVec4                m_shadowColour;        // +0x10 (ShowCaption)
    CVec2                m_shadowDistance;      // +0x20
    CVec2                m_outlineWidth;         // +0x28
    struct CFeSpriteDef *m_text;                // +0x30 (layer + 1)
    struct CFeSpriteDef *m_panel;               // +0x34
    char                 m_pad38[0x40 - 0x38];
};

// The vertical menu most screens use.
class CB3VSelectComponent : public CFeWidget       // size <= 0xd8
{
    DECLARE_WIDGET_METHODS
public:
    void Init();                        // 0xF0DF0 (this=EAX): registers the widget (4 layers), clears its lists
    // 0xF0EA0 (this ESI, flag CL, the rest on the stack): lays out a vertical menu.
    void Setup(float x, float y, float itemH, float selectedH, short *cursor, struct CMenuItem *items, bool centred, float maxWidth);
    // 0xF0EA0 really takes these nine arguments: eight on the stack, with a bool at +0x1C
    // (read at the end) before the width, and a bool in CL (stored at +0xD1). Returns true.
    bool Setup(float x, float y, float itemH, float selectedH, struct CFeListPos *list,
               struct CMenuItem *items, bool centred, float maxWidth, bool fromRight);
    void DoRelease() { CB3VSelectComponent::Release(); }    // 0xF1DB0 = Release (this ECX)
    // 0xF1160 (this and index on the stack, selected=CL, x=XMM5, ret 8): redraws item `index` at the column `x`;
    // callers pass m_x (X() returns it too).
    void RefreshItem(int index, bool selected, float x);
    // 0xF0E70 (this=ESI, items=ECX, list=EDX, width on the stack, ret 4): Setup at the default
    // place (84, 240, 30, 40).
    void SetupDefault(struct CFeListPos *list, struct CMenuItem *items, float width);
    // 0xF1F90 (this=EAX, index=EDX, enabled=CL): enables/disables an item and redraws it.
    void SetItemEnabled(int index, bool enabled);
    // 0xF1FC0 (this=ESI, out=AL, keepSelected=CL): slides the lines out or in while the screen stays open.
    void StartSlide(bool out, bool keepSelected);
    // 0xF1320 (this=EAX, t on the stack, ret 4): closes the bar's two arrows t (0..1) of the way
    // around the selected item.
    void MoveBar(float t);
    float X() const { return m_x; }         // the column of the items
    // The screens read these two fields directly (0x7A1C0, 0x76740).
    struct CMenuItem *Items() const { return m_items; }
    int Selected() const { return m_shown; }

    CFeListPos          *m_list;                // +0x0C
    CMenuItem           *m_items;               // +0x10
    struct CFeSpriteDef *m_labels[9];           // +0x14
    struct CFeSpriteDef *m_newLabels[9];        // +0x38 the "NEW" above an item, at its left end
    struct CFeSpriteDef *m_bar;                 // +0x5C
    struct CFeSpriteDef *m_panel;               // +0x60 a panel that two of the online screens add; freed with the rest
    unsigned short       m_newText[0x20];       // +0x64
    int                  m_shown;               // +0xA4 the item shown as selected
    struct CFeSpriteDef *m_root;                // +0xA8
    float                m_hiddenX;             // +0xAC where the slide starts and ends
    float                m_itemHeight;          // +0xB0
    float                m_selectedHeight;      // +0xB4
    float                m_y;                   // +0xB8
    float                m_x;                   // +0xBC
    float                m_maxTextWidth;        // +0xC0
    float                m_slideTime;           // +0xC4
    float                m_pulseTime;           // +0xC8 of the selected label
    float                m_menuFadeTime;            // +0xCC the fade of the whole menu, 0 (out) to 0.4
    bool                 m_menuFadingOut;          // +0xD0 the menu fades out (posteventpage.cpp), else in
    bool                 m_fromRight;           // +0xD1
    bool                 m_slidingOut;          // +0xD2
    bool                 m_keepSelected;        // +0xD3
    bool                 m_centred;             // +0xD4
};

// The picture of a reward in the player's collection, dark until it is won, and the texts that say what it takes.
class CB3RewardImageComponent : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    // 0xD6320 (this=EAX, inMiddle/index/dark on the stack, kind=EBX, ret 0xC). `kind`: FEICONKIND_HEADLINE.. (feicons.h)
    bool ShowReward(int inMiddle, int index, int dark, int kind);
    void BuildMilestoneTexts();                           // 0xD6250 (this=ECX): formats the ten milestone texts once
    struct CFeSpriteDef *m_text;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_image;          // +0x10
    unsigned short       *m_milestoneBuffer;    // +0x14 the texts themselves
    const unsigned short *m_milestoneTexts[10]; // +0x18 what is needed for each headline; [0] = 0 until built
};

// A vertical menu longer than the screen, which scrolls.
class CB3ScrollVSelectComponent : public CFeWidget       // size <= 0x5c
{
    DECLARE_WIDGET_METHODS
public:
    // 0xE2D80 (this ESI, list ECX, items EDX): a list of menu entries; returns true.
    bool Setup(struct CFeListPos *list, struct CMenuItem *items);
    void DoRelease();                                      // 0xE3980 (this ECX)
    void Init();                                            // 0xE2D30 (this EAX)
    void LayoutLabel(int row);                               // 0xE3140 (this=EAX, row on the stack, ret 4) redraws row `row`'s label
    void MoveBar(float t);                                  // 0xE32F0 (this=EAX, t on the stack, ret 4) closes the bar's arrows around the label

    CFeListPos          *m_list;                // +0x0C
    CMenuItem           *m_items;               // +0x10
    struct CFeSpriteDef *m_labels[7];           // +0x14
    struct CFeSpriteDef *m_upArrow;             // +0x30
    struct CFeSpriteDef *m_downArrow;           // +0x34
    struct CFeSpriteDef *m_bar;                 // +0x38
    int                  m_shown;               // +0x3C the entry shown as selected (-1 = none)
    float                m_top;                 // +0x40 of the first row
    float                m_x;                   // +0x44
    float                m_arrowX;              // +0x48
    float                m_pivotX;              // +0x4C of the labels
    float                m_maxTextWidth;        // +0x50
    float                m_pulseTime;           // +0x54 of the selected label
    char                 m_rows;                // +0x58
    signed char          m_centreRow;           // +0x59 the row of the selected entry
    bool                 m_showGreyed;          // +0x5A also: the labels do not fade with the distance

    enum                                // LayoutLabel: how many rows from the selected one, of the seven that are shown
    {
        ROW_SELECTED   = 0,
        ROW_NEIGHBOUR  = 1,
        ROW_FAR        = 2,             // drawn fainter
        ROW_AT_EDGE    = 3              // the first and the last row, fainter still
    };
};

// The frame around the chosen row of a CB3TableComponent.
class CB3TableSelectComponent : public CFeWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
public:
    CFeListPos          *m_list;                // +0x0C
    struct CFeSpriteDef *m_table;               // +0x10 the table's text sprite
    struct CFeSpriteDef *m_bar;                 // +0x14
    int                  m_shown;               // +0x18 the row shown as selected
    int                  m_firstLine;           // +0x1C the line of the table that entry 0 is on
};

// The usual message box (g_widgetMgr+0xE70; widgets/messagebox.cpp): a text with up to two answers under it. `prompt` is the kind
// of box, a row of g_promptButtons: 0 and 1 no answer, 2 OK, 3 CANCEL, 4 OK / CANCEL, 5 RETRY / CANCEL, 6 RETRY / CONTINUE,
// 7 YES / NO, 8 the choice of a language. Poll returns the answer: 0 OK, 1 CANCEL, 2 RETRY, 3 CONTINUE, 4 YES, 5 NO,
// 6 to 8 a language, 15 none yet (also when no box is open).
class CB3MessageBoxComponent : public CFeWidget       // size <= 0x98
{
    DECLARE_WIDGET_METHODS
public:
    // 0xCBDE0 (messagebox.cpp): looks up the two button names of a prompt; this on the stack,
    // prompt in ESI, ret 0x10.
    void SetPrompt(int prompt, const unsigned short *text, int answer, bool keepPrompts);
    // 0xCBE40: this=ECX, keepPrompts=AL, the rest on the stack (ret 0x14). Returns true.
    bool SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                        const unsigned short *button2, int answer, bool keepPrompts);
    // 0xCD2A0: moves the cursor with up/down and returns the chosen prompt's result (15 =
    // nothing). this=EDI, player and accept on the stack, ret 8.
    int  Poll(char player, bool accept);
    void DoRelease();                  // 0xCCC90 (this ECX)
    void SetText(const unsigned short *text);    // 0xCD190 (this=EAX, text=EDX)
    void LayoutPrompt(const float *corner, const float *size, const float *textPlace,
                      const unsigned short *text, const unsigned short *button1,
                      const unsigned short *button2, int answer);   // 0xCC080 (this=EDI, ret 0x1c)
    // 0xCCF00 (this ECX, index EDX, x and underCursor on the stack, ret 8): lays out the label
    // of row `index`, larger and in the other colour under the cursor.
    void PlaceLabel(int index, float x, bool underCursor);
    // 0xCCFF0 (this ECX, index EAX, x on the stack, ret 4): places the icon of row `index`. `held` is not read:
    // an icon has no larger style.
    void PlaceIcon(int index, float x, bool held);
    // 0xCD0A0 (this EAX, t on the stack, ret 4): slides the highlight bar under the cursor row.
    void MoveBar(float t);

    CFeListPos           m_list;                // +0x0C the row under the cursor, the number of rows
    CMenuItem            m_rows[2];             // +0x10
    struct CFeSpriteDef *m_labels[2];           // +0x20
    struct CFeSpriteDef *m_icons[3];            // +0x28 the rows of mode 8
    char                 m_pad34[0x44 - 0x34];
    struct CFeSpriteDef *m_bar;                 // +0x44
    int                  m_shownRow;            // +0x48 the row shown as selected (-1 = none)
    char                 m_pad4C[0x50 - 0x4C];
    float                m_top;                 // +0x50 of the first row
    char                 m_pad54[0x58 - 0x54];
    float                m_pad58;
    float                m_pulseTime;           // +0x5C of the selected label (-1 = none)
    bool                 m_keepPrompts;         // +0x60 leaves the button prompts alone
    CFeTextBoxParams     m_textParams;          // +0x68
    struct CFeSpriteDef *m_panel;               // +0x80
    struct CFeSpriteDef *m_text;                // +0x84
    unsigned __int64     m_oldPrompts;          // +0x88 the button prompts before the box, given back when it closes
    int                  m_oldArrows;          // +0x90 and its PADARROW_ arrows
    char                 m_mode;                // +0x94 the kind of box, an index into g_promptButtons
    bool                 m_tall;                // +0x95
};

// The two answers of each kind of message box, as indexes into g_buttonTextIds (10 or more = none).
struct CPromptButtons { int first, second; };
extern CPromptButtons g_promptButtons[];    // 0x003EBC98
extern int            g_buttonTextIds[];    // 0x003EBC5C (15 text ids of the button names)

// The animation shown while an online connection is being made.
class CB3ConnectionAnimationComponent : public CFeWidget       // size <= 0xf0
{
    DECLARE_WIDGET_METHODS
public:
    void Init();                        // 0xC2360 (this=EAX)

    enum                                // m_blockState, and which of m_colours; below 0 a block waits for its turn
    {
        BLOCK_DARK      = 0,
        BLOCK_LIT       = 1,
        BLOCK_DIM_1     = 2,            // the three have the same colour
        BLOCK_DIM_2     = 3,
        BLOCK_DIM_3     = 4,
        BLOCK_FLASH     = 5,            // all four at once
        BLOCK_FLASH_END = 6,
        BLOCK_STATES    = 7
    };
    struct CFeSpriteDef *m_sprites[17];        // +0x0C the background, two per block, two per block's flash
    int                  m_blockState[4];       // +0x50
    int                  m_startState[4];       // +0x60
    CVec4                m_colours[7];          // +0x70
    float                m_time;                // +0xE0
    char                 m_padE4[0xF0 - 0xE4];
};

// The strip at the bottom of the loading screen: a text and two small pictures that step towards each other.
class CB3LoadingBarComponent : public CFeWidget       // size <= 0x38
{
    DECLARE_WIDGET_METHODS
public:
    bool Prepare(int arg);           // 0xCB5F0 (this=EBX, arg on the stack, ret 4; returns true)
    enum                                // m_step
    {
        STEP_APPEAR = 0,
        STEP_STAY   = 1,
        STEP_FADE   = 2,
        STEP_MOVE   = 3                 // to the next place
    };
    enum                                // m_place, counted down
    {
        PLACE_FIRST  = 3,               // far apart
        PLACE_LAST   = 1,               // the last with two pictures
        PLACE_MIDDLE = 0                // one large picture
    };
    struct CFeSpriteDef *m_label;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_picture;          // +0x10 (layer + 1)
    struct CFeSpriteDef *m_mirrorPicture;          // +0x14 (layer + 1)
    struct CFeSpriteDef *m_topLine;          // +0x18
    struct CFeSpriteDef *m_bottomLine;          // +0x1C
    struct CFeSpriteDef *m_panel;          // +0x20
    struct CFeSpriteDef *m_root;        // +0x24
    float                m_holdTime;          // +0x28 (0 at show)
    float                m_fadeTimer;          // +0x2C (0.4 at show)
    char                 m_step;          // +0x30 (signed: UpdateFrame switches on it with movsx)
    char                 m_place;          // +0x31 (3 at show; signed: UpdateFrame tests it < 0)
    char                 m_pad32[0x38 - 0x32];
};

// The 64-bit prompt-flag mask of CB3PromptsComponent::Prepare and SetPrompts from its two halves.
inline unsigned __int64 PromptMask(unsigned lo, unsigned hi) { return (unsigned __int64)hi << 32 | lo; }

// The line of button prompts at the bottom of a screen ("A Select", "B Back"), one per flag of a mask: HINT_ above, the rest
// in Prepare (widgets/prompts.cpp). `arrows` says which arrows of the direction pad are bright beside "Change" (PADARROW_).
class CB3PromptsComponent: public CFeWidget       // size <= 0xb8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xD4700 (this and the 64-bit prompt-flag mask on the stack, arrows in EDX, ret 0xC; returns true).
    bool Prepare(unsigned __int64 flags, int arrows);
    void SetPrompts(unsigned __int64 flags, int arrows);    // 0xD5DA0 (this=ESI, ret 0xC): Release if active, then Prepare
    // Helpers of Prepare.
    void AddHint(int textId, int slot, float place);        // 0xD3F30 (this=EBX, slot=EDI, place=XMM1, ret 4)
    void CreateTalkPrompt(bool inBar);                            // 0xD4180 (this=EDI, ret 4)
    void AddDpadHint(int textId, bool rightOfMiddle);        // 0xD45E0 (this=EBX, rightOfMiddle=CL, ret 4)
    void FitTexts();                                      // 0xD4C80 (this=ECX, keeps ECX)
    void Init();                                            // 0xD3EA0 (this=EAX)

    char                 m_pad0C[0x10 - 0x0C];
    unsigned __int64     m_prompts;             // +0x10 the mask
    int                  m_dpadArrows;        // +0x18 the bright arrows of the direction pad, PADARROW_
    struct CFeSpriteDef *m_texts[11];           // +0x1C per slot (a number of g_feButtonSizes)
    struct CFeSpriteDef *m_buttons[11];         // +0x48
    struct CFeSpriteDef *m_upperTexts[5];       // +0x74 the prompts above the bar (one of them can be in it)
    struct CFeSpriteDef *m_upperButtons[5];     // +0x88
    struct CFeSpriteDef *m_dpadText;         // +0x9C "Change"
    struct CFeSpriteDef *m_dpad;             // +0xA0 the direction pad
    struct CFeSpriteDef *m_notifyIcon;          // +0xA4 a message, an invitation or a friend request has come
    float                m_slideTime;           // +0xA8 0 to 0.4
    bool                 m_hidden;              // +0xAC slides out
    char                 m_padAD[0xB0 - 0xAD];
    bool                 m_messageCued;         // +0xB0 the sound was played for a message / an invitation / a request
    bool                 m_inviteCued;          // +0xB1
    bool                 m_requestCued;         // +0xB2
};

#undef DECLARE_WIDGET_METHODS

// Layout checks (VC 7.1 has no static_assert).
typedef char CheckSize_CB3TableComponent[sizeof(CB3TableComponent) == 0x40 ? 1 : -1];
typedef char CheckSize_CB3BuddyReadMailComponent[sizeof(CB3BuddyReadMailComponent) == 0x50 ? 1 : -1];
typedef char CheckSize_CB3TitleScreenComponent[sizeof(CB3TitleScreenComponent) == 0x30 ? 1 : -1];
typedef char CheckSize_CB3LoadingBarComponent[sizeof(CB3LoadingBarComponent) == 0x38 ? 1 : -1];
typedef char CheckSize_CB3BackgroundComponent[sizeof(CB3BackgroundComponent) == 0x70 ? 1 : -1];
typedef char CheckWholeSize_CB3AwardTextComponent[sizeof(CB3AwardTextComponent) == 0x88 ? 1 : -1];
typedef char CheckSize_CB3EventSummaryComponent[sizeof(CB3EventSummaryComponent) == 0x6c ? 1 : -1];
typedef char CheckSize_CB3PageTextComponent[sizeof(CB3PageTextComponent) == 0x30 ? 1 : -1];
typedef char CheckSize_CB3EventFinishedComponent[sizeof(CB3EventFinishedComponent) == 0x1c ? 1 : -1];
typedef char CheckWholeSize_CB3HelpBarComponent[sizeof(CB3HelpBarComponent) == 0x78 ? 1 : -1];
typedef char CheckWholeSize_CB3CarouselComponent[sizeof(CB3CarouselComponent) == 0x268 ? 1 : -1];
typedef char CheckWholeSize_CB3ChatDisplayComponent[sizeof(CB3ChatDisplayComponent) == 0x870 ? 1 : -1];
typedef char CheckSize_CB3BuddyDisplayComponent[sizeof(CB3BuddyDisplayComponent) == 0xe90 ? 1 : -1];
typedef char CheckSize_CB3MultiplayerWinsComponent[sizeof(CB3MultiplayerWinsComponent) == 0x40 ? 1 : -1];
typedef char CheckSize_CB3ReplaySymbolComponent[sizeof(CB3ReplaySymbolComponent) == 0x1c ? 1 : -1];
typedef char CheckWholeSize_CB3OnScreenKeyboardComponent[sizeof(CB3OnScreenKeyboardComponent) == 0x3220 ? 1 : -1];
typedef char CheckSize_CB3ImageRowComponent[sizeof(CB3ImageRowComponent) == 0x20 ? 1 : -1];
typedef char CheckSize_CB3HeadingComponent[sizeof(CB3HeadingComponent) == 0x2c ? 1 : -1];
typedef char CheckSize_CB3VSelectComponent[sizeof(CB3VSelectComponent) == 0xd8 ? 1 : -1];
typedef char CheckSize_CB3ScrollVSelectComponent[sizeof(CB3ScrollVSelectComponent) == 0x5c ? 1 : -1];
typedef char CheckSize_CB3PromptsComponent[sizeof(CB3PromptsComponent) == 0xb8 ? 1 : -1];
typedef char CheckSize_CB3MessageBoxComponent[sizeof(CB3MessageBoxComponent) == 0x98 ? 1 : -1];
typedef char CheckSize_CB3TableSelectComponent[sizeof(CB3TableSelectComponent) == 0x20 ? 1 : -1];
typedef char CheckSize_CB3TextComponent[sizeof(CB3TextComponent) == 0x40 ? 1 : -1];
typedef char CheckSize_CB3ConnectionAnimationComponent[sizeof(CB3ConnectionAnimationComponent) == 0xf0 ? 1 : -1];
typedef char CheckSize_CB3ProfileMessageBoxComponent[sizeof(CB3ProfileMessageBoxComponent) == 0x5e0 ? 1 : -1];
typedef char CheckSize_CB3CreditsComponent[sizeof(CB3CreditsComponent) == 0xb4 ? 1 : -1];

// All the widgets, g_widgetMgr (0x54FF30).
class CWidgetMgr
{
public:
    CWidgetMgr();

    CB3BackgroundComponent  m_background;
    CB3SatNavComponent  m_satNav;
    CB3EventFinishedComponent  m_eventFinished;
    CB3PromptBarComponent  m_promptBar;
    CB3HeadingComponent  m_heading;
    CB3VSelectComponent  m_vSelect;
    CB3VOptionsSelectComponent  m_vOptionsSelect;
    CB3ScrollVSelectComponent  m_scrollVSelect;
    CB3ItemNameComponent  m_itemName;
    CB3HelpBarComponent  m_helpBar;
    CB3PromptsComponent  m_prompts;
    CB3VListComponent  m_vList;
    CB3MessageBoxComponent  m_messageBox;
    CB3LoadingBarComponent  m_loadingBar;
    CB3OnScreenKeyboardComponent  m_onScreenKeyboard;
    CB3ChatDisplayComponent  m_chatDisplay;
    CB3TableComponent  m_table;
    CB3TableSelectComponent  m_tableSelect;
    CB3TextComponent  m_text;
    CB3PageTextComponent  m_pageText;
    CB3TipComponent  m_tip;
    CB3TitleScreenComponent  m_titleScreen;
    CB3ConnectionAnimationComponent  m_connectionAnimation;
    CB3BuddyDisplayComponent  m_buddyDisplay;
    CB3BuddyReadMailComponent  m_buddyReadMail;
    CB3EventSummaryComponent  m_eventSummary;
    CB3ReplaySymbolComponent  m_replaySymbol;
    CB3TabbedDisplayComponent  m_tabbedDisplay;
    CB3RewardImageComponent  m_rewardImage;
    CB3GlobeComponent  m_globe;
    CB3ControllerRemovedComponent  m_controllerRemoved;
    CB3ScrollBarComponent  m_scrollBar;
    CB3CarViewComponent  m_carView;
    CB3CarouselComponent  m_carousel;
    CB3CarStatsComponent  m_carStats;
    CB3AftermathComponent  m_aftermath;
    CB3ProgressComponent  m_progress;
    CB3PostEventComponent  m_postEvent;
    CB3MultiplayerWinsComponent  m_multiplayerWins;
    CB3AwardTextComponent  m_awardText;
    CB3ProfileMessageBoxComponent  m_profileMessageBox;
    CB3ImageRowComponent  m_imageRow;
    CB3HSelectComponent  m_hSelect;
    CB3CreditsComponent  m_credits;
    CB3PassCodeComponent  m_passCode;
};

extern CWidgetMgr g_widgetMgr;          // 0x0054FF30

#endif
