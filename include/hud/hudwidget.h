// In-game HUD widgets: the F04 / I10 family of docs/research/classes.md (vtables 0x3AB2FC-0x3AB3C8).
//
// Every widget is a constant-initialised static object in .data (vptr only, the rest zero), set
// up by an Init() called from the HUD manager (hud_009, 0x52Dxx-0x533xx) and then driven through
// three virtuals:
//   slot 0  Update(float dt)                     ret 4    (base: 0x249B0, an empty `ret 4`)
//   slot 1  UpdateTransition(float t, bool in, int, int)  ret 0x10 (0x4E1B0, shared by almost all)
//   slot 2  Slot2(bool, int, int)                ret 0xC  (0x4E2F0, empty)
// Field names are placeholders unless the evidence is noted.
#ifndef HUD_HUDWIDGET_H
#define HUD_HUDWIDGET_H

#include "core/inobject.h"
#include "debug/entitymgr.h"

#include <stddef.h>          // wchar_t (not a built-in type in VC 7.1 by default)

#include "hud/hudmath.h"
#include "track/texdict.h"
#include "cg1/twod.h"
#include "cg1/font.h"                   // CFont (g_hudFont)
#include "cg1/spriteview.h"             // CSpriteView (CHudView::Reset)
#include "cg1/wstring.h"
#include "frontend/feheap.h"            // CFeTexDict (CHudView::AllocSprite / FreeSprite)
#include "frontend/fespritecore.h"      // CFeSprite (CHudSprite::SetImage / SetText are its members)
#include "cg1/fenode.h"                 // CFeNode (CSpriteLayer::CreateNode is AddChildAt)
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
    // pos = anchor - size * pivot. Expanded in 0x585B0 CB3HUDScore::Refresh (esc51): the by-reference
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
    // context (timer, owner pointer, last value), colour = g_hudManager.barColour. Parameter order (origin first)
    // from the caller's set-up order (0x4EDC0); it gives the game's ESI/EDX homes.
    void SetPopupBar(const CVec2 *origin, const CVec2 *extent, const CVec2 *scale, void *ctx);

    // Show part of a texture in this sprite: CFeSprite::SetImage 0x001C19A0 (frontend/fespritecore.h;
    // ret 0x18, size in ECX, pivot in EDI, uv1 in EDX). esc230: a __forceinline view, not a second
    // function: an out-of-line HUD name had no body outside B3_MVP, so the final link called a trap.
    // Harness stand-ins define CFeSprite::SetImage. The view is not neutral for every caller: where it cost
    // a MATCH (0x4F880, 0x4F630, 0x51650, 0x51970, 0x59BD0, 0x5A3F0) the caller calls
    // ((CFeSprite *)spr)->SetImage/SetText directly, which keeps the old out-of-line call's code.
    __forceinline void SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                                struct CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
    {
        ((CFeSprite *)this)->SetImage(pos, pivot, size, colour, texture, uv0, uv1, flags);
    }

    // Lay out a text string in this sprite: CFeSprite::SetText 0x000F68E0 (`this` and seven more on
    // the stack, ret 0x20; text in EAX, pivot in ECX). esc230: a __forceinline view (see SetImage).
    __forceinline void SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const wchar_t *text, unsigned char flags, float maxWidth)
    {
        ((CFeSprite *)this)->SetText(pos, pivot, colour, colour2, height, scale, (const unsigned short *)text, flags, maxWidth);
    }

    // Lay out a prompt string in a font (0x0005AA60, not decompiled yet): this=EDI, font=EAX,
    // text=ECX, the rest on the stack (ret 0x24).
    void SetPromptText(struct CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth);
    // (esc68) No SetFontText view here: call ((CFeSpriteDef *)spr)->SetupFontText (frontend/feicons.h).
    // A second name for 0x1C1B20 became an /ALTERNATENAME alias in the final link, and an alias target
    // keeps its declared convention (this=ECX, all on the stack) instead of the game's ESI/EAX/XMM2.
};

