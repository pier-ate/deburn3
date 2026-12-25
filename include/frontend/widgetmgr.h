// Front-end widget manager: the global at 0x0054FF30 that holds one instance of every
// front-end widget class (interface I11, two virtual slots each; see docs/research/classes.md).
// Built by 0x000603A0 from .CRT$XCU segment 109. Class names are the vtable placeholders from
// config/vtables.csv; sizes come from the member offsets in the constructor (upper bounds).
#ifndef FRONTEND_WIDGETMGR_H
#define FRONTEND_WIDGETMGR_H

#include "frontend/component.h"
#include "frontend/feheap.h"            // CFeWidget, the I11 base (was CWidget here)
#include "frontend/C_vt_003AB478.h"
#include "frontend/C_vt_003AB480.h"
#include "frontend/C_vt_003AB498.h"
#include "frontend/C_vt_003AB4B0.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/C_vt_003AB4D0.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB540.h"
#include "frontend/C_vt_003AB548.h"
#include "frontend/C_vt_003AB560.h"
#include "frontend/C_vt_003AB568.h"
#include "frontend/C_vt_003AB580.h"
#include "frontend/C_vt_003AB598.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/C_vt_003AB500.h"
#include "frontend/C_vt_003AB5B0.h"
#include "frontend/C_vt_003AB578.h"
#include "frontend/C_vt_003AB4B8.h"
#include "frontend/C_vt_003AB4E8.h"
#include "frontend/C_vt_003AB488.h"
#include "frontend/C_vt_003AB5C8.h"
#include "frontend/C_vt_003AB5D8.h"

// I11 (CFeWidget, include/frontend/feheap.h): slot 0 pops 4 bytes of arguments, slot 1 (Release)
// none. The widgets with known layouts have their own headers (included above); the rest are
// opaque here: the base takes 0xC bytes (vptr, m_next, m_layer, m_active, m_0B).
#define DECLARE_WIDGET_METHODS public:     void Slot0(int arg);     void Release();

class CB3HeadingComponent : public CFeWidget       // size <= 0x2c
{
    DECLARE_WIDGET_METHODS
public:
    bool SetText(int style, const unsigned short *text);   // 0xC9240 (returns true: mov al,1) (this ECX, style EAX)
    void SetArrow(int dir, int value);                     // 0xC8BF0 (this=EBX, ret 8; p125_fe: placeholder name; value int: the caller 0x87F13 pushes the full dword, esc387)

    struct CFeSpriteDef *m_0c;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_10;          // +0x10
    struct CFeSpriteDef *m_14;          // +0x14 (layer + 2)
    struct CFeSpriteDef *m_18;          // +0x18 root node
private:
    char m_data[0x10];
};

// 0xC8F10 (C_vt_003AB490.cpp; widget and style on the stack, ret 8, returns true): sets the title
// widget's style up and activates it. One declaration for every caller (esc41: C_vt_003ABE6C and
// screens_026 had it as `void Func_C8F10`).
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int style);

class C_vt_003AB4A0 : public CFeWidget       // size <= 0x1c
{
    DECLARE_WIDGET_METHODS
public:
    bool Refresh();                                         // 0xD3AF0 (returns true: mov al,1) (this EDI)

    struct CFeSpriteDef *m_0c;          // +0x0C
    struct CFeSpriteDef *m_10;          // +0x10 (layer + 1)
    struct CFeSpriteDef *m_14;          // +0x14 (layer + 1)
    struct CFeSpriteDef *m_18;          // +0x18 root node
};

