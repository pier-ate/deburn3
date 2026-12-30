// The display during a race (HUD): the base class of its widgets, their sprites, and the HUD of each player.
//
// Every widget (position, lap, speed, boost, ...) is a static object, set up by an Init() called from the HUD
// manager (src/hud/hudmanager.cpp) and then driven through three virtuals (tables 0x3AB2FC-0x3AB3C8):
//   Update(float dt)                              each frame (the base's 0x249B0 does nothing)
//   UpdateTransition(t, fadeIn, state, prevState) sliding or fading in and out (0x4E1B0, used by almost all)
//   StartTransition(on, state, prevState)         when a transition begins (the base's 0x4E2F0 does nothing)
//
// Places and sizes are in the pixels of a 640 x 480 screen. A widget's sprites hang from its root node, which stands at one
// of nine points (EHudAnchor) of the player's safe area: 30 pixels from the sides of the screen, 22 from its top and bottom.
// So x = -30 at the left and x = 30 at the right are the edges of the screen, and y = 14 is 36 below its top.
// The names of the members are ours; a comment says where the use is not known.
#ifndef HUD_HUDWIDGET_H
#define HUD_HUDWIDGET_H

#include "core/inobject.h"
#include "world/entitymgr.h"

#include <stddef.h>          // wchar_t (not a built-in type in VC 7.1 by default)

#include "hud/hudmath.h"
#include "track/texdict.h"
#include "cg1/twod.h"
#include "cg1/font.h"                   // CFont (g_graphicsManager.m_font)
#include "cg1/spriteview.h"             // CSpriteView (CHudView::Reset)
#include "cg1/wstring.h"
#include "frontend/feheap.h"            // CFeSpritePool (CHudView::AllocSprite / FreeSprite)
#include "frontend/fespritecore.h"      // CFeSprite (CHudSprite::SetImage / SetText are its members)
#include "cg1/fenode.h"                 // CGt2dFrame (CreateNode below calls its AddChildAt)
#include "core/textbank.h"
#include "game/racers.h"                 // not hud/playercars.h: the whole car class changes the code of PromptDrawDissolving (0x5C380)
#include "game/b3game.h"
#include "game/input.h"

struct CHudSprite;

// CB3HUD::state: what the player's view shows. Each state has its own widgets (g_hudStateMasks).
enum EHudState
{
    HUDSTATE_NOTHING   = 0,
    HUDSTATE_DRIVING   = 1,
    HUDSTATE_CRASH     = 2,                 // the player's car is wrecked
    HUDSTATE_TAKEDOWN  = 3,                 // the camera shows the player's victim
    HUDSTATE_RACE_OVER = 4,
    HUDSTATE_ALL       = 5,
    HUDSTATE_NONE      = 6                  // CB3HUD::pending: no change waits
};

// CB3HUDComponent::m_flags: the states in which the widget is on the screen, the bits of g_hudStateMasks, and how it comes.
enum EHudFlags
{
    HUDSHOW_DRIVING   = 1,
    HUDSHOW_CRASH     = 2,
    HUDSHOW_TAKEDOWN  = 4,
    HUDSHOW_RACE_OVER = 8,
    HUDFLAG_NO_SLIDE  = 0x10                // it only fades (CB3HUDComponent::UpdateTransition)
};

// CB3HUDComponent::m_anchor: the point of the safe area at which the widget's root stands (g_hudAnchors), and the side from
// which it slides in (g_hudSlideDirs).
enum EHudAnchor
{
    HUDANCHOR_TOP          = 0,
    HUDANCHOR_TOP_LEFT     = 1,
    HUDANCHOR_LEFT         = 2,
    HUDANCHOR_BOTTOM_LEFT  = 3,
    HUDANCHOR_BOTTOM       = 4,
    HUDANCHOR_BOTTOM_RIGHT = 5,
    HUDANCHOR_RIGHT        = 6,
    HUDANCHOR_TOP_RIGHT    = 7,
    HUDANCHOR_SCREEN       = 8              // the corner of the screen itself, without margins; does not slide
};

// The colours of a SetPromptText text (its `style`).
enum EPromptStyle
{
    PROMPTSTYLE_PLAIN  = 0,                 // the sprite's colour
    PROMPTSTYLE_GOLD   = 1,
    PROMPTSTYLE_SILVER = 2,
    PROMPTSTYLE_BRONZE = 3,
    PROMPTSTYLE_RED    = 4,                 // from red to yellow: bad news
    PROMPTSTYLE_INFO   = 5                  // kInfoColourLeft to kInfoColourRight
};