// A sprite layer (CHudView::layer): hands out root nodes (0x001C15A0).
struct CPoolHeader;
struct CPoolNode;
struct CSpriteLayer
{
    char         pad[0x40];
    CPoolHeader *pool;      // 0x40
    CPoolNode   *used;      // 0x44

    // CGt2dFrame::AddChildAt 0x001C15A0 (cg1/fenode.h): this=EDX, pos=EDI, scale=ESI, colour on the stack
    // (ret 4). esc230: a __forceinline view (the HUD name had no body outside B3_MVP).
    __forceinline CHudSprite *CreateNode(const CVec2 &pos, const CVec2 &scale, const CVec4 &colour)
    {
        return (CHudSprite *)((CGt2dFrame *)this)->AddChildAt(&pos, &scale, &colour);
    }
};

// A view's sprite pool record (CHudView::pools, 16 bytes); bit 0 of the first word hides the
// pool's sprites.
struct CHudPoolRec
{
    unsigned int flags;                 // 0x00
    int          pad04[2];
    int          layer;                 // 0x0C (CB3HUD::m_64, set by AdjustScalingForSplitScreen)
};

// A player's HUD sprite pools (the cg1 2D library's sprite view, render/eatrax.h), at
// CB3HUD+0x14. AllocSprite/FreeSprite take this object.
struct CHudView
{
    char          pad00[0x14];
    CSpriteLayer *layer;        // 0x14 (root nodes come from here, 0x1C15A0)
    char          pad18[0x2C - 0x18];
    CHudPoolRec  *pools;        // 0x2C 16-byte pool records, indexed by CB3HUDComponent::m_poolId
    // 0x001C67D0 (first=EAX, this=ECX, count on the stack, ret 4) is CSpriteView::Render
    // (cg1/spriteview.h). esc230: a __forceinline view (the HUD name had no body outside B3_MVP).
    __forceinline void Render(int firstPool, int count) { ((CSpriteView *)this)->Render(firstPool, count); }
    // 0x001C66F0 (this=EAX): CSpriteView::Reset (cg1/spriteview.h); forwarder, no final-link alias (esc54).
    void        Reset() { ((CSpriteView *)this)->Reset(); }
    // The 2D library's methods on this object (src/cg1/render2d/render2d_006.cpp):
    // CFeTexDict::Alloc 0x001C6850 (this=ECX, pool=EAX, parent on the stack, ret 4) and
    // CFeTexDict::Free(int pool, void *spr) 0x001C68C0 (spr=EAX, pool=ECX, this on the stack, ret 4).
    CHudSprite *AllocSprite(int pool, CHudSprite *parent)
    {
        return (CHudSprite *)((CFeTexDict *)this)->Alloc((int)parent, pool);
    }
    void        FreeSprite(int pool, CHudSprite *spr) { ((CFeTexDict *)this)->Free(pool, spr); }
    void        MoveSprite(CHudSprite *spr, int fromPool, int toPool);  // 0x000487A0 (this on the stack, spr=EAX, from=EDX, to=ECX, ret 4; src/render/C_vt_003AB368.cpp)
};

// One per local player, 0x70 bytes, at CB3HUDManager + player * 0x70. GetAlignPos (0x53BE0) and
// CB3HUDComponent::Register (0x53DE0) address it as `owner + player * 0x70`; the widgets reach the
// sprite pools at +0x14 (`lea ecx,[owner + player * 0x70 + 0x14]`).
struct CB3HUD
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
    class CB3HUDComponent *widgets;  // 0x68 registered widgets (CB3HUDComponent::m_next)
    char          pad6C[0x70 - 0x6C];

    CVec2 GetAlignPos(int anchor);                                // 0x00053BE0 (hud_010)
    CVec2 PivotPos(const CVec2 &pivot);                         // 0x00053C90 (hud_010)
    void  SetState(int state);                                  // 0x00053D20 (this=EDI, state=EAX)
    void  Update(float dt);                                     // 0x00053970 (this=EAX, ret 4; hud_009)
    void  SetWidgetsFade(float t);                              // 0x00053A10 (this=EDI, ret 4; hud_009)
    void  FreeSprites();                                        // 0x00053B70 (this=EDI; hud_009)
    void  ResetView();                                          // 0x000538B0 (this=EDI; hud_009): frees the sprites, rescales the view to the safe area, state 5/6
    void  SetRoot(CVec2 *pos, CVec2 *size);                     // 0x00053AA0 (hud_009)
};
typedef char CheckSize_CHudPlayer[sizeof(CB3HUD) == 0x70 ? 1 : -1];

