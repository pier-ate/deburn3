// The cg1 bitmap font (drawn by src/cg1/render2d/render2d_005.cpp; g_graphicsManager+0x10 and
// g_graphicsManager.m_font 0x004D6180 point to one). Shared by render/eatrax.h and hud/hudwidget.h (esc355: they
// used to define two different `struct CFont`s, so no TU could include both).
#ifndef CG1_FONT_H
#define CG1_FONT_H

#include "core/vec2.h"

struct CTexture;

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

// A bitmap font. Glyphs are bucketed by the low 7 bits of the character code; each bucket points
// at its first glyph, and the glyphs of a bucket follow it in the array, which ends at `last`.
struct CFont
{
    int         m_00;                   // 0x00
    CTexture   *texture;                // 0x04
    CVec2       texSize;                // 0x08
    float       baseline;               // 0x10 fraction of the line height (HUD text pivots in
                                        //      awards, hud_004/007/010/014/016; game_010 prompts;
                                        //      frontend render_004/005 shear italics about it)
    char        pad14[0x1C - 0x14];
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

#endif
