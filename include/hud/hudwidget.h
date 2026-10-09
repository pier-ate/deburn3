// In-game HUD widgets: the F04 / I10 family of docs/research/classes.md (vtables 0x3AB2FC-0x3AB3C8).
//
// Every widget is a constant-initialised static object in .data (vptr only, the rest zero), set
// up by an Init() called from the HUD manager (hud_009, 0x52Dxx-0x533xx) and then driven through
// three virtuals:
//   slot 0  Update(float dt)                     ret 4    (base: 0x249B0, an empty `ret 4`)
//   slot 1  SetFade(float t, bool in, int, int)  ret 0x10 (0x4E1B0, shared by almost all)
//   slot 2  Slot2(bool, int, int)                ret 0xC  (0x4E2F0, empty)
// Field names are placeholders unless the evidence is noted.
#ifndef HUD_HUDWIDGET_H
#define HUD_HUDWIDGET_H

#include "debug/entitymgr.h"

#include <stddef.h>          // wchar_t (not a built-in type in VC 7.1 by default)

#include "hud/hudmath.h"
#include "track/texdict.h"
#include "cg1/twod.h"
#include "cg1/wstring.h"
#include "frontend/feheap.h"            // CFeTexDict (CHudView::AllocSprite / FreeSprite)
#include "core/textbank.h"
#include "hud/racestate.h"
#include "game/raceobj.h"
#include "game/input.h"

struct CHudSprite;

typedef void (*HudDrawFn)(CHudSprite *spr, void *ctx);

// A sprite/text node from a view's pool (0x1C6850 returns node+8).
struct CHudSprite
{
    CVec2        pos;           // 0x00
    CVec2        size;          // 0x08 (scale for root nodes)
    CVec4        colour;        // 0x10
    float        u;             // 0x20 texture scale/offset used by the bar draw callback
    float        v;             // 0x24
    char         pad28[0x30 - 0x28];
    CVec2        textScale;     // 0x30 font text: 2 / size (awards)
    CHudSprite  *parent;        // 0x38
    HudDrawFn    draw;          // 0x3C custom draw callback (0x48430 bar, 0x4FCA0 ...)

    // Placement as a header inline (the HUD twin of CFeSprite::Place in frontend/C_vt_003AB5D8.h):
    // pos = anchor - size * pivot. Expanded in 0x585B0 CBarWidget::Refresh (esc51): the by-reference
    // arguments live across the expanded body, which gives the game's extra temporary slots.
    void Place(const CVec2 &anchor, const CVec2 &pivot, const CVec2 &sz, const CVec4 &c, HudDrawFn fn)
    {
        pos = anchor - sz * pivot;
        size = sz;
        colour = c;
        draw = fn;
    }

    // 0x0004E3B0 (this on the stack, extent=ECX, scale=EDX, origin=ESI, ctx=EDI, ret 4; C_vt_003AB32C):
    // a pop-up bar: size = extent, pos = origin - extent * scale, u/v/+0x28 hold the draw callback's
    // context (timer, owner pointer, last value), colour = g_hudBarColour.
    void SetPopupBar(const CVec2 *extent, const CVec2 *scale, const CVec2 *origin, void *ctx);

    // Show part of a texture in this sprite (0x001C19A0). Member function (ret 0x18); size in ECX,
    // pivot in EDI and uv1 in EDX. Declared in this order (pivot second) so that LTCG homes pivot
    // in EDI like the game (front-end/C_vt_003AB5D8.h has the same declaration).
    void SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                  struct CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags);

    // Lay out a text string in this sprite (0x000F68E0). Member function: under LTCG `this`
    // went to the stack but the callee-pop `ret 0x20` stayed; text arrives in EAX, pivot in ECX.
    void SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                 float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                 const wchar_t *text);

    // Lay out a string in a font (0x001C1B20, the 2D library; frontend/feicons.h's
    // CFeSpriteDef::SetupFontText). this=ESI, font=EAX, height=XMM2, the rest on the stack
    // (ret 0x14). MERGE ITEM: CHudSprite and CFeSpriteDef are the same 2D-library sprite.
    // Lay out a prompt string in a font (0x0005AA60, not decompiled yet): this=EDI, font=EAX,
    // text=ECX, the rest on the stack (ret 0x24).
    void SetPromptText(struct CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                       const CVec4 *colour, int a, int b, int c, float height, int d, float maxWidth);

    void SetFontText(struct CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                     const CVec4 *colour, const wchar_t *text, HudDrawFn draw, float height);
};

