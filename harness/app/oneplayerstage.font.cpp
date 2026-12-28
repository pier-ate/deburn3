// 0x1C0F50 HudFontTextWidth stand-in for src/app/oneplayerstage.cpp: font=EDI, text=EDX, result XMM0.
// Separate file: render/eatrax.h's CFont clashes with hud/hudwidget.h's.
#include "render/eatrax.h"
#include "cg1/fenode.h"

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