// How a SetPromptText text is drawn (its type).
enum EPromptType
{
    PROMPTTYPE_STILL     = 0,
    PROMPTTYPE_TURNING   = 1,               // by an angle
    PROMPTTYPE_ARRIVING  = 2,               // letter by letter with a bulge that runs along the text
    PROMPTTYPE_DISSOLVING = 3               // the letters hop, fall and fade
};

typedef void (*HudDrawFn)(CHudSprite *spr, void *ctx);

// A sprite/text node from a view's pool (0x1C6850 returns node+8).
struct CHudSprite
{
    CVec2        pos;           // 0x00
    CVec2        size;          // 0x08 (scale for root nodes)
    CVec4        colour;        // 0x10
    float        u;             // 0x20 of a bar (DrawSplitBar): the share of its width that its left end takes, 0 = no end
    float        v;             // 0x24 .. its right end. From +0x20 on each draw callback keeps what it needs (its `ctx`)
    int          m_pad28;          // 0x28
    struct SHudSignStyle *style;        // 0x2C the countdown's text (hud/signstyle.h); other callbacks keep something else here
    CVec2        textScale;     // 0x30 font text: 1 / size or 2 / size (how wide its outline is)
    CHudSprite  *parent;        // 0x38
    HudDrawFn    draw;          // 0x3C custom draw callback (0x48430 bar, 0x4FCA0 ...)

    // Places and sizes the sprite: pos = anchor - size * pivot. The twin of CFeSprite::Place in
    // frontend/scrollbar.h; used by CB3HUDScore::UpdateScoreObject 0x585B0.
    void Place(const CVec2 &anchor, const CVec2 &pivot, const CVec2 &sz, const CVec4 &c, HudDrawFn fn)
    {
        pos = anchor - sz * pivot;
        size = sz;
        colour = c;
        draw = fn;
    }

    // 0x0004E3B0 (this on the stack, extent=ECX, scale=EDX, origin=ESI, ctx=EDI, ret 4; hud/crashcombo.cpp):
    // a pop-up bar: size = extent, pos = origin - extent * scale, u/v/+0x28 hold the draw callback's
    // context (timer, owner pointer, last value), colour = g_hudManager.white. Parameter order (origin first)
    // from the caller's set-up order (0x4EDC0); it gives the game's ESI/EDX homes.
    void SetPopupBar(const CVec2 *origin, const CVec2 *extent, const CVec2 *scale, void *ctx);

    // Show part of a texture in this sprite: CFeSprite::SetImage 0x001C19A0 (frontend/fespritecore.h).
    // Some callers must call ((CFeSprite *)spr)->SetImage or SetText directly instead of through these views
    // (0x4F880, 0x4F630, 0x51650, 0x51970, 0x59BD0, 0x5A3F0).
    __forceinline void SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                                class CGtTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
    {
        ((CFeSprite *)this)->SetImage(pos, pivot, size, colour, texture, uv0, uv1, flags);
    }

    // Lay out a text string in this sprite: CFeSprite::SetText 0x000F68E0.
    __forceinline void SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const wchar_t *text, unsigned char flags, float maxWidth)
    {
        ((CFeSprite *)this)->SetText(pos, pivot, colour, colour2, height, scale, (const unsigned short *)text, flags, maxWidth);
    }

    // Lay out a prompt string in a font (0x0005AA60).
    void SetPromptText(struct CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int style, int sizeIndex, int type, float height, const wchar_t *text, int ignoreSizeCodes, float maxWidth);
    // For text in a given font call ((CFeSpriteDef *)spr)->SetupFontText (0x1C1B20, frontend/feicons.h).
};

struct CPoolHeader;
struct CPoolNode;
// A sprite layer (CHudView::root): hands out root nodes (0x001C15A0).
struct CSpriteLayer
{
    char         pad[0x40];
    CPoolHeader *pool;      // 0x40
    CPoolNode   *used;      // 0x44

    // Add a sprite as a child: CGt2dFrame::AddChildAt 0x001C15A0 (cg1/fenode.h).
    __forceinline CHudSprite *CreateNode(const CVec2 &pos, const CVec2 &scale, const CVec4 &colour)
    {
        return (CHudSprite *)((CGt2dFrame *)this)->AddChildAt(&pos, &scale, &colour);
    }
};

// A view's sprite pool record (CHudView::pools, 16 bytes), the same as CFeHeapLayer (frontend/feheap.h).
struct CHudPoolRec
{
    unsigned int flags;                 // 0x00 how the pool is drawn: 1 hidden, 8 textures without a filter (cg1/render2d/spriteview.cpp has all)
    int          pad04[2];              // the pool's sprites
    int          clipNode;                 // 0x0C the node to whose rectangle the sprites are clipped (CB3HUD::rootFrame), 0 = none
};