// A sprite layer (CHudView::layer): hands out root nodes (0x001C15A0).
struct CPoolHeader;
struct CPoolNode;
struct CSpriteLayer
{
    char         pad[0x40];
    CPoolHeader *pool;      // 0x40
    CPoolNode   *used;      // 0x44

    // this=EDX, pos=EDI, scale=ESI, colour on the stack (ret 4).
    CHudSprite *CreateNode(const CVec2 &pos, const CVec2 &scale, const CVec4 &colour);
};

// A view's sprite pool record (CHudView::pools, 16 bytes); bit 0 of the first word hides the
// pool's sprites.
struct CHudPoolRec
{
    unsigned int flags;                 // 0x00
    int          pad04[2];
    int          layer;                 // 0x0C (CHudPlayer::m_64, set by SetPoolLayers)
};

// A player's HUD sprite pools (the cg1 2D library's sprite view, render/eatrax.h), at
// CHudPlayer+0x14. AllocSprite/FreeSprite take this object.
struct CHudView
{
    char          pad00[0x14];
    CSpriteLayer *layer;        // 0x14 (root nodes come from here, 0x1C15A0)
    char          pad18[0x2C - 0x18];
    CHudPoolRec  *pools;        // 0x2C 16-byte pool records, indexed by CHudWidget::m_poolId
    // 0x001C67D0 (first=EAX, this=ECX, count on the stack, ret 4) is CSpriteView::Render
    // (render/eatrax.h, whose CFont clashes with this header's). MERGE ITEM: forward it once the two
    // CFonts are one.
    void        Render(int firstPool, int count);
    void        Reset();                // 0x001C66F0 (this=EAX; CSpriteView::Reset, render/eatrax.h)
    // The 2D library's methods on this object (src/cg1/render2d/render2d_006.cpp):
    // CFeTexDict::Alloc 0x001C6850 (this=ECX, pool=EAX, parent on the stack, ret 4) and
    // CFeTexDict::Free 0x001C68C0 (spr=EAX, pool=ECX, this on the stack, ret 4).
    CHudSprite *AllocSprite(int pool, CHudSprite *parent)
    {
        return (CHudSprite *)((CFeTexDict *)this)->Alloc(pool, (int)parent);
    }
    void        FreeSprite(int pool, CHudSprite *spr) { ((CFeTexDict *)this)->Free(spr, pool); }
    void        MoveSprite(CHudSprite *spr, int fromPool, int toPool);  // 0x000487A0 (this on the stack, spr=EAX, from=EDX, to=ECX, ret 4; src/render/C_vt_003AB368.cpp)
};

// One per local player, 0x70 bytes, at CHud + player * 0x70. AnchorPos (0x53BE0) and
// CHudWidget::Register (0x53DE0) address it as `owner + player * 0x70`; the widgets reach the
// sprite pools at +0x14 (`lea ecx,[owner + player * 0x70 + 0x14]`).
struct CHudPlayer
{
    float         fade;         // 0x00 seconds left of a state change (SetState queues meanwhile)
    int           state;        // 0x04 HUD state (0..5; indexes g_hudStateMasks)
    int           prevState;    // 0x08
    int           pending;      // 0x0C queued state (6 = none)
    int           player;       // 0x10
    CHudView      view;         // 0x14
    int           viewNumPools; // 0x44 (the view's pool count, CSpriteView +0x30)
    CVec2         rectMin;      // 0x48 view rectangle
    CVec2         rectMax;      // 0x50
    int           nPools;       // 0x58 pool, sprite and text counts of the registered widgets
    int           nSprites;     // 0x5C
    int           nTexts;       // 0x60
    int           m_64;         // 0x64 copied into every pool record's +0xC (0x4E360)
    class CHudWidget *widgets;  // 0x68 registered widgets (CHudWidget::m_next)
    char          pad6C[0x70 - 0x6C];

    CVec2 AnchorPos(int anchor);                                // 0x00053BE0 (hud_010)
    CVec2 PivotPos(const CVec2 &pivot);                         // 0x00053C90 (hud_010)
    void  SetState(int state);                                  // 0x00053D20 (this=EDI, state=EAX)
    void  Update(float dt);                                     // 0x00053970 (this=EAX, ret 4; hud_009)
    void  SetWidgetsFade(float t);                              // 0x00053A10 (this=EDI, ret 4; hud_009)
    void  FreeSprites();                                        // 0x00053B70 (this=EDI; hud_009)
    void  ResetView();                                          // 0x000538B0 (this=EDI; hud_009): frees the sprites, rescales the view to the safe area, state 5/6
    void  SetRoot(CVec2 *pos, CVec2 *size);                     // 0x00053AA0 (hud_009)
};
typedef char CheckSize_CHudPlayer[sizeof(CHudPlayer) == 0x70 ? 1 : -1];