// A text box with a pair of highlightable arrow sprites (g_widgetMgr+0x49D0 = 0x554900). Its
// methods sit in widgets_009 (0xED6C0, 0xED8A0).
class CB3TableComponent : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    bool Func_ECA20(const void *a, const void *b, const void *c, const void *d);   // 0xECA20 (this and four pointers on the stack, ret 0x14) (W4C: added; placeholder name)
    // 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18) (p10_fe: added, placeholder name)
    // c = position, b = size (ECX), a = arrows wanted (EAX), d = pivot. The order is the callers' evaluation order
    // (right to left): a before b before c (esc561: 0x8AB50, 0x8B180; h1l / h2l: 0x89330, 0x8BD20 MATCH).
    bool Func_ECB60(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f);   // returns true (mov al,1)
    void Func_ED6C0();                  // 0xED6C0 (this on the stack, ret 4) (W4C: added; placeholder name)
    // 0xED8A0 (thiscall, ret 4): lights the arrows (0 both, 1 the first, 2 the second) while
    // g_feArrowsEnabled is set.
    void SetArrows(int which);
    void Func_ED140();                  // 0xED140 (this ECX) (W4C: added; placeholder name)
    // 0xECE60 (this and five arguments on the stack, list=EAX, ret 0x18): text box over a string list
    bool Func_ECE60(const void *list, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int rows, struct CFeSpriteDef **sprites);
    // 0xED090 (this=EDI, arrowsA=CL, five on the stack, ret 0x14) (p16_fe: added, placeholder name)
    bool Func_ED090(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox);

    void                *m_0c;          // +0x0C the 2D text object
    int                  m_10;          // +0x10
    char                 m_14[0x18 - 0x14];
    struct CFeSpriteDef **m_18;         // +0x18
    char                 m_1c[0x20 - 0x1C];
    void                *m_20;          // +0x20 (+8: count)
    char                 m_24[0x30 - 0x24];
    unsigned int         m_flags;       // +0x30
    struct CFeSpriteDef *m_arrow0;      // +0x34
    struct CFeSpriteDef *m_arrow1;      // +0x38
    int                  m_3c;
};

// A masked-entry box (g_widgetMgr+0x7634, the last widget): a background panel, a row of four
// characters ("****" while laid out, then blanks) and an extra sprite. Size unknown (>= 0x28).
class C_vt_003AB4D8 : public CFeWidget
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

class CB3BackgroundComponent : public CFeWidget       // size <= 0x70
{
    DECLARE_WIDGET_METHODS
public:
    bool Open(int mode);                                    // 0xB9620 (this on the stack)
    void Close();                                           // 0xBA990 (this EAX)
    void FadeTo(float target);                              // 0xB9D10 (this ESI)
    void Start(int mode);                                   // 0xB9C30 (this ESI)
    void Update();                                          // 0xBA100 (this ESI)
    void Func_BA1C0(float t);                               // 0xBA1C0 (this ESI, t on the stack, ret 4; not decompiled)

    // Fields as used by the screens that drive it inline (placeholders); m_layer, m_active and
    // m_0B are CFeWidget's.
    char   m_0c[0x20 - 0x0c];
    int    m_handle;                    // +0x20
    char   m_24[0x5c - 0x24];
    float  m_fade;                      // +0x5C
    float  m_fadeTime;                  // +0x60
    bool   m_64;                        // +0x64
    bool   m_65;                        // +0x65
    bool   m_66;                        // +0x66
    bool   m_67;                        // +0x67
    bool   m_68;                        // +0x68
    char   m_style;                     // +0x69
    char   m_6a[6];
};

// A caption that follows a list's position: shows the text of the selected entry
// (g_widgetMgr+0xCE8).
class C_vt_003AB4F8 : public CFeWidget       // size <= 0x20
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

// CB3PostEventComponent (size 0x208): include/frontend/C_vt_003AB500.h

class C_vt_003AB508 : public CFeWidget       // size <= 0x50
{
    DECLARE_WIDGET_METHODS
public:
    // 0xBC4F0 (p248_fe, this=EDI, ret 0xC; placeholder name; the three arguments are strings in g_menuFlow).
    bool Func_BC4F0(const char *a, const char *b, const char *c);
    char                 m_0c[0x30 - 0x0C];
    struct CFeSpriteDef *m_30;          // +0x30
    struct CFeSpriteDef *m_items[5];    // +0x34 (layer + 1)
    struct CFeSpriteDef *m_root;        // +0x48
    int                  m_4c;
};

