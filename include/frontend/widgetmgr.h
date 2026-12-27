// The front end's widgets: the building blocks (menus, text boxes, panels, prompts) that the menu screens put
// together. g_widgetMgr (0x0054FF30, built by 0x000603A0) holds one instance of every widget class. Classes called
// C_vt_... are named after the address of their function table, because their real names are not known. The sizes
// come from the distances between the members, so a class may really be a little smaller.
#ifndef FRONTEND_WIDGETMGR_H
#define FRONTEND_WIDGETMGR_H

#include "frontend/component.h"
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

// Every widget has two virtual functions: UpdateFrame, called each frame, and Release, which frees its sprites. The larger
// widgets have their own headers (included above).
#define DECLARE_WIDGET_METHODS public:     void UpdateFrame(int arg);     void Release();

// The title at the top of a screen.
class CB3HeadingComponent : public CFeWidget       // size <= 0x2c
{
    DECLARE_WIDGET_METHODS
public:
    bool SetText(int style, const unsigned short *text);   // 0xC9240 (this ECX, style EAX; returns true)
    void ShowMedal(int dir, int value);                     // 0xC8BF0 (this=EBX, ret 8)

    struct CFeSpriteDef *m_text;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_backdrop;          // +0x10
    struct CFeSpriteDef *m_icon;          // +0x14 (layer + 2)
    struct CFeSpriteDef *m_textNode;          // +0x18 root node
private:
    char m_data[0x10];
};

// 0xC8F10 (heading.cpp; widget and style on the stack, ret 8, returns true): sets the title
// widget's style up and activates it.
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int style);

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

// A text box with a pair of highlightable arrow sprites (g_widgetMgr+0x49D0 = 0x554900). Its
// methods sit in widgets/table (0xED6C0, 0xED8A0).
class CB3TableComponent : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    bool PrepareSplitBackground(const void *a, const void *b, const void *c, const void *d);   // 0xECA20 (this and four pointers on the stack, ret 0x14)
    // 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18): c = position, b = size (ECX),
    // a = arrows wanted (EAX), d = pivot. The parameters must stay in this order.
    bool PrepareRowBackgrounds(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f);   // returns true
    void FitToText();                  // 0xED6C0 (this on the stack, ret 4)
    // 0xED8A0 (thiscall, ret 4): lights the arrows (0 both, 1 the first, 2 the second) while
    // g_feArrowsEnabled is set.
    void SetArrows(int which);
    void DoRelease();                  // 0xED140 (this ECX)
    // 0xECE60 (this and five arguments on the stack, list=EAX, ret 0x18): text box over a string list
    bool OpenHeadingAndBars(const void *list, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int rows, struct CFeSpriteDef **sprites);
    // 0xED090 (this=EDI, arrowsA=CL, five on the stack, ret 0x14)
    bool Prepare(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox);

    void                *m_text;          // +0x0C the 2D text object
    int                  m_panel;          // +0x10
    char                 m_14[0x18 - 0x14];
    struct CFeSpriteDef **m_bars;         // +0x18
    char                 m_1c[0x20 - 0x1C];
    void                *m_table;          // +0x20 (+8: count)
    char                 m_24[0x30 - 0x24];
    unsigned int         m_flags;       // +0x30
    struct CFeSpriteDef *m_arrow0;      // +0x34
    struct CFeSpriteDef *m_arrow1;      // +0x38
    int                  m_3c;
};

// A masked-entry box (g_widgetMgr+0x7634, the last widget): a background panel, a row of four
// characters ("****" while laid out, then blanks) and an extra sprite. Size unknown (>= 0x28).
class CB3PassCodeComponent : public CFeWidget
{
    DECLARE_WIDGET_METHODS
public:
    bool Init();                        // 0xD06F0 (this EDI)
    int  NumRows();                     // 0xD06D0 (this EAX): panel height in 27-pixel rows
    void FreeExtra();                   // 0xD06B0 (this ESI)

    struct Text { unsigned short c[5]; };   // four characters and a terminator
    Text                    m_text;     // +0x0C
    struct CFeSpriteDef    *m_panel;    // +0x18
    int                     m_1C;
    struct CFeSpriteDef    *m_textSprite;   // +0x20
    struct CFeSpriteDef    *m_extra;    // +0x24
};

