// The pictures and texts of the tally at the end of a crash event (src/frontend/widgets/crashtallysprites.cpp, 0xB6ED0-0xB8850):
// CFeTallyObj, the big ones in the middle of the screen, and the animation of an icon, big or in a player's row. The widget that
// drives them is CB3AftermathComponent (frontend/crashtally.h, widgets/crashtally.cpp).
#ifndef FRONTEND_FETALLY_H
#define FRONTEND_FETALLY_H

#include "frontend/feheap.h"
#include "frontend/crashtally.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "hud/hudwidget.h"              // CHudSprite, CVec2, CVec4

struct CFeSpriteDef;

#include "core/vec4init.h"
extern const CVec4F kTallyWhite;        // 0x004064F0 (1, 1, 1, 1 in .data; crashtallysprites.cpp)

void DrawTallySprite(CFeSpriteDef *spr, void *ctx);   // 0xB6F90 (draw callback)
// The effects of a tally icon (STallyAnim::state); each runs from the start of the animation.
enum ETallyEffect
{
    TALLYFX_GLOW   = 1,                 // a glow grows out of it
    TALLYFX_SPIN   = 2,                 // it turns about its upright axis, ever slower
    TALLYFX_BOUNCE = 4,                 // it appears and wobbles to its size
    TALLYFX_SWELL  = 8,
    TALLYFX_NUMBER = 0x10,              // its number rises from it
    TALLYFX_RING   = 0x20,              // the strikeout ring shrinks onto it
    TALLYFX_FADE   = 0x40               // no user found
};

// What FeTallySetMode shows. TallyStartRow (widgets/crashtally.cpp) calls it for the banners, TALLYMODE_POINTS and _DROP only; for
// the other modes it has the same steps written out.
enum ETallyMode
{
    TALLYMODE_BANNER           = 0,     // the icons go
    TALLYMODE_BANNER_KEEP_ICONS = 1,    // only written out: "HEARTBREAKER"
    TALLYMODE_GOLD             = 2,     // the banner with a medal's name
    TALLYMODE_SILVER           = 3,
    TALLYMODE_BRONZE           = 4,
    TALLYMODE_POINTS           = 5,     // one text in the middle
    TALLYMODE_POINTS_PAIR      = 6,     // a text for each player
    TALLYMODE_ICON             = 7,
    TALLYMODE_ICON_PAIR        = 8,
    TALLYMODE_GLOW             = 9,
    TALLYMODE_PAIR_MEETS       = 10,    // the two icons move to the middle
    TALLYMODE_PAIR_RESULT      = 11,    // they glow, or are struck out
    TALLYMODE_ICON_BANNER      = 12,
    TALLYMODE_DROP             = 13     // the icon moves down
};

// The animation of a tally icon, at +0x20 of its sprite: what DrawTallySprite gets as its context.
struct STallyAnim
{
    CGtTexture     *texture;              // +0x00
    int           number;               // +0x04 the number that rises from it (-1: "1/2", 0: none)
    float         time;                 // +0x08
    unsigned char state;                // +0x0C TALLYFX_ bits
    union {
        unsigned char flags;            // +0x0D
        unsigned char ringed : 1;       // bit 0: with the strikeout ring
    };
};
// A sprite of the tally's icons, for its animation.
struct STallySprite
{
    char          pad00[0x20];
    STallyAnim    anim;                 // +0x20
};
typedef char CheckSize_STallySprite[sizeof(STallySprite) == 0x30 ? 1 : -1];
int FeTallyPoints(int mode);            // 0xB6E20 (mode=EAX, an ETallyAward): the number for its icon
// 0xB6BB0 (modeA=EAX, modeB=EBX, w=EDI; caller-pop): adds a small icon to the row of player 1 for the ETallyAward modeA and of
// player 2 for modeB (0 = none) and plays their sounds.
void FeTallyAwardRows(int modeA, int modeB, CB3AftermathComponent *w);

// 0xB6ED0 (this=EAX, size=ECX, pivot=EDX, anchor=ESI, texture/number on the stack, ret 8): fills a
// sprite record's rect and its STallyAnim and gives it the draw callback 0xB6F90.
struct CFeTallySprite : CFeSpriteDef
{
    void Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int texture, int number);
};

// The big texts and icons in the middle of the screen while the bonuses are counted: CB3AftermathComponent::m_tally.
// The whole object; CFeTally (frontend/crashtally.h) is the same place as bytes. Its last 12 bytes are already
// CB3AftermathComponent::m_root and m_rowNodes, so the component cannot hold it as a member without giving up those two.
struct CFeTallyObj                      // 0x6C bytes
{
    CFeSpritePool *m_pool;              // +0x00 where the sprites come from (g_frontEndShared.m_spritePool)
    int           m_textLayer;          // +0x04 of the texts and the banner (the widget's + 1)
    int           m_iconLayer;          // +0x08 of the icons (the widget's)
    void         *m_bannerText;                 // +0x0C the banner's sprite
    CFeSpriteDef *m_textSprites[2];          // +0x10 of player 1, or in the middle; of player 2
    CFeSpriteDef *m_icons[2];           // +0x18 likewise
    CVec2         m_textRest[2][2];            // +0x20 [0] the places, [1] the sizes of the two texts at rest
    const wchar_t *m_text[2];           // +0x40 the two texts
    int           m_parent;             // +0x48 the node that the sprites hang on
    float         m_textStartTime;                 // +0x4C when the texts were set (g_audioTime): they swell from then on
    unsigned char m_pulsing[2];             // +0x50
    unsigned char m_turnedBright[2];             // +0x52
    unsigned char m_turnedBack[2];             // +0x54
    unsigned char m_centred;                // +0x56
    unsigned char m_pairMeeting;                // +0x57
    unsigned char m_dropping;                // +0x58
    char          m_pad59[0x60 - 0x59];
    int           m_root;             // +0x60 the widget's node for the texts and icons (CB3AftermathComponent::m_root), passed as `parent`
    char          m_pad64[0x6c - 0x64];

    // `parent`: a node (CGt2dFrame *). `second`: the text in its bright form.
    void Init(CFeSpritePool *pool, int textLayer, int iconLayer);       // 0xB79A0 (this=EAX, ret 0xC)
    void FreeTexts();                                         // 0xB8360 (this=ECX)
    void ShowCentre(int parent, bool second, const wchar_t *text);      // 0xB84C0
    void ShowLeft(int parent, bool second, const wchar_t *text);       // 0xB8550
    void ShowRight(int parent, bool second, const wchar_t *text);       // 0xB85F0
    void ShowIcon(int parent, int iconTexture);                          // 0xB8690 (this=EAX, ret 8)
    void ShowIconPair(int leftTexture, int parent, int rightTexture);    // 0xB8730 (this=ECX, leftTexture=EAX, parent and rightTexture on the stack, ret 8)
    void FreeIcons();                                             // 0xB8410 (this=ECX)
};

// 0xB7A30 (text=EAX, t=ECX, five stack arguments, ret 0x14): shows the next text or icon of the tally; `mode` is an ETallyMode.
// The parameters must stay in this order.
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int iconTexture, int iconTexture2);

#endif