class C_vt_003AB510 : public CFeWidget       // size <= 0x30
{
    DECLARE_WIDGET_METHODS
public:
    void Func_EEF50(float t);           // 0xEEF50 (this=EAX, t on the stack, ret 4; p122_fe)
    bool Func_EE710();                  // 0xEE710 (this=EBX; realigns; returns true; p372_fron)
    struct CFeSpriteDef *m_root0;       // +0x0C root nodes
    struct CFeSpriteDef *m_root1;       // +0x10
    struct CFeSpriteDef *m_14;          // +0x14
    struct CFeSpriteDef *m_18;          // +0x18
    struct CFeSpriteDef *m_1c;          // +0x1C (layer + 1)
    struct CFeSpriteDef *m_20;          // +0x20
    struct CFeSpriteDef *m_24;          // +0x24
    struct CFeSpriteDef *m_28;          // +0x28
    int                  m_2c;
};

class C_vt_003AB518 : public CFeWidget       // size <= 0xb4
{
    DECLARE_WIDGET_METHODS
public:
    bool IsDone();                                          // 0xC3C70 (this EAX)
    // p7_fe (added; MERGE ITEM): 0xC3CA0 (this=ESI) steps to the next of the 32 cached sprites,
    // allocating it on first use; 0xC36F0 (this=EAX, arg on the stack, ret 4) not decompiled.
    void NextSprite();
    void Func_C36F0(int arg);
    // p235_fe (added): 0xC3370 (this=ECX, flag=AL) resets and registers the widget's root node;
    // 0xC3E90 (this=EBX, style=EAX, id on the stack, ret 4) lays out the next cached sprite; `style` is the
    // table's unsigned short word (0xC3D00 passes it unwidened: `xor esi,esi; mov si,[..]; mov eax,esi`; esc244).
    bool Func_C3370(bool flag);
    struct CGt2dFrame *Func_C3E90(unsigned short style, int id);
private:
    char m_data[0xa8];
};
void __stdcall Func_C3D00(C_vt_003AB518 *w);            // 0xC3D00 (this on the stack, ret 4)

class C_vt_003AB520 : public CFeWidget       // size <= 0x1c8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xE9DA0 (this and six arguments on the stack, ret 0x1C): (re)builds the widget. w52g: returns true
    // (`mov al,1` before the epilogue, 0xEA1FB; no caller reads AL).
    bool Setup(int a, int b, int c, int d, int e, int f);
    void Init();                        // 0xE9D20 (this=EAX): registers the widget (2 layers), clears its lists
    // p16_fe (added; placeholder names): +0x60 item count, +0x64 selected index.
    void Select(int index);             // 0xEAA10 (this=EDI, index on the stack, ret 4): clamps and highlights
    void SelectPrev();                  // 0xEA950 (this=EAX): one up, with the VERTICAL cue
    void SelectNext();                  // 0xEA9B0 (this=EAX): one down, with the VERTICAL cue
    void FeListScroll(int cur);         // 0xEAC60 (this=ESI, cur on the stack, ret 4; not decompiled)
private:
    char m_data[0x1bc];
};

class CB3GlobeComponent : public CFeWidget       // size <= 0xc0
{
    DECLARE_WIDGET_METHODS
public:
    bool Show();                        // 0xC6690 (this ESI) (W4C: added)
    bool Func_C5B20(int sel);            // 0xC5B20 (this EBX, sel on the stack, ret 4; added p446; returns true)
    // p12_fe (added; MERGE ITEM, placeholder name): 0xC7C20 (this=ECX, target=EDX): starts a
    // transition from m_58 to `target`, the direction/step code goes to m_54.
    void __fastcall Func_C7C20(int target);
private:
    char m_pad0C[0x20 - 0x0C];
public:
    struct CFeSpriteDef *m_sprite;      // +0x20 (p12_fe: named; replaces part of m_data)
private:
    char m_pad24[0x30 - 0x24];
public:
    void *m_blk[9];                     // +0x30..+0x50 (p194: sprite blocks freed by Release 0xC7AF0)
    int   m_54;
    int   m_58;
    int   m_5c;
    float m_60;
    float m_64;
private:
    char m_pad68[0xc0 - 0x68];
};

