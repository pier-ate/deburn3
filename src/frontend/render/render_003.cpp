// render_003 (config/tu_split.csv tu 335, 0xF29B0-0xF2E70): the draw callback of the message-box item
// labels (CB3MessageBoxComponent::Func_D1830 installs it through SetupFontText).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/oldnames.h"
#include "cg1/twodtext.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "render/eatrax.h"

// The file's own constants, in the game's order (row 330 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krPulseAlpha  = 0.8f;
const float krPulseStart  = 2.0f;                                       // from here on the text pulses, below it is smeared
const float krShadowAlpha = 0.75f;

// A colour over a number: the divisor goes through memory, as in CVec4::operator* (0x2B5380).
inline CVec4 ColourOver(const CVec4F &c, float d) { CVec4 r; r.v = _mm_div_ps(c.v, _mm_load1_ps(&d)); return r; }
extern const CVec4 kRingTint = ColourOver(CVec4F(1.0f, 1.0f, 1.0f, krPulseAlpha), 5.0f); // 0x00572470 ? one of the pulse's rings


// A colour from four values, inlined.
static __forceinline void SetTextColour(CVec4 *colour, float r, float g, float b, float a)
{
    colour->x = r;
    colour->y = g;
    colour->z = b;
    colour->w = a;
}

// h13b 198 -> MATCH: the shadow's offset is bound to a const reference and the ring offset `o` built before the draw binds
// its texture (-64); the two black colours go through one inlined by-value setter (the game's register copy of w at 0xF2A03,
// -28); the pulse's vertical offset is `-1.0f * 0.0f` in the source (a plain -0.0f folds into the 0.0f register, -30); a
// separate colour local per branch instead of the shared `dc`; the products as CVec2 operators.
// FUNCTION: 0x000f29b0 DrawFeMenuText
// ctx = the text fields at +0x20 (font, text, 1/width, m_2C, textScale). Draws a drop shadow (3x the
// text scale), a four-way black outline and the text; then, with m_2C (+0x2C) >= 0, the selection
// effect: below 2 a horizontal smear fading with m_2C, from 2 on four vertical rings growing with m_2C.
void DrawFeMenuText(CFeSpriteDef *spr, void *ctxp)
{
    CFeTextCtx *ctx = (CFeTextCtx *)ctxp;
    const float *f = (const float *)ctxp;
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
        {
            CVec4 outline;
            CVec4 shadow;
            CVec2 s;
            const CFont *font = ctx->font;
            SetTextColour(&shadow, 0.0f, 0.0f, 0.0f, spr->colour.w * spr->colour.w * krShadowAlpha);
            SetTextColour(&outline, 0.0f, 0.0f, 0.0f, spr->colour.w);
            s = CVec2(f[4] * spr->size.x, spr->size.y * f[5]);
            const CVec2 &shadowOffset = s * 3.0f;
            CVec2 o = Vec2(s.x, s.y);
            DrawTexStrip(&shadow, shadowOffset, n, font->texture);
            float ny = -o.y;
            for (int i = 0; i < 2; i++) {           // the four corners (x, y), (-x, -y), (-x, y), (x, -y)
                DrawStripRef(&outline, o, n);
                float nx = -o.x;
                DrawStripRef(&outline, Vec2(nx, ny), n);
                o.x = nx;
            }
        }
        DrawStripRef(&spr->colour, CVec2(0.0f, 0.0f), n);
        if (0.0f > f[3])
            return;
        if (f[3] < krPulseStart) {
            CVec4 tint;
            tint.x = 1.0f;
            tint.y = 1.0f;
            tint.z = 1.0f;
            tint.w = (1.0f - f[3]) * krPulseAlpha;
            CVec4 smear = spr->colour * tint;
            CVec2 d = spr->size * CVec2(f[3], 0.0f);
            DrawStripRef(&smear, d, n);
            DrawStripRef(&smear, Vec2(-d.x, -d.y), n);
            return;
        }
        CVec4 dc;
        CVec2 step = spr->size * CVec2(0.0f, (f[3] - krPulseStart) * 0.25f);
        CVec2 base = spr->size * CVec2(0.0f, -1.0f * 0.0f);     // no offset between the pairs (the game's y is -0.0f)
        dc.v = _mm_mul_ps(spr->colour.v, kRingTint.v);
        CVec4 c = dc;
        CVec2 r = step;
        for (int i = 0; i < 4; i++) {
            DrawStripRef(&c, r + base, n);
            DrawStripRef(&c, Vec2(base.x - r.x, base.y - r.y), n);
            r.x = step.x + r.x;
            r.y = step.y + r.y;
            c += dc;
        }
    }
}