struct CB3HUDManager
{
    CB3HUD players[2];      // 0x000
    char       padE0[0xF0 - 0xE0];  // 0x0E0 letterbox flag byte (HudLetterboxFlag, hud/letterboxwidget.h)
    // The HUD palette, filled by Construct (0x526C0). The widgets read it by absolute address
    // (push 0x54FA30 = &g_hudManager.white); as members of g_hudManager, not separate globals (esc130).
    // Values as Construct sets them (RGBA / 255); the names come from the users, not the colours.
    CVec4      colourF0;        // 0x0F0 (255, 255, 220, 255) cream
    CVec4      barColour;       // 0x100 0x54FA00 (1, 1, 1, 1) white (was g_hudBarColour)
    CVec4      textColour;      // 0x110 0x54FA10 (249, 249, 128) pale yellow; font text: awards, ... (was g_hudTextColour)
    CVec4      colourHi;        // 0x120 0x54FA20 (240, 120, 0) orange (was g_hudColourHi)
    CVec4      white;           // 0x130 0x54FA30 (141, 185, 255) light blue, not white (was g_hudWhite)
    CVec4      colourMid;       // 0x140 0x54FA40 (194, 41, 35) red; hud_016 timer blink (was g_hudColourMid)
    CVec4      colourLo;        // 0x150 0x54FA50 (249, 240, 40) yellow (was g_hudColourLo)
    CVec4      colour160;       // 0x160 (0, 0, 0, 0.75) shadow
    int        layoutMode;      // 0x170 number of player views (2 = split screen: widgets scale to 0.75)
    int        m_174;           // 0x174 the game mode's HUD layout (CTaskMode::HudLayout)
    int        m_178;           // 0x178 set-up stage (0x17 once CB3HUDManager::Setup has run)

    void Update(float dt);      // 0x000535E0 (this=EBX, ret 4): updates each view (0x53970)
    void Render();              // 0x000536C0 (this=EBX)
    void Shutdown();            // 0x00053660 (this=EBX; hud_009)
    void Construct();           // 0x000526C0 (this=EDI): attaches the static widgets, sets up the two views and the palette
    bool Setup();               // 0x00052AB0 (this=EBX): frees the views' widgets, lays the views out, creates the layout widgets
    void PrepareNormalComponents();     // 0x00052D50 (this=EDI)
    void SetViews(int count);   // 0x00053700 (this=EAX, count=ECX): lays out 1 or 2 player views
};
// A widget's first 16 bytes as the HUD manager's set-up touches them (CB3HUDComponent: vptr, m_owner, m_root, m_next).
// The widgets are the HUD's static instances (hud_001..hud_016); placeholder names by address.
struct SHudWidgetHdr
{
    void        *vptr;
    struct CB3HUDManager *owner;
    struct CHudSprite *root;
    class CB3HUDComponent *next;
};

extern CB3HUDManager  g_hudManager;                     // 0x0054F900
extern float g_hudSafeBottom;           // 0x0054FA94
extern float g_hudSafeRight;            // 0x0054FA98

class CB3HUDComponent
{
public:
    virtual void Update(float dt) {}
    virtual void UpdateTransition(float t, bool fadeIn, int a, int b);     // 0x0004E1B0
    virtual void Slot2(bool on, int state, int prevState);                    // 0x0004E2F0 (empty)