// A player's HUD sprite pools (the cg1 2D library's sprite view, render/eatrax.h), at
// CB3HUD+0x14. AllocSprite/FreeSprite take this object.
struct CHudView
{
    char          pad00[0x14];
    CSpriteLayer *root;        // 0x14 (root nodes come from here, 0x1C15A0)
    char          pad18[0x2C - 0x18];
    CHudPoolRec  *pools;        // 0x2C 16-byte pool records, indexed by CB3HUDComponent::m_poolId
    // CSpriteView::Render 0x001C67D0 (cg1/spriteview.h).
    __forceinline void Render(int firstPool, int count) { ((CSpriteView *)this)->Render(firstPool, count); }
    // CSpriteView::Reset 0x001C66F0 (cg1/spriteview.h).
    void        Reset() { ((CSpriteView *)this)->Reset(); }
    // The 2D library's methods on this object (src/cg1/render2d/batch2d.cpp):
    // CFeSpritePool::Alloc 0x001C6850 (this=ECX, pool=EAX, parent on the stack, ret 4) and
    // CFeSpritePool::Free(int pool, void *spr) 0x001C68C0 (spr=EAX, pool=ECX, this on the stack, ret 4).
    CHudSprite *AllocSprite(int pool, CHudSprite *parent)
    {
        return (CHudSprite *)((CFeSpritePool *)this)->Alloc((int)parent, pool);
    }
    void        FreeSprite(int pool, CHudSprite *spr) { ((CFeSpritePool *)this)->Free(pool, spr); }
    void        MoveSprite(CHudSprite *spr, int fromPool, int toPool);  // 0x000487A0 (this on the stack, spr=EAX, from=EDX, to=ECX, ret 4; src/render/hudboostbar.cpp)
};

// One per local player, 0x70 bytes, at CB3HUDManager + player * 0x70. GetAlignPos (0x53BE0) and
// CB3HUDComponent::Register (0x53DE0) address it as `owner + player * 0x70`; the widgets reach the
// sprite pools at +0x14 (`lea ecx,[owner + player * 0x70 + 0x14]`).
struct CB3HUD
{
    float         fade;         // 0x00 seconds left of a state change (SetState queues meanwhile), -1 when there is none
    int           state;        // 0x04 HUDSTATE_ (indexes g_hudStateMasks)
    int           prevState;    // 0x08
    int           pending;      // 0x0C queued state, HUDSTATE_NONE for none
    int           player;       // 0x10
    CHudView      view;         // 0x14
    int           viewNumPools; // 0x44 (the view's pool count, CSpriteView +0x30)
    CVec2         rectMin;      // 0x48 view rectangle
    CVec2         rectMax;      // 0x50
    int           nPools;       // 0x58 how many pools, sprites and nodes the registered widgets need
    int           nSprites;     // 0x5C
    int           nNodes;       // 0x60 (CGt2dFrame)
    int           rootFrame;         // 0x64 with two players a node (CGt2dFrame *) as large as the player's half of the screen, else 0
    class CB3HUDComponent *widgets;  // 0x68 registered widgets (CB3HUDComponent::m_next)
    char          pad6C[0x70 - 0x6C];

    CVec2 GetAlignPos(int anchor);                                // 0x00053BE0
    CVec2 PivotPos(const CVec2 &pivot);                         // 0x00053C90
    void  SetState(int state);                                  // 0x00053D20 (this=EDI, state=EAX)
    void  Update(float dt);                                     // 0x00053970 (this=EAX, ret 4; hud/hudmanager)
    void  SetWidgetsFade(float t);                              // 0x00053A10 (this=EDI, ret 4; hud/hudmanager)
    void  FreeSprites();                                        // 0x00053B70 (this=EDI; hud/hudmanager)
    void  ResetView();                                          // 0x000538B0 (this=EDI; hud/hudmanager): frees the sprites, rescales the view to the safe area, state HUDSTATE_NOTHING
    void  SetRoot(CVec2 *pos, CVec2 *size);                     // 0x00053AA0 (hud/hudmanager)
};
typedef char CheckSize_CHudPlayer[sizeof(CB3HUD) == 0x70 ? 1 : -1];