// The background behind the menus, which also fades the picture in and out.
class CB3BackgroundComponent : public CFeWidget       // size <= 0x70
{
    DECLARE_WIDGET_METHODS
public:
    bool Open(int mode);                                    // 0xB9620 (this on the stack)
    void Close();                                           // 0xBA990 (this EAX)
    void FadeTo(float target);                              // 0xB9D10 (this ESI)
    void Start(int mode);                                   // 0xB9C30 (this ESI)
    void Update();                                          // 0xBA100 (this ESI)
    void FadePatternTo(float t);                               // 0xBA1C0 (this ESI, t on the stack, ret 4)

    // The screens read and write these directly.
    char   m_0c[0x20 - 0x0c];
    int    m_handle;                    // +0x20
    char   m_24[0x5c - 0x24];
    float  m_fade;                      // +0x5C
    float  m_fadeTime;                  // +0x60
    bool   m_loadingShown;                        // +0x64
    bool   m_movieBoxPending;                        // +0x65
    bool   m_movieLoaded;                        // +0x66
    bool   m_movieStarted;                        // +0x67
    bool   m_68;                        // +0x68
    char   m_style;                     // +0x69
    char   m_6a[6];
};

// A caption that follows a list's position: shows the text of the selected entry
// (g_widgetMgr+0xCE8).
class CB3ItemNameComponent : public CFeWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
public:
    struct Entry                        // 8 bytes
    {
        const unsigned short *text;
        int                   m_04;
    };

    const CFeListPos   *m_list;         // +0x0C
    const Entry        *m_entries;      // +0x10
    struct CFeSpriteDef *m_sprite;      // +0x14
    int                 m_shown;        // +0x18 the position shown
    int                 m_1C;
};

// CB3PostEventComponent (size 0x208): include/frontend/postevent.h

class CB3BuddyReadMailComponent : public CFeWidget       // size <= 0x50
{
    DECLARE_WIDGET_METHODS
public:
    // 0xBC4F0 (this=EDI, ret 0xC; the three arguments are strings in g_menuFlow).
    bool Prepare(const char *a, const char *b, const char *c);
    char                 m_0c[0x30 - 0x0C];
    struct CFeSpriteDef *m_30;          // +0x30
    struct CFeSpriteDef *m_items[5];    // +0x34 (layer + 1)
    struct CFeSpriteDef *m_root;        // +0x48
    int                  m_4c;
};

class CB3TitleScreenComponent : public CFeWidget       // size <= 0x30
{
    DECLARE_WIDGET_METHODS
public:
    void PlacePrompt(float t);           // 0xEEF50 (this=EAX, t on the stack, ret 4)
    bool Prepare();                  // 0xEE710 (this=EBX; returns true)
    struct CFeSpriteDef *m_root0;       // +0x0C root nodes
    struct CFeSpriteDef *m_root1;       // +0x10
    struct CFeSpriteDef *m_criterionText;          // +0x14
    struct CFeSpriteDef *m_eaText;          // +0x18
    struct CFeSpriteDef *m_promptText;          // +0x1C (layer + 1)
    struct CFeSpriteDef *m_bottomTextLeft;          // +0x20
    struct CFeSpriteDef *m_bottomTextRight;          // +0x24
    struct CFeSpriteDef *m_logo;          // +0x28
    int                  m_openTime;
};

class CB3CreditsComponent : public CFeWidget       // size <= 0xb4
{
    DECLARE_WIDGET_METHODS
public:
    bool IsDone();                                          // 0xC3C70 (this EAX)
    void NextSprite();                  // 0xC3CA0 (this=ESI): the next of the 32 cached sprites, allocated on first use
    void UpdateScroll(int arg);           // 0xC36F0 (this=EAX, arg on the stack, ret 4)
    // 0xC3370 (this=ECX, flag=AL) resets and registers the widget's root node;
    // 0xC3E90 (this=EBX, style=EAX, id on the stack, ret 4) lays out the next cached sprite.
    bool Prepare(bool flag);
    struct CGt2dFrame *Func_C3E90(unsigned short style, int id);
private:
    char m_data[0xa8];
};
void __stdcall AddNextCreditsLine(CB3CreditsComponent *w);            // 0xC3D00 (this on the stack, ret 4)

