// Text callees of 0x8A340 (DrawPromptText): 0x1C0F50 HudFontTextWidth (font=EDI, text=EDX, XMM0),
// WStrCpy/WStrCat as the real bodies. Separate file: render/eatrax.h's CFont clashes with hud/hudwidget.h's.
#include "render/eatrax.h"
#include "cg1/fenode.h"
#include "../../../src/cg1/string/string_001.cpp"

float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
