// render_003 (config/tu_split.csv tu 335, 0xF29B0-0xF2E70): the draw callback of the message-box item
// labels (C_vt_003AB538::Func_D1830 installs it through SetupFontText).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "render/eatrax.h"

extern CVec4 g_feMenuPulseColour;       // 0x00572470 (0.2, 0.2, 0.2, 0.16: per-ring colour of the pulse)

// FUNCTION: 0x000f29b0 DrawFeMenuText (NONMATCHING draft from the disassembly (mvploop8); harness-visible p552)
// ctx = the text fields at +0x20 (font, text, 1/width, m_2C, textScale). Draws a drop shadow (3x the
// text scale), a four-way black outline and the text; then, with m_2C (+0x2C) >= 0, the selection
// effect: below 2 a horizontal smear fading with m_2C, from 2 on four vertical rings growing with m_2C.
void DrawFeMenuText(CFeSpriteDef *spr, void *ctxp)
{
    CFeTextCtx *ctx = (CFeTextCtx *)ctxp;
    float *f = (float *)ctxp;
    int n = FeTextRectsA(spr, ctx);
    if (n <= 0)
        return;
    float a = spr->colour.w;
    CVec4 shadow;
    shadow.x = 0.0f; shadow.y = 0.0f; shadow.z = 0.0f; shadow.w = a * a * 0.75f;
    CVec4 outline;
    outline.x = 0.0f; outline.y = 0.0f; outline.z = 0.0f; outline.w = a;
    float sx = f[4] * spr->size.x;
    float sy = spr->size.y * f[5];
    Set2DTexture((C2DTexture *)ctx->font->texture);
    CVec2 off(sx * 3.0f, sy * 3.0f);
    Draw2DTexturedStrip(&shadow, &off, g_2dCorners, n, g_2dUVs);
    CVec2 o(sx, sy);
    for (int i = 2; i != 0; i--) {
        Draw2DTexturedStrip(&outline, &o, g_2dCorners, n, g_2dUVs);
        CVec2 o2(-o.x, -sy);
        Draw2DTexturedStrip(&outline, &o2, g_2dCorners, n, g_2dUVs);
        o.x = -o.x;
    }
    CVec2 zero(0.0f, 0.0f);
    Draw2DTexturedStrip(&spr->colour, &zero, g_2dCorners, n, g_2dUVs);
    float m = f[3];
    if (0.0f > m)
        return;
    if (m < 2.0f) {
        CVec4 c = spr->colour;
        c.w = spr->colour.w * ((1.0f - m) * 0.8f);
        CVec2 d(spr->size.x * m, spr->size.y * 0.0f);
        Draw2DTexturedStrip(&c, &d, g_2dCorners, n, g_2dUVs);
        CVec2 d2(-d.x, -d.y);
        Draw2DTexturedStrip(&c, &d2, g_2dCorners, n, g_2dUVs);
        return;
    }
    CVec2 step(spr->size.x * 0.0f, spr->size.y * ((m - 2.0f) * 0.25f));
    CVec2 base(spr->size.x * 0.0f, spr->size.y * -0.0f);
    CVec4 dc;
    dc.v = _mm_mul_ps(spr->colour.v, g_feMenuPulseColour.v);
    CVec4 c = dc;
    CVec2 r = step;
    for (int i = 4; i != 0; i--) {
        CVec2 p1(base.x + r.x, base.y + r.y);
        Draw2DTexturedStrip(&c, &p1, g_2dCorners, n, g_2dUVs);
        CVec2 p2(base.x - r.x, base.y - r.y);
        Draw2DTexturedStrip(&c, &p2, g_2dCorners, n, g_2dUVs);
        r.x += step.x;
        r.y += step.y;
        c.v = _mm_add_ps(c.v, dc.v);
    }
}