// A list the player can move through, with the selected entry highlighted.
class CB3TabbedDisplayComponent : public CFeWidget       // size <= 0x1c8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xE9DA0 (this and six arguments on the stack, ret 0x1C): (re)builds the widget; returns true.
    bool Setup(int a, int b, int c, int d, int e, int f);
    void Init();                        // 0xE9D20 (this=EAX): registers the widget (2 layers), clears its lists
    // +0x60 item count, +0x64 selected index.
    void Select(int index);             // 0xEAA10 (this=EDI, index on the stack, ret 4): clamps and highlights
    void SelectPrev();                  // 0xEA950 (this=EAX): one up, with the VERTICAL cue
    void SelectNext();                  // 0xEA9B0 (this=EAX): one down, with the VERTICAL cue
    void BuildPage(int cur);         // 0xEAC60 (this=ESI, cur on the stack, ret 4)
private:
    char m_data[0x1bc];
};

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
private:
    char m_pad0C[0x20 - 0x0C];
public:
    struct CFeSpriteDef *m_sprite;      // +0x20
private:
    char m_pad24[0x30 - 0x24];
public:
    void *m_blk[9];                     // +0x30..+0x50 (sprite blocks freed by Release 0xC7AF0)
    int   m_state;
    int   m_region;
    int   m_targetRegion;
    float m_stateTime;
    float m_spinAngle;
private:
    char m_pad68[0xc0 - 0x68];
};

// The message box: a text over the screen with one or more answers to choose from.
class CB3ProfileMessageBoxComponent : public CFeWidget       // size <= 0x5e0
{
    DECLARE_WIDGET_METHODS
public:
    // 0xD0890 (this=EBX, flag=CL, four on the stack, ret 0x10): lays out a text message box; returns true.
    bool Open(bool flag, int a, const unsigned short *text, int b, bool c);
    // 0xD1660 (this=EDI, two stack arguments, ret 8): polls the message box; returns the choice.
    int  GetAnswer(int a, bool b);
    void ShowSaveSlot(int pos);                               // 0xD2020 (this=ECX, pos=EAX): the message / statistics box of save slot `pos`
    // 0xD0860 (this=EBX, textId=EDX, a/b/flag/c on the stack, ret 0x10): Open with a text-bank string.
    void OpenTextId(int textId, int a, int b, bool flag, bool c);
    // 0xD1830 (this=EAX, flag=DL, index=EDI, x on the stack, ret 4): lays out the label of item `index`.
    void LayoutLabel(bool flag, int index, float x);
    // 0xD1930 (this=EAX, t on the stack, ret 4): positions the selection bar (slide factor t).
    void MoveBar(float t);
    // 0xD19F0 (this on the stack, sel=EAX, ret 4): fills the item table for the box mode; returns the item count.
    int  FillItems(unsigned sel);
    // 0xD1E10 (this=EDI, text=ECX, hidden CVec2 return slot and n on the stack, ret 8):
    // sets up the box text sprite for the current mode and returns the (x, y) below the n-th row.
    CVec2 PanelSize(const unsigned short *text, int n);
private:
    char m_data[0x5d4];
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
                    int text, float height, bool mode, float unused, int a9, int a10);
    // 0xEDAF0 (this on the stack, mode=AL, text=ECX, a8=XMM6, five more on the stack, ret 0x18).
    // a8 is passed through untouched to 0x1C2790 (which reads XMM6). It must stay before a9/a10, and text after
    // textPos/textPivot.
    bool ShowText(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                    float height, float a8, int a9, int a10);
    // The same two functions for the online screens, where the game has them inlined (frontend/textpanel.h).
    inline bool ShowTextPanel(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                              const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                              int text, float height, bool mode, const float &unused, int a9, int a10);
    inline bool BuildText(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                          float height, const float &a8, int a9, int a10);
    // Release 0xEDD80 where the game has it inlined (frees the text and panel sprites), frontend/textpanel.h.
    inline void ReleaseInline();
    // 0xEDC70 (this=EDI, height=XMM2, anchor/pivot/textId on the stack,
    // ret 0xC): allocates the caption sprite on first use and lays the string out in it.
    bool ShowCaption(const CVec2 *anchor, const CVec2 *pivot, int textId, float height);
private:
    char m_data[0x34];
};

