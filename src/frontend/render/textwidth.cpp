// The width of a text in the display's font.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "cg1/twodtext.h"
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/scrollbar.h"
#include "core/maths.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"          // Vec4Min
#include "render/graphicsmgr.h"
#include "core/vec2init.h"

// FUNCTION: 0x000f67b0
// The width of `text`, 0 if no letter of it can be seen. Flags: FETEXT_NARROW (0x20) = the letters stand closer,
// FETEXT_KEEP_OFFSET (0x40) = count the full advance of the first and last letter instead of only what is drawn. `first`, the sums into `sum`, the
// return inside the last `if` and `visible = visible || ..` must stay as they are.
float MeasureFeText(const unsigned short *text, unsigned char flags)
{
    CFont *font = g_graphicsManager.m_font;
    float kern = 0.0f;
    if (flags & FETEXT_NARROW)
        kern = font->Find(' ')->advance * -0.2f;
    const CFontGlyph *glyph = font->Find(*text);
    bool first = glyph->uv.x >= 0.0f;
    bool visible = first;
    float sum = 0.0f;
    if (!(flags & FETEXT_KEEP_OFFSET))
        sum = 0.0f - glyph->offset.x;
    text++;
    while (*text) {
        sum = glyph->advance + sum + kern;
        glyph = font->Find(*text);
        visible = visible || glyph->uv.x >= 0.0f;
        text++;
    }
    if (visible) {
        if (!(flags & FETEXT_KEEP_OFFSET))
            sum = glyph->offset.x + glyph->uvSize.x + sum;
        else
            sum = glyph->advance + sum;
        return CVec2(font->texSize).x * sum;
    }
    return 0.0f;
}
#include "core/vec2init.h"

// The offsets of the glow's eight passes, read in textsprites.cpp: a ring, but the last is the sixth again where (-0.8, -0.8) is
// missing, in the original too. It must stand here, right behind the headers' vectors.
extern CVec2 g_feGlowOffsets[8];
CVec2 g_feGlowOffsets[8] = {                             // 0x00408FE0
    CVec2(0.0f, -1.0f), CVec2(0.8f, -0.8f), CVec2(1.0f, 0.0f), CVec2(0.8f, 0.8f),
    CVec2(0.0f, 1.0f), CVec2(-0.8f, 0.8f), CVec2(-1.0f, 0.0f), CVec2(-0.8f, 0.8f),
};

// The file's own constants, in the game's order.
// The numbers with which textsprites.cpp draws a text (FETEXT_); it has them as plain numbers. Here only the kerning is used, as a plain
// number too.
const float krItalicLean        = 0.3f;                                 // how far italic letters lean, as a share of their height
const float krTextOutlineOffset = 1.2f;                                 // how far the outline stands off, in pixels
const float krTextShadowOffset  = 2.5f;                                 // the same for the shadow
const float krTextShadowAlpha   = 0.75f;
const float krNarrowKerning     = -0.2f;                                // FETEXT_NARROW: added after each letter, as a share of a space's advance
const float krTextGlowStrength  = 0.2f;
const float krTextGlowScale     = 0.06f;                                // how far the glow's copies stand off, as a share of the text's height

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants332(float r) { return r * krItalicLean + r * krTextOutlineOffset + r * krTextShadowOffset + r * krTextShadowAlpha + r * krNarrowKerning + r * krTextGlowStrength + r * krTextGlowScale; }
