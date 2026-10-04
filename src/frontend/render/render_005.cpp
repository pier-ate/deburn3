// render_005 (config/tu_split.csv tu 338, 0xF8480-0xF8F30): front-end text measuring / text sprite set-up.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/textsprite.h"
#include "core/conv.h"

void NullFunction();
void DrawTextSpriteCb(CTextSprite *spr, void *ctx);     // 0xF8B90

// FUNCTION: 0x000f8480 (NONMATCHING: body identical but our frame is AE (`sub esp,8`) where the original has `and esp,-8; sub esp,0xc`: the only caller 0xF8590 (and esp,-16, matching) is treated as aligning for it; tried: ALIGN-free driver, named CVec2 copy, local order)
float MeasureFontText(const wchar_t *text)
{
    CFont *font = g_font;
    const CFontGlyph *g = font->Find(' ');
    float kern = g->advance * -0.2f;
    g = font->Find(*text);
    bool first = g->uv.x >= 0.0f;
    bool visible = first;
    float sum = 0.0f - g->offset.x;
    text++;
    while (*text)
    {
        float adv = g->advance;
        g = font->Find(*text);
        sum = adv + sum + kern;
        visible = visible || g->uv.x >= 0.0f;
        text++;
    }
    float result = 0.0f;
    if (visible)
    {
        CVec2 ts = font->texSize;
        result = (g->offset.x + g->uvSize.x + sum) * ts.x;
    }
    return result;
}

// FUNCTION: 0x000f8590
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *volatile text, float maxWidth)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    float w = MeasureFontText(text);
    float width;
    float uScale = 0.0f;
    TextSpriteDrawFn fn;
    if (w > 0.0f)
    {
        width = w * h;
        uScale = 1.0f / w;
        fn = DrawTextSpriteCb;
    }
    else
    {
        width = h;
        fn = (TextSpriteDrawFn)NullFunction;
    }
    float shrink = 1.0f;
    if (width > maxWidth)
    {
        shrink = maxWidth / width;
        width = maxWidth;
    }
    CVec2 size(width, h);
    spr->pos = *pos - *pivot * size;
    spr->size = size;
    spr->colour = white;
    spr->draw = fn;
    spr->text = text;
    spr->uScale = uScale;
    spr->shrink = shrink;
}
