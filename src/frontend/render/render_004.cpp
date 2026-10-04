// render_004 (config/tu_split.csv 0xF67B0-0xF8480): front-end text measuring.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/eatrax.h"
#include "frontend/feicons.h"

// FUNCTION: 0x000f67b0 (NONMATCHING logic and branches match; XMM allocation differs: the original keeps the 0.0f constant in xmm0 (kern = copy of it, result 0 returns it) and loads glyph temps into xmm1/xmm3, ours keeps zero in xmm3; tried: unsigned flags vs unsigned char (char right), result var vs early return)
float MeasureFeText(const unsigned short *text, unsigned char flags)
{
    CFont *font = g_font;
    float kern = 0.0f;
    if (flags & 0x20)
        kern = font->Find(' ')->advance * -0.2f;
    const CFontGlyph *g = font->Find(*text);
    bool visible = g->uv.x >= 0.0f;
    float sum = 0.0f;
    if (!(flags & 0x40))
        sum = 0.0f - g->offset.x;
    text++;
    while (*text) {
        float adv = g->advance;
        g = font->Find(*text);
        sum = adv + sum + kern;
        visible = visible || g->uv.x >= 0.0f;
        text++;
    }
    if (!visible)
        return 0.0f;
    float ext;
    if (!(flags & 0x40))
        ext = g->offset.x + g->uvSize.x;
    else
        ext = g->advance;
    CVec2 ts = font->texSize;
    return ts.x * (ext + sum);
}
