// In-game HUD widgets: the F04 / I10 family of docs/research/classes.md (vtables 0x3AB2FC-0x3AB3C8).
//
// Every widget is a constant-initialised static object in .data (vptr only, the rest zero), set
// up by an Init() called from the HUD manager (hud_009, 0x52Dxx-0x533xx) and then driven through
// three virtuals:
//   slot 0  Update(float dt)                     ret 4    (base: 0x249B0, an empty `ret 4`)
//   slot 1  SetFade(float t, bool in, int, int)  ret 0x10 (0x4E1B0, shared by almost all)
//   slot 2  Slot2(int, int, int)                 ret 0xC  (0x4E2F0, empty)
// Field names are placeholders unless the evidence is noted.
#ifndef HUD_HUDWIDGET_H
#define HUD_HUDWIDGET_H

#include <stddef.h>          // wchar_t (not a built-in type in VC 7.1 by default)

#include "hud/hudmath.h"
#include "hud/racestate.h"

struct CHudSprite;
struct CSpriteLayer;

typedef void (*HudDrawFn)(CHudSprite *spr, void *ctx);

// A sprite/text node from a view's pool (0x1C6850 returns node+8).
struct CHudSprite
{
    CVec2        pos;           // 0x00
    CVec2        size;          // 0x08 (scale for root nodes)
    CVec4        colour;        // 0x10
    float        u;             // 0x20 texture scale/offset used by the bar draw callback
    float        v;             // 0x24
    char         pad28[0x38 - 0x28];
    CHudSprite  *parent;        // 0x38
    HudDrawFn    draw;          // 0x3C custom draw callback (0x48430 bar, 0x4FCA0 ...)

    // Show part of a texture in this sprite (0x001C19A0). Member function (ret 0x18); size in ECX,
    // pivot in EDI and uv1 in EDX.
    void SetImage(const CVec2 *pos, const CVec4 *colour, struct CTexture *texture,
                  const CVec2 *uv0, int flags, const CVec2 *size, const CVec2 *pivot,
                  const CVec2 *uv1);

    // Lay out a text string in this sprite (0x000F68E0). Member function: under LTCG `this`
    // went to the stack but the callee-pop `ret 0x20` stayed; text arrives in EAX, pivot in ECX.
    void SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                 float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                 const wchar_t *text);
};

// One per-player HUD view, 0x70 bytes, at CHud+0x14.
struct CHudView
{
    char          pad00[0x14];
    CSpriteLayer *layer;        // 0x14 (root nodes come from here, 0x1C15A0)
    char          pad18[0x2C - 0x18];
    void         *pools;        // 0x2C 16-byte pool records, indexed by CHudWidget::m_poolId
    char          pad30[0x70 - 0x30];

    CVec2       AnchorPos(int anchor);                          // 0x00053BE0
    CHudSprite *AllocSprite(int pool, CHudSprite *parent);     // 0x001C6850
    void        FreeSprite(int pool, CHudSprite *spr);          // 0x001C68C0 (this on the stack)
};

struct CHud
{
    char      pad000[0x14];
    CHudView  views[3];         // 0x014
    char      pad164[0x170 - 0x164];
    int       layoutMode;       // 0x170 (2 = small/split-screen layout: widgets scale to 0.75)
};

class CHudWidget
{
public:
    virtual void Update(float dt) {}
    virtual void SetFade(float t, bool fadeIn, int a, int b);     // 0x0004E1B0
    virtual void Slot2(int a, int b, int c) {}

    bool Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags);   // 0x0004E100
    void Register(CHud *owner, int player, int nPools, int nSprites, int nTexts);          // 0x00053DE0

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

struct CTexture
{
    char  pad[0x14];
    void *palette;                      // 0x14
    char  pad18[0x48 - 0x18];
    char  name[32];                     // 0x48
};

// Texture binding for HUD batches (the same inline is in 0x4FCA0 and 0x1C1A60).
extern CTexture *g_hudBoundTexture;     // 0x004A1B78
extern unsigned  g_hudBatchCount;       // 0x004A1B9C
extern CTexture *g_d3dTexture;          // 0x0075DB70
extern CTexture *g_boostTexture;        // 0x004607C0
extern "C" void __stdcall D3DDevice_SetPalette(unsigned stage, void *palette); // XDK (0x34DE60)
void HudFlushBatch();                   // 0x001C69C0

inline void HudSetTexture(CTexture *tex)
{
    if (tex != g_hudBoundTexture) {
        if (g_hudBatchCount)
            HudFlushBatch();
        if (tex->palette)
            D3DDevice_SetPalette(0, tex->palette);
        g_d3dTexture = tex;
        g_hudBoundTexture = tex;
    }
}

