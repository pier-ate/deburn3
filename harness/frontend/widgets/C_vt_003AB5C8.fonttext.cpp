// 0x1C1B20 CFeSpriteDef::SetupFontText for Layout (0xD3060): this=ESI, font=EAX, height=XMM2, five stack arguments,
// ret 0x14. The real body (as in C_vt_003AB5A0.drv.cpp) with a leaf 0x1C0F50: the game's Layout keeps values in
// XMM4-XMM7 across these calls, which a stand-in calling out would not allow.
#include "frontend/feicons.h"
#include "render/eatrax.h"
#include "common/xmmparam.h"

static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    XmmBusy4();     // esc195: the game's body computes 1/w in XMM3, so callers keep nothing there across it
}
