// The "EA Trax" now-playing panel (src/render/eatrax.cpp, 0x2DE40-0x2EBDA): a 2D sprite view at
// 0x0045BAD0 holding one sprite that slides in with the artist, title and album of the song that
// just started, drawn with the bitmap font of g_graphicsManager (+0x10). Field names are
// placeholders unless noted.
#ifndef RENDER_EATRAX_H
#define RENDER_EATRAX_H

#include <stddef.h>
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/twod.h"
#include "track/texdict.h"

// One character of a bitmap font: a texture rectangle in UV space, the offset of the glyph's
// top-left corner and the advance, all in units of the font's texture size (0x20 bytes).
struct CFontGlyph
{
    CVec2          uv;                  // 0x00 (uv.x < 0: nothing to draw, e.g. a space)
    CVec2          uvSize;              // 0x08
    CVec2          offset;              // 0x10
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};

// A bitmap font (the object g_graphicsManager+0x10 points to). Glyphs are bucketed by the low 7
// bits of the character code; each bucket points at its first glyph, and the glyphs of a bucket
// follow it in the array, which ends at `last`.
struct CFont
{
    int         m_00;                   // 0x00
    CTexture   *texture;                // 0x04
    CVec2       texSize;                // 0x08
    char        pad10[0x1C - 0x10];
    CFontGlyph *last;                   // 0x1C
    CFontGlyph *buckets[128];           // 0x20

    // Inlined three times in DrawFontText (0x2E7A0).
    const CFontGlyph *Find(unsigned short c) const
    {
        const CFontGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};

// A node of a sprite view's pool (CHudSprite in hud/hudwidget.h is the same node as the HUD sees
// it). The EA Trax sprite keeps its own data in the user area from +0x20.
struct CEATraxInfo
{
    CTexture      *texture;             // 0x20 the "EATrax" panel texture
    const wchar_t *lines[3];            // 0x24 the three text lines shown (artist, title, album?)
    float          slide;               // 0x30 0 = hidden; slides up to kSlideMax while showing
};

struct CEATraxSprite;
typedef void (*EATraxDrawFn)(CEATraxSprite *spr, CEATraxInfo *info);

struct CEATraxSprite
{
    CVec2        pos;                   // 0x00
    CVec2        size;                  // 0x08
    CVec4        colour;                // 0x10
    CEATraxInfo  info;                  // 0x20
    char         pad34[0x3C - 0x34];
    EATraxDrawFn draw;                  // 0x3C

    // Arguments are built right to left (colour, size, pos) at 0x2DE49.
    void Set(const CVec2 &p, const CVec2 &s, const CVec4 &c)
    {
        pos = p;
        size = s;
        colour = c;
    }
};

// The cg1 2D library's sprite view (0x1C66F0-0x1C68C0). hud/hudwidget.h's CHudView is the same
// object as the HUD sees it (pools at +0x2C). MERGE ITEM: one class in include/cg1.
struct CSpriteView
{
    char           pad00[0x14];
    CEATraxSprite *root;                // 0x14 root node (its size is the view's scale)
    char           pad18[0x2C - 0x18];
    void          *pools;               // 0x2C 16-byte pool records
    int            numPools;            // 0x30

    void Render(int firstPool, int count);      // 0x001C67D0 (first in EAX, ret 4)
};

class CEATrax : public CSpriteView
{
public:
    void Update();                      // 0x0002EA40
    void Render();                      // 0x0002EB50 (this in ESI)

    CEATraxSprite *m_sprite;            // 0x34
    float          m_lastTime;          // 0x38
    float          m_timer;             // 0x3C time left before the lines are cleared
    const wchar_t *m_title;             // 0x40 -> info.lines[1]
    const wchar_t *m_artist;            // 0x44 -> info.lines[0]
    const wchar_t *m_album;             // 0x48 -> info.lines[2]
};

// The 2D library's shared scratch arrays for rectangle corners and UVs (MERGE ITEM: cg1/twod.h).
extern CVec2 g_2dCorners[];             // 0x0049FAD0
extern CVec2 g_2dUVs[];                 // 0x004A0AB0

extern CTexDict *g_hudTextures;         // 0x004D1FE0 (declared in hud/hudwidget.h)

extern CEATrax g_eaTrax;                // 0x0045BAD0
extern CFont  *g_font;                  // 0x004D6180 (g_graphicsManager+0x10)

// Screen geometry used to scale the view (owner unknown; near g_graphicsManager).
extern int g_screenWidth;               // 0x004D652C
extern int g_screenHeight;              // 0x004D6530
extern int g_safeAreaRight;             // 0x004D6B20
extern int g_safeAreaLeft;              // 0x004D6B24
extern int g_safeAreaTop;               // 0x004D6B28

void InitEATraxSprite(CEATraxSprite *spr);                          // 0x0002DE40 (spr in EDI)
void DrawEATrax(CEATraxSprite *spr, CEATraxInfo *info);             // 0x0002DF00 (callback)
void DrawFontText(const CVec2 *scale, CFont *font, const C2DColour *colour, const CVec2 *pos,
                  const wchar_t *text, float maxWidth);             // 0x0002E7A0

#endif
