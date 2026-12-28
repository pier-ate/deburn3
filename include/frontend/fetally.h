// The rows of the tally at the end of an event (CB3AftermathComponent+0x10; crashtallysprites.cpp, 0xB5D80-0xB8850): its sprites.
// The same object as CFeTally in crashtally.h.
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
// The animation of a tally icon, at +0x20 of its sprite: what DrawTallySprite gets as its context.
struct STallyAnim
{
    CTexture     *texture;              // +0x00
    int           number;               // +0x04 the number that rises from it (-1: "1/2", 0: none)
    float         time;                 // +0x08
    unsigned char state;                // +0x0C effect bits, see DrawTallySprite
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
int FeTallyPoints(int mode);
// 0xB6BB0 (modeA=EAX, modeB=EBX, w=EDI; caller-pop): adds a tally row per non-zero mode and plays the cues.
void FeTallyAwardRows(int modeA, int modeB, CB3AftermathComponent *w);            // 0xB6E20 (mode=EAX)

// 0xB6ED0 (this=EAX, size=ECX, pivot=EDX, anchor=ESI, invX/invY on the stack, ret 8): fills a
// sprite record's rect and inverse size and gives it the draw callback 0xB6F90.
struct CFeTallySprite : CFeSpriteDef
{
    void Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX, int invY);
};

// The big texts and icons in the middle of the screen while the bonuses are counted: CB3AftermathComponent::m_tally.
struct CFeTallyObj                      // 0x6C bytes
{
    CFeTexDict   *m_dict;               // +0x00 (g_feFade.m_texDict)
    int           m_layerA;             // +0x04 (layer + 1)
    int           m_layerB;             // +0x08 (layer)
    void         *m_bannerText;                 // +0x0C sprite freed by the widget's reset (0xB69A0)
    CFeSpriteDef *m_sprite[2];          // +0x10
    CFeSpriteDef *m_extra[2];           // +0x18
    CVec2         m_v[2][2];            // +0x20 (stride 0x10, then 8)
    const wchar_t *m_text[2];           // +0x40 the text shown in each half (0xB5D80)
    int           m_parent;             // +0x48 the parent layer of the sprites (set before Alloc/Show*)
    float         m_textStartTime;                 // +0x4C
    unsigned char m_pulsing[2];             // +0x50
    unsigned char m_turnedBright[2];             // +0x52
    unsigned char m_turnedBack[2];             // +0x54
    unsigned char m_banner;                // +0x56
    unsigned char m_pairMeeting;                // +0x57
    unsigned char m_dropping;                // +0x58
    char          m_pad59[0x60 - 0x59];
    int           m_root;             // +0x60 the layer the widget's sprites are parented to (0xB5D80 reads w+0x70)
    char          m_pad64[0x6c - 0x64];

    void Init(CFeTexDict *dict, int layerA, int layerB);        // 0xB79A0 (this=EAX, ret 0xC)
    void FreeSprites();                                         // 0xB8360 (this=ECX)
    void ShowCentre(int parent, bool second, const wchar_t *text);      // 0xB84C0
    void ShowLeft(int parent, bool second, const wchar_t *text);       // 0xB8550
    void ShowRight(int parent, bool second, const wchar_t *text);       // 0xB85F0
    void Rebuild(int parent, int inv);                          // 0xB8690 (this=EAX, ret 8)
    void RebuildPair(int invLeft, int parent, int invRight);    // 0xB8730 (this=ECX, invLeft=EAX, parent and invRight on the stack, ret 8)
    void FreeAll();                                             // 0xB8410 (this=ECX)
};

// 0xB7A30 (text=EAX, t=ECX, five stack arguments, ret 0x14): sets the prompt state of the tally; mode 0-13.
// The parameters must stay in this order.
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int inv, int inv2);

#endif