class CB3MessageBoxComponent : public CFeWidget       // size <= 0x5e0
{
    DECLARE_WIDGET_METHODS
public:
    // p6_fe (added; MERGE ITEM). 0xD0890 (this=EBX, flag=CL, four on the stack, ret 0x10): lays
    // out a text message box.
    // esc588: c is a byte test (`mov al,[ebp+0x14]; test al,al`); returns true (`mov al,1` before the
    // epilogue; no caller reads it).
    bool Func_D0890(bool flag, int a, const unsigned short *text, int b, bool c);
    // p128_fe (added; placeholder name): 0xD1660 (this=EDI, two stack arguments, ret 8): polls the message box; returns the choice.
    int  Func_D1660(int a, bool b);
    void Func_D2020(int pos);                               // 0xD2020 (this=ECX, pos=EAX; mvploop94): the message / statistics box of save slot `pos`
    // p8_fe (added; MERGE ITEM, placeholder names):
    // 0xD0860 (this=EBX, textId=EDX, a/b/flag/c on the stack, ret 0x10): Func_D0890 with a text-bank string.
    void Func_D0860(int textId, int a, int b, bool flag, bool c);   // esc588: c bool as in Func_D0890
    // 0xD1830 (this=EAX, flag=DL, index=EDI, x on the stack, ret 4): lays out the label of item `index`.
    void Func_D1830(bool flag, int index, float x);
    // 0xD1930 (this=EAX, t on the stack, ret 4): positions the selection bar (slide factor t).
    void Func_D1930(float t);
    // 0xD19F0 (this on the stack, sel=EAX, ret 4): fills the item table for the box mode; returns the item count.
    // esc588: int, not unsigned short: the game's only caller 0xD0890 pushes EAX with no movzx.
    int  Func_D19F0(unsigned sel);
    // 0xD1E10 (this=EDI, text=ECX, hidden CVec2 return slot and n on the stack, ret 8; p343_fe, placeholder name):
    // sets up the box text sprite for the current mode and returns the (x, y) below the n-th row.
    CVec2 Func_D1E10(const unsigned short *text, int n);
private:
    char m_data[0x5d4];
};

class C_vt_003AB550 : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    // p6_fe (added; MERGE ITEM: these two declarations). 0xEDA80: builds the text (Func_EDAF0)
    // and a panel sprite behind it (this=EDI, flags=EAX, eleven arguments on the stack, ret 0x2C).
    bool Func_EDA80(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                    const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                    int text, float height, bool mode, float unused, int a9, int a10);
    // 0xEDAF0 (this on the stack, mode=AL, text=ECX, a8=XMM6, five more on the stack, ret 0x18).
    // a8 is passed through untouched to 0x1C2790 (which reads XMM6); it must be declared before
    // a9/a10: a float preceded by 8+ stack dwords stays on the stack (esc3, R8). text is declared
    // after textPos/textPivot: of the three pointers live across the Alloc call, the last-declared
    // one gets the register (esc25).
    bool Func_EDAF0(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                    float height, float a8, int a9, int a10);
    // match_m24: the inline copies of Func_EDA80 / Func_EDAF0 the online screens expand (on m_w4A30);
    // defined in frontend/textpanel.h (R6e: the plain functions above are called out of line elsewhere).
    inline bool ShowTextPanel(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                              const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                              int text, float height, bool mode, const float &unused, int a9, int a10);
    inline bool BuildText(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                          float height, const float &a8, int a9, int a10);
    // match_m26: the inline copy of Release 0xEDD80 (frees the text and panel sprites), frontend/textpanel.h.
    inline void ReleaseInline();
    // p186_fe (added; placeholder name): 0xEDC70 (this=EDI, height=XMM2, anchor/pivot/textId on the stack,
    // ret 0xC): lazily allocates the caption sprite and lays the string out in it (inlined SetupCaptionText).
    bool Func_EDC70(const CVec2 *anchor, const CVec2 *pivot, int textId, float height);
private:
    char m_data[0x34];
};