// The HUD of the race: one CB3HUD for each player on this console, and the colours the widgets share. The one is g_hudManager;
// which widgets it sets up depends on the game mode (hudLayout).
struct CB3HUDManager
{
    CB3HUD players[2];      // 0x000
    bool       letterbox;       // 0x0E0 the letterbox is set up (hud/letterbox.cpp)
    char       padE1[0xF0 - 0xE1];
    // The HUD palette, filled by Construct (0x526C0). Values as Construct sets them (RGBA / 255).
    CVec4      cream;        // 0x0F0 (255, 255, 220, 255) cream
    CVec4      white;       // 0x100 0x54FA00 (1, 1, 1, 1) white
    CVec4      textColour;      // 0x110 0x54FA10 (249, 249, 128) pale yellow; font text: awards, ...
    CVec4      orange;        // 0x120 0x54FA20 (240, 120, 0) orange
    CVec4      lightBlue;           // 0x130 0x54FA30 (141, 185, 255) light blue
    CVec4      red;       // 0x140 0x54FA40 (194, 41, 35) red; the timer's blink (hud/timer.cpp)
    CVec4      yellow;        // 0x150 0x54FA50 (249, 240, 40) yellow
    CVec4      shadowColour;       // 0x160 (0, 0, 0, 0.75) shadow
    int        numViews;        // 0x170 number of player views (2 = split screen: widgets scale to 0.75)
    int        hudLayout;           // 0x174 the game mode's HUD layout (CB3StageLogic::GetHUDType)
    int        setupStage;           // 0x178 set-up stage (LOADSTEP_READY, 0x17, once CB3HUDManager::Setup has run)

    void Update(float dt);      // 0x000535E0 (this=EBX, ret 4): updates each view (0x53970)
    void Render();              // 0x000536C0 (this=EBX)
    void Shutdown();            // 0x00053660 (this=EBX; hud/hudmanager)
    void Construct();           // 0x000526C0 (this=EDI): attaches the static widgets, sets up the two views and the palette
    bool Setup();               // 0x00052AB0 (this=EBX): frees the views' widgets, lays the views out, creates the layout widgets
    void PrepareNormalComponents();     // 0x00052D50 (this=EDI)
    void SetViews(int count);   // 0x00053700 (this=EAX, count=ECX): lays out 1 or 2 player views
    void SetFullScreenArea();   // inline in hud/hudmanager.cpp: the first player's safe area on the full screen
};
// A widget's first 16 bytes as the HUD manager's set-up touches them (CB3HUDComponent: vptr, m_owner, m_root, m_next).
// The widgets are the HUD's static instances (src/hud/), named by address.
struct SHudWidgetHdr
{
    void        *vptr;
    struct CB3HUDManager *owner;
    struct CHudSprite *root;
    class CB3HUDComponent *next;
};

extern CB3HUDManager  g_hudManager;                     // 0x0054F900

// The base of the HUD's widgets. The objects are static; one is in use while it stands in the list of its player's CB3HUD.
class CB3HUDComponent
{
public:
    virtual void Update(float dt) {}
    virtual void UpdateTransition(float t, bool fadeIn, int state, int prevState);     // 0x0004E1B0
    virtual void StartTransition(bool on, int state, int prevState);                    // 0x0004E2F0 (empty)

    bool Init(int nPools, int player, int nSprites, int nNodes, int anchor, int flags);   // 0x0004E100
    void SetVisible(bool show);         // 0x0004E300 (this=EDI, ret 4): shows or hides the pools
    void AdjustScalingForSplitScreen();               // 0x0004E360 (this=EAX): scales nothing; clips the pools to the player's half
    void Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nNodes);          // 0x00053DE0

    CB3HUDManager        *m_owner;       // 0x04
    CHudSprite  *m_root;        // 0x08
    CB3HUDComponent  *m_next;        // 0x0C next widget in the view's list
    short        m_poolId;      // 0x10
    short        m_nPools;      // 0x12
    int          m_flags;       // 0x14
    int          m_anchor;      // 0x18
    char         m_player;      // 0x1C

    // The textures of the HUD (below) for its other files.
    static CGtTexture **BoostFireOverTextures() { return mapBoostFireOverTextures; }
    static CGtTexture  *HUDAftertouchTexture() { return mpHUDAftertouchTexture; }
    static CGtTexture  *BoostBlueFlameTexture() { return mpBoostBlueFlameTexture; }
    static CGtTexture **BoostFireCoreTextures() { return mapBoostFireCoreTextures; }
    static CGtTexture **BoostFireEdgeTextures() { return mapBoostFireEdgeTextures; }
    static CGtTexture **IconTextures() { return mapIconTextures; }
    static CGtTexture  *BoostBitsTexture() { return mpBoostBitsTexture; }
    static CGtTexture  *HUDBackgroundTexture() { return mpHUDBackgroundTexture; }
    static CGtTexture  *BoostStarsTexture() { return mpBoostStarsTexture; }