// The vertical menu most screens use.
class CB3VSelectComponent : public CFeWidget       // size <= 0xd8
{
    DECLARE_WIDGET_METHODS
public:
    void Init();                        // 0xF0DF0 (this=EAX): registers the widget (4 layers), clears its lists
    // 0xF0EA0 (this ESI, flag CL, the rest on the stack): lays out a vertical menu.
    void Setup(float x, float y, float itemH, float gap, short *cursor, struct CMenuItem *items, bool flag, float width);
    // 0xF0EA0 really takes these nine arguments: eight on the stack, with a bool at +0x1C
    // (read at the end) before the width, and a bool in CL (stored at +0xD1). Returns true.
    bool Setup(float x, float y, float itemH, float gap, struct CFeListPos *list,
               struct CMenuItem *items, bool b1C, float width, bool flag);
    void Func_F1DB0() { CB3VSelectComponent::Release(); }    // 0xF1DB0 = Release (this ECX)
    // 0xF1160 (this and index on the stack, selected=CL, width=XMM5, ret 8): redraws item `index`;
    // callers pass the widget's own float at +0xBC (Width()).
    void RefreshItem(int index, bool selected, float width);
    // 0xF0E70 (this=ESI, items=ECX, list=EDX, width on the stack, ret 4): Setup at the default
    // place (84, 240, 30, 40).
    void SetupDefault(struct CFeListPos *list, struct CMenuItem *items, float width);
    // 0xF1F90 (this=EAX, index=EDX, disabled=CL): enables/disables an item and redraws it.
    void SetItemDisabled(int index, bool disabled);
    // 0xF1FC0 (this=ESI, a=AL, b=CL): stores two flags; with a clear, redraws every item.
    void StartSlide(bool a, bool b);
    // 0xF1320 (this=EAX, t on the stack, ret 4): positions the highlight bar t of the way
    // (0..1) to the selected item.
    void MoveBar(float t);
    float Width() const { return *(const float *)(m_data + 0xB0); }                         // +0xBC
    // The screens read these two fields directly (0x7A1C0, 0x76740).
    struct CMenuItem *Items() const { return *(struct CMenuItem * const *)(m_data + 4); }  // +0x10
    int Selected() const { return *(const int *)(m_data + 0x98); }                          // +0xA4
private:
    char m_data[0xcc];
};

// The bar with the milestones.
class CB3RewardImageComponent : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    bool ShowReward(int a, int index, int c, int mode);   // 0xD6320 (this=EAX, a/index/c on the stack, mode=EBX, ret 0xC)
    void BuildMilestoneTexts();                           // 0xD6250 (this=ECX): formats the ten milestone texts once
    struct CFeSpriteDef *m_text;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_image;          // +0x10
private:
    char m_data[0x2c];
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
    void MoveBar(float t);                                  // 0xE32F0 (this=EAX, t on the stack, ret 4) slides the highlight bar
private:
    char m_data[0x50];
};

class CB3TableSelectComponent : public CFeWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x14];
};

// The button-prompt bar (g_widgetMgr+0xE70).
class CB3MessageBoxComponent : public CFeWidget       // size <= 0x98
{
    DECLARE_WIDGET_METHODS
public:
    // 0xCBDE0 (widgets_003): looks up the two button names of a prompt; this on the stack,
    // prompt in ESI, ret 0x10.
    void SetPrompt(int prompt, const unsigned short *text, int style, bool flag);
    // 0xCBE40: this=ECX, flag=AL, the rest on the stack (ret 0x14). Returns true.
    bool SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                        const unsigned short *button2, int style, bool flag);
    // 0xCD2A0: moves the cursor with up/down and returns the chosen prompt's result (15 =
    // nothing). this=EDI, player and accept on the stack, ret 8.
    int  Poll(char player, bool accept);
    void DoRelease();                  // 0xCCC90 (this ECX)
    void SetText(const unsigned short *text);    // 0xCD190 (this=EAX, text=EDX)
    void LayoutPrompt(const float *boxA, const float *boxB, const float *boxC,
                      const unsigned short *text, const unsigned short *button1,
                      const unsigned short *button2, int style);   // 0xCC080 (this=EDI, ret 0x1c)
    // 0xCCF00 (this ECX, index EDX, x and flag on the stack, ret 8): lays out the label
    // of row `index` (flag = the bold, larger style).
    void PlaceLabel(int index, float x, bool flag);
    // 0xCCFF0 (this ECX, index EAX, x on the stack, ret 4): places the icon of row `index`. `held` is not read:
    // an icon has no larger style.
    void PlaceIcon(int index, float x, bool held);
    // 0xCD0A0 (this EAX, t on the stack, ret 4): slides the highlight bar under the cursor row.
    void MoveBar(float t);
private:
    char m_data[0x8c];
};

// Button prompts (0x3EBC98): the two button glyphs of each prompt, as indexes into
// g_buttonTextIds (10 or more = none).
struct CPromptButtons { int first, second; };
extern CPromptButtons g_promptButtons[];    // 0x003EBC98
extern int            g_buttonTextIds[];    // 0x003EBC5C (15:text ids of the button names)