// Queue a polygon (0x001C7710: pos=EAX, colour=ECX, the rest on the stack, cdecl) and flush the
// queue in a blend mode (0x001C82E0: mode=ESI).
void HudDrawPoly(CHudSprite *spr, int n, const CVec2 *uv, const CVec2 *pos, const CVec4 *colour);
void HudFlush(int mode);

// A texture dictionary: named textures, searched with _stricmp.
struct CTexDict
{
    char      pad[8];
    int       count;                    // 0x08
    struct Entry { int a, b; CTexture *tex; int c; } *entries; // 0x0C

    CTexture *Find(const char *name);   // 0x0002DDF0 (this=ESI, ret 4)
};
extern CTexDict *g_hudTextures;         // 0x004D1FE0

// A texture sub-rectangle in UV space, built from texel coordinates (ctor 0x0004D990).
struct CUVRect
{
    CVec2 uv0;
    CVec2 uv1;

    CUVRect(const CVec2 &texSize, const CVec2 &topLeft, const CVec2 &bottomRight);
};

// Writes value in decimal (at least minDigits digits, with an optional thousands separator) and
// returns the end of the string (0x001B2EF0; out=EAX, value=ECX, the rest on the stack).
wchar_t *FormatNumber(wchar_t *out, unsigned value, int minDigits, wchar_t separator);

// ---- globals owned by other TUs (MERGE ITEM: move next to their owners) ----

// The current game mode (F01 family). This is g_race.current (CRaceObj+0x2E1D0, raceobj.h has it
// as a non-polymorphic CLink*); declared separately here so the virtual call can be written.
class CGameMode
{
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    virtual void V04();
    virtual void V05();
    virtual int  GetLapCount();                                 // slot 6 (+0x18)

    char  pad004[0x1BC - 4];
    void *owner;                        // 0x1BC (raceobj.h CLink::owner)
};
extern CGameMode *g_currentMode;        // 0x004D5370

// g_race (0x4A71A0) members the HUD reads, declared here until raceobj.h grows them.
struct CEventInfo
{
    char             pad[8];
    unsigned __int64 id;                // 0x08
};
struct CRaceSub                         // CRaceObj+0x2E070 (raceobj.h CSub)
{
    char        pad[0xC];
    CEventInfo *event;                  // 0x0C (0x4D521C)
};
extern CRaceSub g_raceSub;              // 0x004D5210

struct CRaceObjHud                      // the HUD's view of CRaceObj (g_race, 0x004A71A0)
{
    bool IsShowingReplay();             // 0x00017310 (this=EAX, ret AL); placeholder name
};
extern CRaceObjHud g_raceObj;           // 0x004A71A0

bool IsBonusEvent(unsigned __int64 id); // 0x001585A0 (cdecl)

// The player's input device as the HUD sees it.
struct CPadState
{
    char  pad00[8];
    bool  connected;                    // 0x08
    char  pad09[0x84 - 9];
    float trigger;                      // 0x84 analogue value
};
struct CPlayerInput
{
    void      *vtbl;
    CPadState *state;                   // 0x004
    char       pad008[0x184 - 8];
    float      lastActive;              // 0x184
};
extern CPlayerInput **g_playerInputs;   // 0x0073C640
extern float g_padTime;                 // 0x004AE200 (the pad activity clock, cf. CPad::AxisA0)
extern float g_worldTime;               // 0x0060EA20 (g_world+0x20)
extern bool  g_hudShowIcon;             // 0x004AE1DC

// Localised strings: g_textDB->strings[id] (UTF-16).
struct CTextDB
{
    char            pad[0xC];
    const wchar_t **strings;            // 0x0C
};
extern CTextDB *g_textDB;               // 0x004D532C (CRaceObj+0x2E18C)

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
extern wchar_t g_minusSign;           // 0x003F7B0C
extern wchar_t g_decimalPoint;        // 0x003F7B04 (set by UpdateNumberSeparators, 0x173D0)

// Signed integer to text (always inlined: hud_004 0x50578, hud_014 0x59C27).
inline wchar_t *FormatInt(wchar_t *out, int value)
{
    if (value < 0) {
        value = -value;
        *out++ = g_minusSign;
    }
    return FormatNumber(out, value, 0, 0);
}

extern CVec2 g_hudAnchors[];           // 0x003FD410, 9 anchor points (fractions of the view)
extern float g_hudGridRight;            // 0x0054F374
extern float g_hudGridLeft;             // 0x0054F394
extern CVec4 g_hudBarColour;            // 0x0054FA00
extern CVec4 g_hudColourHi;            // 0x0054FA20
extern CVec4 g_hudWhite;                // 0x0054FA30
extern CVec4 g_hudColourLo;            // 0x0054FA50

#endif