private:
    // Names, type and `private` are the original's: together they give the order in memory (final-link.md "pb3").
    static CGtTexture *mapBoostFireOverTextures[20];    // 0x00460770 "boostfireover%02d", the glow
    static CGtTexture *mpHUDAftertouchTexture;          // 0x004607C0 "Aftertouch"
    static CGtTexture *mpBoostBlueFlameTexture;         // 0x004607C4 "boostearnflame"
    static CGtTexture *mapBoostFireCoreTextures[30];    // 0x004607C8 "boostfirecore%02d", the flame's tiles
    static CGtTexture *mpHealthBarTexture;              // 0x00460840 "health_bar"
    static CGtTexture *mpBoostFlareTexture;             // 0x00460844 "boostflare"
    static CGtTexture *mapBoostFireEdgeTextures[41];    // 0x00460848 "boostfireedge%02d", the flame's tongues
    static CGtTexture *mapIconTextures[17];             // 0x004608F0 the icons of the awards, the lap times and the score lists, in the order of g_signNames
    static CGtTexture *mpHUDTexture;                    // 0x00460934 "hud"
    static CGtTexture *mpBoostBitsTexture;              // 0x00460938 "boostbits"
    static CGtTexture *mpHUDBackgroundTexture;          // 0x0046093C "hud_element01"
    static CGtTexture *mpBoostStarsTexture;             // 0x00460940 "hud_boost_stars": the pips (left half) and the star (right half)

    friend void HudResetSigns();
    friend bool HudLoadSignTextures();
};

// 0x00048430 (render/hudbar.cpp). The dark bar behind a text. The sprite's u and v are the shares of its width that the left
// and the right end of the texture take; 0 = no such end, for a bar that touches the edge of the screen. The ends are 38 and
// 19 pixels wide in a texture 32 high, of which the bar takes (g_hudGridBottom - g_hudGridTop); the widgets work out u and v
// so that the ends keep their shape.
void DrawSplitBar(CHudSprite *spr, void *ctx);
void HudDrawAftertouchDPad(CHudSprite *spr, void *ctx);              // 0x0004FCA0 (hud/aftertouchicon)

// Texture binding for HUD batches is the 2D library's Set2DTexture (include/cg1/twod.h; the same
// inline is in 0x4FCA0 and 0x1C1A60).

// Flush the 2D queue in a blend mode: another name for Set2DMode 0x001C82E0 (cg1/twod.h). For the polygon
// 0x001C7710 use Draw2DTexturedStrip (cg1/twod.h).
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
// 0x4D990. Mind the order of the arguments: all three have the same type.
CUVRect MakeUVRect(const CVec2 &topLeft, const CVec2 &size, const CVec2 &texSize);

// Decimal formatting is IntToWStr (0x001B2EF0, include/cg1/wstring.h).

// ---- globals that belong to other files ----

// The current mode (g_game.current, a CStageBase), g_game.series (event at +0xC) and
// CB3Game::IsCrashMode are in include/game/b3game.h.
bool IsBeginnerEvent(unsigned __int64 id); // 0x001585A0 (cdecl)

// The player's input device: the CPad (include/game/input.h) of each local player.
#define g_playerInputs IN_OBJECT(g_world, 0x12dc40, CPad ***)  // 0x0073C640
#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200 (= g_timeNow, the pad activity clock)
// g_frameTime / g_worldTime: include/world/entitymgr.h (the 0x60EA00 object).
// The setting "Crash mode impact time" is automatic: slow motion without holding the button.
#ifndef OWN_g_hudShowIcon
#define g_autoImpactTime IN_OBJECT(g_game, 0x703c, bool *)  // 0x004AE1DC
#else
extern bool g_autoImpactTime;  // 0x004AE1DC
#endif

// CFont (baseline at 0x10, glyph buckets): include/cg1/font.h, shared with render/eatrax.h.

extern int     g_language;            // 0x0045B9BC (0 and 1 use miles)
// g_minusSign and g_decimalPoint are in include/cg1/wstring.h.

// Signed integer to text (always inlined: hud/escapedistance 0x50578, hud/speedo 0x59C27).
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
extern int g_hudMaxNodes;               // 0x004A1D38 largest per-view counts (CB3HUDComponent::Register)
extern int g_hudMaxSprites;             // 0x004A1D3C
extern int g_hudMaxPools;               // 0x004A1D40
extern float g_hudGridBottom;            // 0x0054F374 where the bar of DrawSplitBar ends and begins in its texture, 0..1
extern float g_hudGridTop;             // 0x0054F394
// The HUD palette (0x54FA00..0x54FA5F) is CB3HUDManager's colour members (g_hudManager.white ...).

#endif
