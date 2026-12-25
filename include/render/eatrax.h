// The "EA Trax" now-playing panel (src/render/eatrax.cpp, 0x2DE40-0x2EBDA): a 2D sprite view at
// 0x0045BAD0 holding one sprite that slides in with the artist, title and album of the song that
// just started, drawn with the bitmap font of g_graphicsManager (+0x10). Field names are
// placeholders unless noted.
#ifndef RENDER_EATRAX_H
#define RENDER_EATRAX_H

#include "core/inobject.h"
#include <stddef.h>
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/twod.h"
#include "track/texdict.h"
#include "cg1/font.h"                   // CFontGlyph, CFont (the object g_graphicsManager+0x10 points to)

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

// The cg1 2D library's sprite view (CSpriteView, 0x1C66F0-0x1C68C0) is in cg1/spriteview.h.
#include "cg1/spriteview.h"

class CB3EATraxDisplay : public CSpriteView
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

// The 2D library's scratch arrays g_2dCorners/g_2dUVs are in cg1/twod.h.

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

extern CB3EATraxDisplay g_eaTraxDisplay;                // 0x0045BAD0
extern CFont  *g_font;                  // 0x004D6180 (g_graphicsManager+0x10)

// Screen geometry used to scale the view (owner unknown; near g_graphicsManager).
extern int g_screenWidth;               // 0x004D652C
extern int g_screenHeight;              // 0x004D6530
// esc62: 0x4D6B20 is the LEFT margin (src/render/water.cpp: x0 = it, x1 = width - 0x4D6B24); the names were swapped, so
// discerror 0x214B0, hud 0x538B0 and eatrax 0x2EB50 read them crosswise while their harness MATCHed.
extern int g_safeAreaLeft;              // 0x004D6B20
extern int g_safeAreaRight;             // 0x004D6B24
extern int g_safeAreaTop;               // 0x004D6B28

void InitEATraxSprite(CEATraxSprite *spr);                          // 0x0002DE40 (spr in EDI)
void DrawEATrax(CEATraxSprite *spr, CEATraxInfo *info);             // 0x0002DF00 (callback)
void DrawFontText(const CVec2 *scale, CFont *font, const C2DColour *colour, const CVec2 *pos,
                  const wchar_t *text, float maxWidth);             // 0x0002E7A0

#endif