    bool Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags);   // 0x0004E100
    void SetVisible(bool show);         // 0x0004E300 (this=EDI, ret 4): shows or hides the pools
    void AdjustScalingForSplitScreen();               // 0x0004E360 (this=EAX)
    void Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nTexts);          // 0x00053DE0

    CB3HUDManager        *m_owner;       // 0x04
    CHudSprite  *m_root;        // 0x08
    CB3HUDComponent  *m_next;        // 0x0C next widget in the view's list
    short        m_poolId;      // 0x10
    short        m_nPools;      // 0x12
    int          m_flags;       // 0x14
    int          m_anchor;      // 0x18
    char         m_player;      // 0x1C
};

void DrawSplitBar(CHudSprite *spr, void *ctx);                    // 0x00048430
void HudDrawBoostIcon(CHudSprite *spr, void *ctx);              // 0x0004FCA0 (hud_003)

// Texture binding for HUD batches is the 2D library's Set2DTexture (include/cg1/twod.h; the same
// inline is in 0x4FCA0 and 0x1C1A60).
extern CTexture *g_boostTexture;        // 0x004607C0

// Flush the 2D queue in a blend mode (0x001C82E0: mode=ESI). The polygon 0x001C7710 (was HudDrawPoly here)
// is Draw2DTexturedStrip (cg1/twod.h, the game's order; esc100). esc230: the HUD's name for Set2DMode
// (cg1/twod.h), a __forceinline view; harness stand-ins define Set2DMode.
__forceinline void HudFlush(int mode) { Set2DMode(mode); }

// The HUD's texture dictionary (CTexDict, include/track/texdict.h).
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0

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
// esc656 (tools/paramswap.py): the names follow the definition (C_vt_003AB368.cpp); they were (texSize, size,
// topLeft) here, the same types in another order, which links and passes each argument for the other role.
CUVRect MakeUVRect(const CVec2 &topLeft, const CVec2 &size, const CVec2 &texSize);

// Decimal formatting is IntToWStr (0x001B2EF0, include/cg1/wstring.h; was FormatNumber here).

// ---- globals owned by other TUs (MERGE ITEM: move next to their owners) ----

// The current mode (g_game.current, a CLink), g_game.series (event at +0xC) and
// CB3Game::IsShowingReplay are in include/game/raceobj.h.
bool IsBonusEvent(unsigned __int64 id); // 0x001585A0 (cdecl)

// The player's input device: the CPad (include/game/input.h) of each local player.
typedef CPad CPlayerInput;
#define g_playerInputs IN_OBJECT(g_world, 0x12dc40, CPlayerInput ***)  // 0x0073C640
#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200 (= g_timeNow, the pad activity clock)
// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).
#ifndef OWN_g_hudShowIcon
#define g_hudShowIcon IN_OBJECT(g_game, 0x703c, bool *)  // 0x004AE1DC
#else
extern bool g_hudShowIcon;  // 0x004AE1DC (config/inobject_keep.txt)
#endif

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

// CFont (baseline at 0x10, glyph buckets): include/cg1/font.h, shared with render/eatrax.h.
extern struct CFont *g_font;  // 0x004D6180
#define g_hudFont IN_OBJECT(g_font, 0, CFont **)  // 0x004D6180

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
extern int g_hudMaxTexts;               // 0x004A1D38 largest per-view counts (CB3HUDComponent::Register)
extern int g_hudMaxSprites;             // 0x004A1D3C
extern int g_hudMaxPools;               // 0x004A1D40
extern float g_hudGridRight;            // 0x0054F374
extern float g_hudGridLeft;             // 0x0054F394
// The HUD palette (0x54FA00..0x54FA5F) is CB3HUDManager's colour members (g_hudManager.barColour ...), not separate globals:
// it lies inside g_hudManager (0x54F900, 0x180 bytes), mvploop35, esc130.

#endif