class CB3VSelectComponent : public CFeWidget       // size <= 0xd8
{
    DECLARE_WIDGET_METHODS
public:
    void Init();                        // 0xF0DF0 (this=EAX; p12_fe added): registers the widget (4 layers), clears its lists
    // 0xF0EA0 (this ESI, flag CL, the rest on the stack): lays out a vertical menu.
    void Setup(float x, float y, float itemH, float gap, short *cursor, struct CMenuItem *items, bool flag, float width);
    // W4C (added): 0xF0EA0 really takes nine arguments: eight on the stack, with a bool at +0x1C
    // (read at the end) before the width, and a bool in CL (stored at +0xD1). MERGE ITEM: this
    // replaces the declaration above. esc616: returns true (`mov al,1` at the end; no caller reads it).
    bool Setup(float x, float y, float itemH, float gap, struct CFeListPos *list,
               struct CMenuItem *items, bool b1C, float width, bool flag);
    void Func_F1DB0() { CB3VSelectComponent::Release(); }    // 0xF1DB0 = Release (slot 1; this ECX); forwarder for the old name
    // 0xF1160 (this and index on the stack, selected=CL, width=XMM5, ret 8): redraws item `index`;
    // callers pass the widget's own float at +0xBC (Width()).
    void RefreshItem(int index, bool selected, float width);
    // p7_fe (added; MERGE ITEM, placeholder names):
    // 0xF0E70 (this=ESI, items=ECX, list=EDX, width on the stack, ret 4): Setup at the default
    // place (84, 240, 30, 40).
    void SetupDefault(struct CFeListPos *list, struct CMenuItem *items, float width);
    // 0xF1F90 (this=EAX, index=EDX, disabled=CL): enables/disables an item and redraws it.
    void SetItemDisabled(int index, bool disabled);
    // 0xF1FC0 (this=ESI, a=AL, b=CL): stores two flags; with a clear, redraws every item.
    void SetFlags(bool a, bool b);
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

class C_vt_003AB570 : public CFeWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
public:
    bool Func_D6320(int a, int index, int c, int mode);   // 0xD6320 (this=EAX, a/index/c on the stack, mode=EBX, ret 0xC)
    void BuildMilestoneTexts();                           // 0xD6250 (this=ECX): formats the ten milestone texts once
    struct CFeSpriteDef *m_0c;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_10;          // +0x10
private:
    char m_data[0x2c];
};

class CB3ScrollVSelectComponent : public CFeWidget       // size <= 0x5c
{
    DECLARE_WIDGET_METHODS
public:
    // 0xE2D80 (this ESI, list ECX, items EDX): a list of menu entries (W4C: added). w52g: returns true
    // (`mov al,1` at 0xE312A; no caller reads AL).
    bool Setup(struct CFeListPos *list, struct CMenuItem *items);
    void Func_E3980();                                      // 0xE3980 (this ECX) (W4C: added)
    void Init();                                            // 0xE2D30 (this EAX; p15_fe added)
    void Func_E3140(int row);                               // 0xE3140 (this=EAX, row on the stack, ret 4; p253_fe) redraws row `row`'s label
    void MoveBar(float t);                                  // 0xE32F0 (this=EAX, t on the stack, ret 4; p128_fe) slides the highlight bar
private:
    char m_data[0x50];
};

class C_vt_003AB590 : public CFeWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x14];
};

// The button-prompt bar (g_widgetMgr+0xE70).
class C_vt_003AB5A0 : public CFeWidget       // size <= 0x98
{
    DECLARE_WIDGET_METHODS
public:
    // 0xCBDE0 (widgets_003): looks up the two button names of a prompt; this on the stack,
    // prompt in ESI, ret 0x10.
    void SetPrompt(int prompt, const unsigned short *text, int style, bool flag);
    // 0xCBE40: this=ECX, flag=AL, the rest on the stack (ret 0x14). Ends `mov al,1` (esc618: bool, returns true).
    bool SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                        const unsigned short *button2, int style, bool flag);
    // 0xCD2A0: moves the cursor with up/down and returns the chosen prompt's result (15 =
    // nothing). this=EDI, player and accept on the stack, ret 8. The last function of
    // C_vt_003AB5A0.cpp (split correction: that TU ends at 0xCD350).
    int  Poll(char player, bool accept);
    void Func_CCC90();                  // 0xCCC90 (this ECX) (W4C: added; placeholder name)
    void Func_CD190(const unsigned short *text);    // 0xCD190 (this=EAX, text=EDX; p56_hot: added, not decompiled)
    void LayoutPrompt(const float *boxA, const float *boxB, const float *boxC,
                      const unsigned short *text, const unsigned short *button1,
                      const unsigned short *button2, int style);   // 0xCC080 (this=EDI, ret 0x1c; p40: added, not yet decompiled)
    // p20_fe: 0xCCF00 (this ECX, index EDX, x and flag on the stack, ret 8): lays out the label
    // of row `index` (flag = the bold, larger style).
    void PlaceLabel(int index, float x, bool flag);
    // 0xCCFF0 (this ECX, index EAX, x on the stack, ret 4): places the icon of row `index`. h15w: `held` is not read
    // (an icon has no larger style); its call in 0xCC440 leaves the game's result-less `cmp esi,eax` at 0xCC85F.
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