struct CHud
{
    CHudPlayer players[3];      // 0x000
    char       pad150[0x170 - 0x150];
    int        layoutMode;      // 0x170 number of player views (2 = split screen: widgets scale to 0.75)
    int        m_174;           // 0x174 the game mode's HUD layout (CTaskMode::HudLayout)
    int        m_178;           // 0x178 set-up stage (0x17 once CHud::Setup has run)

    void Update(float dt);      // 0x000535E0 (this=EBX, ret 4): updates each view (0x53970)
    void Render();              // 0x000536C0 (this=EBX)
    void Shutdown();            // 0x00053660 (this=EBX; hud_009)
    void Construct();           // 0x000526C0 (this=EDI): attaches the static widgets, sets up the two views and the palette
    bool Setup();               // 0x00052AB0 (this=EBX): frees the views' widgets, lays the views out, creates the layout widgets
    void PrepareNormalComponents();     // 0x00052D50 (this=EDI)
    void SetViews(int count);   // 0x00053700 (this=EAX, count=ECX): lays out 1 or 2 player views
};
// A widget's first 16 bytes as the HUD manager's set-up touches them (CHudWidget: vptr, m_owner, m_root, m_next).
// The widgets are the HUD's static instances (hud_001..hud_016); placeholder names by address.
struct SHudWidgetHdr
{
    void        *vptr;
    struct CHud *owner;
    struct CHudSprite *root;
    class CHudWidget *next;
};

extern CHud  g_hud;                     // 0x0054F900
extern float g_hudSafeBottom;           // 0x0054FA94
extern float g_hudSafeRight;            // 0x0054FA98

class CHudWidget
{
public:
    virtual void Update(float dt) {}
    virtual void SetFade(float t, bool fadeIn, int a, int b);     // 0x0004E1B0
    virtual void Slot2(bool on, int state, int prevState);                    // 0x0004E2F0 (empty)

    bool Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags);   // 0x0004E100
    void SetVisible(bool show);         // 0x0004E300 (this=EDI, ret 4): shows or hides the pools
    void SetPoolLayers();               // 0x0004E360 (this=EAX)
    void Register(int player, CHud *owner, int nPools, int nSprites, int nTexts);          // 0x00053DE0

    CHud        *m_owner;       // 0x04
    CHudSprite  *m_root;        // 0x08
    CHudWidget  *m_next;        // 0x0C next widget in the view's list
    short        m_poolId;      // 0x10
    short        m_nPools;      // 0x12
    int          m_flags;       // 0x14
    int          m_anchor;      // 0x18
    char         m_player;      // 0x1C
};

void HudDrawBar(CHudSprite *spr, void *ctx);                    // 0x00048430
void HudDrawBoostIcon(CHudSprite *spr, void *ctx);              // 0x0004FCA0 (hud_003)

// Texture binding for HUD batches is the 2D library's Set2DTexture (include/cg1/twod.h; the same
// inline is in 0x4FCA0 and 0x1C1A60).
extern CTexture *g_boostTexture;        // 0x004607C0

// Queue a polygon (0x001C7710: pos=EAX, colour=ECX, the rest on the stack, cdecl) and flush the
// queue in a blend mode (0x001C82E0: mode=ESI).
void HudDrawPoly(CHudSprite *spr, int n, const CVec2 *uv, const CVec2 *pos, const CVec4 *colour);
void HudFlush(int mode);

// The HUD's texture dictionary (CTexDict, include/track/texdict.h).
extern CTexDict *g_hudTextures;         // 0x004D1FE0

// A texture sub-rectangle in UV space, built from texel coordinates (ctor 0x0004D990): its four
// corners (u0,v0), (u1,v1), (u1,v0), (u0,v1), where uv1 = (topLeft + size) / texSize.
struct CUVRect                          // 0x20 bytes
{
    CVec2 uv0;                          // +0x00 top-left
    CVec2 uv1;                          // +0x08 bottom-right
    CVec2 uv2;                          // +0x10 top-right
    CVec2 uv3;                          // +0x18 bottom-left

    CUVRect(const CVec2 &texSize, const CVec2 &topLeft, const CVec2 &size);
    CUVRect() {}
};
// 0x4D990 as the game compiled it: cdecl, hidden return slot first (the caller pushes the static's address),
// topLeft on the stack, texSize=ECX, size=EDX.
CUVRect MakeUVRect(const CVec2 &texSize, const CVec2 &size, const CVec2 &topLeft);