// The animation shown while an online connection is being made.
class CB3ConnectionAnimationComponent : public CFeWidget       // size <= 0xf0
{
    DECLARE_WIDGET_METHODS
public:
    void Init();                        // 0xC2360 (this=EAX)
private:
    char m_data[0xe4];
};

class CB3LoadingBarComponent : public CFeWidget       // size <= 0x38
{
    DECLARE_WIDGET_METHODS
public:
    bool Prepare(int arg);           // 0xCB5F0 (this=EBX, arg on the stack, ret 4; returns true)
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
    char                 m_32[0x38 - 0x32];
};

// The 64-bit prompt-flag mask of CB3PromptsComponent::Func_D4700/Func_D5DA0 from its two halves.
inline unsigned __int64 PromptMask(unsigned lo, unsigned hi) { return (unsigned __int64)hi << 32 | lo; }

// The line of button prompts at the bottom of a screen ("A Select", "B Back"), one per flag of a mask.
class CB3PromptsComponent: public CFeWidget       // size <= 0xb8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xD4700 (this and the 64-bit prompt-flag mask on the stack, c in EDX, ret 0xC; returns true).
    bool Prepare(unsigned __int64 flags, int c);
    void SetPrompts(unsigned __int64 flags, int c);         // 0xD5DA0 (this=ESI, ret 0xC): Release if active, then Prepare
    // Helpers of Prepare.
    void AddHint(int textId, int slot, float scale);        // 0xD3F30 (this=EBX, slot=EDI, scale=XMM1, ret 4)
    void Func_D4180(bool alt);                              // 0xD4180 (this=EDI, ret 4)
    void AddFlagBoxHint(int textId, bool flag);                 // 0xD45E0 (this=EBX, flag=CL, ret 4)
    void FitTexts();                                      // 0xD4C80 (this=ECX, keeps ECX)
    void Init();                                            // 0xD3EA0 (this=EAX)
private:
    char m_data[0xac];
};

#undef DECLARE_WIDGET_METHODS

// Layout checks (VC 7.1 has no static_assert).
typedef char CheckSize_C_vt_003AB4A8[sizeof(CB3TableComponent) == 0x40 ? 1 : -1];
typedef char CheckSize_C_vt_003AB508[sizeof(CB3BuddyReadMailComponent) == 0x50 ? 1 : -1];
typedef char CheckSize_C_vt_003AB510[sizeof(CB3TitleScreenComponent) == 0x30 ? 1 : -1];
typedef char CheckSize_C_vt_003AB5C0[sizeof(CB3LoadingBarComponent) == 0x38 ? 1 : -1];
typedef char CheckSize_C_vt_003AB4F0[sizeof(CB3BackgroundComponent) == 0x70 ? 1 : -1];
typedef char CheckSize_C_vt_003AB478[sizeof(CB3AwardTextComponent) == 0x88 ? 1 : -1];
typedef char CheckSize_C_vt_003AB480[sizeof(CB3EventSummaryComponent) == 0x6c ? 1 : -1];
typedef char CheckSize_C_vt_003AB498[sizeof(CB3PageTextComponent) == 0x30 ? 1 : -1];
typedef char CheckSize_C_vt_003AB4B0[sizeof(CB3EventFinishedComponent) == 0x1c ? 1 : -1];
typedef char CheckSize_C_vt_003AB4C0[sizeof(CB3HelpBarComponent) == 0x78 ? 1 : -1];
typedef char CheckSize_C_vt_003AB4E0[sizeof(CB3CarouselComponent) == 0x268 ? 1 : -1];
typedef char CheckSize_C_vt_003AB540[sizeof(CB3ChatDisplayComponent) == 0x870 ? 1 : -1];
typedef char CheckSize_C_vt_003AB560[sizeof(CB3BuddyDisplayComponent) == 0xe90 ? 1 : -1];
typedef char CheckSize_C_vt_003AB580[sizeof(CB3MultiplayerWinsComponent) == 0x40 ? 1 : -1];
typedef char CheckSize_C_vt_003AB598[sizeof(CB3ReplaySymbolComponent) == 0x1c ? 1 : -1];
typedef char CheckSize_C_vt_003AB5A8[sizeof(CB3OnScreenKeyboardComponent) == 0x3220 ? 1 : -1];
typedef char CheckSize_C_vt_003AB5B0[sizeof(CB3ImageRowComponent) == 0x20 ? 1 : -1];

// All the widgets; a member's name ends in its offset.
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