class CB3ConnectionAnimationComponent : public CFeWidget       // size <= 0xf0
{
    DECLARE_WIDGET_METHODS
public:
    void Init();                        // 0xC2360 (this=EAX; p33_fe: added)
private:
    char m_data[0xe4];
};

class C_vt_003AB5C0 : public CFeWidget       // size <= 0x38
{
    DECLARE_WIDGET_METHODS
public:
    bool Func_CB5F0(int arg);           // 0xCB5F0 (this=EBX, arg on the stack, ret 4; returns true; p447_play: was void)
    struct CFeSpriteDef *m_0c;          // +0x0C (layer + 1)
    struct CFeSpriteDef *m_10;          // +0x10 (layer + 1)
    struct CFeSpriteDef *m_14;          // +0x14 (layer + 1)
    struct CFeSpriteDef *m_18;          // +0x18
    struct CFeSpriteDef *m_1c;          // +0x1C
    struct CFeSpriteDef *m_20;          // +0x20
    struct CFeSpriteDef *m_root;        // +0x24
    float                m_28;          // +0x28 (0 at show)
    float                m_2c;          // +0x2C (0.4 at show)
    char                 m_30;          // +0x30 (signed: Slot0 switches on it with movsx)
    char                 m_31;          // +0x31 (3 at show; signed: Slot0 tests it < 0)
    char                 m_32[0x38 - 0x32];
};

// esc67: the 64-bit prompt-flag mask of CB3PromptsComponent::Func_D4700/Func_D5DA0 built from its two dword
// halves, for call sites that still compute the halves apart (a natural u64 form is the follow-up).
inline unsigned __int64 PromptMask(unsigned lo, unsigned hi) { return (unsigned __int64)hi << 32 | lo; }

class CB3PromptsComponent: public CFeWidget       // size <= 0xb8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xD4700 (this and the 64-bit prompt-flag mask on the stack, c in EDX, ret 0xC; returns true).
    // esc67: the mask is one unsigned __int64 (the game tests it straight from [esp+8]/[esp+0xC]).
    bool Func_D4700(unsigned __int64 flags, int c);
    void Func_D5DA0(unsigned __int64 flags, int c);         // 0xD5DA0 (this=ESI, ret 0xC): Release if active, then Func_D4700
    // p40 (not yet decompiled; stand-ins only): the prompt-hint helpers Func_D4700 calls.
    void AddHint(int textId, int slot, float scale);        // 0xD3F30 (this=EBX, slot=EDI, scale=XMM1, ret 4)
    void Func_D4180(bool alt);                              // 0xD4180 (this=EDI, ret 4)
    void Func_D45E0(int textId, bool flag);                 // 0xD45E0 (this=EBX, flag=CL, ret 4)
    void Func_D4C80();                                      // 0xD4C80 (this=ECX, keeps ECX)
    void Init();                                            // 0xD3EA0 (this=EAX; p118_fe)
private:
    char m_data[0xac];
};

#undef DECLARE_WIDGET_METHODS