// Decimal formatting is IntToWStr (0x001B2EF0, include/cg1/wstring.h; was FormatNumber here).

// ---- globals owned by other TUs (MERGE ITEM: move next to their owners) ----

// The current mode (g_race.current, a CLink), g_race.series (event at +0xC) and
// CRaceObj::IsShowingReplay are in include/game/raceobj.h.
bool IsBonusEvent(unsigned __int64 id); // 0x001585A0 (cdecl)

// The player's input device: the CPad (include/game/input.h) of each local player.
typedef CPad CPlayerInput;
extern CPlayerInput **g_playerInputs;   // 0x0073C640
extern float g_padTime;                 // 0x004AE200 (= g_timeNow, the pad activity clock)
// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).
extern bool  g_hudShowIcon;             // 0x004AE1DC

// Localised strings: g_textBank->strings[id] (include/core/textbank.h).

enum
{
    TEXT_UNIT_KMH       = 0x7C2,
    TEXT_UNIT_MPH       = 0x7C3,
    TEXT_UNIT_KM        = 0x7C7,
    TEXT_UNIT_MILES     = 0x7C8,
    TEXT_LAP            = 0x7D3,        // lap counter label
    TEXT_BUTTON_PROMPT  = 0x88F,        // hud_006 label next to the button
    TEXT_DISTANCE       = 0x89A,        // distance widget label (hud_004)
    TEXT_BONUS_EVENT    = 0xBE1         // hud_006, shown in bonus events with 2+ players
};

struct CFont
{
    char  pad[0x10];
    float baseline;                     // 0x10
};
extern CFont *g_hudFont;                // 0x004D6180

extern int     g_language;            // 0x0045B9BC (0 and 1 use miles)
// g_minusSign and g_decimalPoint are in include/cg1/wstring.h.

// Signed integer to text (always inlined: hud_004 0x50578, hud_014 0x59C27).
inline wchar_t *FormatInt(wchar_t *out, int value)
{
    if (value < 0) {
        value = -value;
        *out++ = g_minusSign;
    }
    return IntToWStr(out, value, 0, 0);
}

extern CVec2 g_hudAnchors[];           // 0x003FD410, 9 anchor points (fractions of the view)
extern CVec2 g_hudSlideDirs[];         // 0x003FD458, per anchor: direction widgets slide in from
extern const int g_hudStateMasks[];     // 0x00388F78 widget flag mask shown in each HUD state
extern int g_hudMaxTexts;               // 0x004A1D38 largest per-view counts (CHudWidget::Register)
extern int g_hudMaxSprites;             // 0x004A1D3C
extern int g_hudMaxPools;               // 0x004A1D40
extern float g_hudGridRight;            // 0x0054F374
extern float g_hudGridLeft;             // 0x0054F394
#ifdef B3_MVP
// MVP (mvploop35): the HUD palette is not a set of separate globals. 0x54FA00..0x54FA5F lies inside g_hud
// (0x54F900, sizeof 0x17C): CHud::Construct 0x526C0 fills this+0xF0..+0x160 and the widgets read the same
// bytes by absolute address. Separate definitions (hud_009 datadefs) stayed zero, so every HUD sprite got
// alpha 0 and nothing of the race HUD was drawn. MERGE ITEM: make these CHud members (pad150 -> palette).
#define g_hudBarColour  (*(CVec4 *)((char *)&g_hud + 0x100))
#define g_hudTextColour (*(CVec4 *)((char *)&g_hud + 0x110))
#define g_hudColourHi   (*(CVec4 *)((char *)&g_hud + 0x120))
#define g_hudWhite      (*(CVec4 *)((char *)&g_hud + 0x130))
#define g_hudColourMid  (*(CVec4 *)((char *)&g_hud + 0x140))
#define g_hudColourLo   (*(CVec4 *)((char *)&g_hud + 0x150))
#else
extern CVec4 g_hudBarColour;            // 0x0054FA00
extern CVec4 g_hudTextColour;           // 0x0054FA10 (font text: awards, ...)
extern CVec4 g_hudColourHi;            // 0x0054FA20
extern CVec4 g_hudWhite;                // 0x0054FA30
extern CVec4 g_hudColourMid;            // 0x0054FA40 (hud_016 timer blink)
extern CVec4 g_hudColourLo;            // 0x0054FA50
#endif

#endif