// Layout checks (VC 7.1 has no static_assert).
typedef char CheckSize_C_vt_003AB4A8[sizeof(CB3TableComponent) == 0x40 ? 1 : -1];
typedef char CheckSize_C_vt_003AB508[sizeof(C_vt_003AB508) == 0x50 ? 1 : -1];
typedef char CheckSize_C_vt_003AB510[sizeof(C_vt_003AB510) == 0x30 ? 1 : -1];
typedef char CheckSize_C_vt_003AB5C0[sizeof(C_vt_003AB5C0) == 0x38 ? 1 : -1];
typedef char CheckSize_C_vt_003AB4F0[sizeof(CB3BackgroundComponent) == 0x70 ? 1 : -1];
typedef char CheckSize_C_vt_003AB478[sizeof(C_vt_003AB478) == 0x88 ? 1 : -1];
typedef char CheckSize_C_vt_003AB480[sizeof(CB3EventSummaryComponent) == 0x6c ? 1 : -1];
typedef char CheckSize_C_vt_003AB498[sizeof(C_vt_003AB498) == 0x30 ? 1 : -1];
typedef char CheckSize_C_vt_003AB4B0[sizeof(C_vt_003AB4B0) == 0x1c ? 1 : -1];
typedef char CheckSize_C_vt_003AB4C0[sizeof(CB3HelpBarComponent) == 0x78 ? 1 : -1];
typedef char CheckSize_C_vt_003AB4E0[sizeof(CB3CarouselComponent) == 0x268 ? 1 : -1];
typedef char CheckSize_C_vt_003AB540[sizeof(CB3ChatDisplayComponent) == 0x870 ? 1 : -1];
typedef char CheckSize_C_vt_003AB560[sizeof(CB3BuddyDisplayComponent) == 0xe90 ? 1 : -1];
typedef char CheckSize_C_vt_003AB580[sizeof(C_vt_003AB580) == 0x40 ? 1 : -1];
typedef char CheckSize_C_vt_003AB598[sizeof(C_vt_003AB598) == 0x1c ? 1 : -1];
typedef char CheckSize_C_vt_003AB5A8[sizeof(CB3OnScreenKeyboardComponent) == 0x3220 ? 1 : -1];
typedef char CheckSize_C_vt_003AB5B0[sizeof(C_vt_003AB5B0) == 0x20 ? 1 : -1];

class CWidgetMgr
{
public:
    CWidgetMgr();

    CB3BackgroundComponent  m_w0000;
    CB3SatNavComponent  m_w0070;
    C_vt_003AB4B0  m_w0A60;
    C_vt_003AB4A0  m_w0A7C;
    CB3HeadingComponent  m_w0A98;
    CB3VSelectComponent  m_w0AC4;
    CB3VOptionsSelectComponent  m_w0B9C;
    CB3ScrollVSelectComponent  m_w0C8C;
    C_vt_003AB4F8  m_w0CE8;
    CB3HelpBarComponent  m_w0D08;
    CB3PromptsComponent  m_w0D80;
    C_vt_003AB528  m_w0E38;
    C_vt_003AB5A0  m_w0E70;
    C_vt_003AB5C0  m_w0F08;
    CB3OnScreenKeyboardComponent  m_w0F40;
    CB3ChatDisplayComponent  m_w4160;
    CB3TableComponent  m_w49D0;
    C_vt_003AB590  m_w4A10;
    C_vt_003AB550  m_w4A30;
    C_vt_003AB498  m_w4A70;
    C_vt_003AB548  m_w4AA0;
    C_vt_003AB510  m_w4AD0;
    CB3ConnectionAnimationComponent  m_w4B00;
    CB3BuddyDisplayComponent  m_w4BF0;
    C_vt_003AB508  m_w5A80;
    CB3EventSummaryComponent  m_w5AD0;
    C_vt_003AB598  m_w5B3C;
    C_vt_003AB520  m_w5B58;
    C_vt_003AB570  m_w5D20;
    CB3GlobeComponent  m_w5D60;
    C_vt_003AB4B8  m_w5E20;
    C_vt_003AB5D8  m_w6078;
    CB3CarViewComponent  m_w60C0;
    CB3CarouselComponent  m_w61C0;
    C_vt_003AB578  m_w6428;
    C_vt_003AB488  m_w6468;
    C_vt_003AB5C8  m_w6548;
    CB3PostEventComponent  m_w6620;
    C_vt_003AB580  m_w6828;
    C_vt_003AB478  m_w6868;
    CB3MessageBoxComponent  m_w68F0;
    C_vt_003AB5B0  m_w6ED0;
    C_vt_003AB568  m_w6EF0;
    C_vt_003AB518  m_w7580;
    C_vt_003AB4D8  m_w7634;
};

extern CWidgetMgr g_widgetMgr;          // 0x0054FF30

#endif
