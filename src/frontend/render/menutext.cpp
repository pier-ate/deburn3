// The draw callback of the entries of menus, options, scrolling lists and message boxes, and of the satnav's labels; the
// widgets install it through SetupFontText.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "cg1/twodtext.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "render/eatrax.h"

// The file's own constants, in the game's order.
#include "core/vec4init.h"
const float krPulseAlpha  = 0.8f;
const float krPulseStart  = 2.0f;                                       // from here on the text pulses, below it is smeared
const float krShadowAlpha = 0.75f;

// A colour over a number: the divisor goes through memory, as in CVec4::operator* (0x2B5380).
inline CVec4 ColourOver(const CVec4F &c, float d) { CVec4 r; r.v = _mm_div_ps(c.v, _mm_load1_ps(&d)); return r; }
extern const CVec4 kRingTint = ColourOver(CVec4F(1.0f, 1.0f, 1.0f, krPulseAlpha), 5.0f); // 0x00572470 one of the pulse's rings


// A colour from four values, inlined.
static __forceinline void SetTextColour(CVec4 *colour, float r, float g, float b, float a)
{
    colour->x = r;
    colour->y = g;
    colour->z = b;
    colour->w = a;
}

// These must stay: `shadowOffset` a const reference with `outlineOffset` built before the draw, SetTextColour for both black colours
// (0xF2A03), `-1.0f * 0.0f`, and a colour local per branch.
// FUNCTION: 0x000f29b0 DrawFeMenuText
// ctx = the text fields at +0x20 (font, text, 1/width, drawParam, textScale); fields[3] is drawParam (+0x2C), fields[4] and
// [5] textScale. Draws a drop shadow (3x the text scale), a four-way black outline and the text. Then drawParam, which the
// widget sets in each frame, chooses an effect: -1 none; 0..1 a line that was just selected, whose sideways smear widens and
// fades; from 2 on the chosen line (2 + the time of its flash), with four copies above and four below that move apart.
void DrawFeMenuText(CFeSpriteDef *spr, void *ctxp)
{
    CFeTextCtx *ctx = (CFeTextCtx *)ctxp;
    const float *fields = (const float *)ctxp;
    int count = FeTextRectsA(spr, ctx);
    if (count > 0) {
        {
            CVec4 outline;
            CVec4 shadow;
            CVec2 s;
            const CFont *font = ctx->font;
            SetTextColour(&shadow, 0.0f, 0.0f, 0.0f, spr->colour.w * spr->colour.w * krShadowAlpha);
            SetTextColour(&outline, 0.0f, 0.0f, 0.0f, spr->colour.w);
            s = CVec2(fields[4] * spr->size.x, spr->size.y * fields[5]);
            const CVec2 &shadowOffset = s * 3.0f;
            CVec2 outlineOffset = Vec2(s.x, s.y);
            DrawTexStrip(&shadow, shadowOffset, count, font->texture);
            float ny = -outlineOffset.y;
            for (int i = 0; i < 2; i++) {           // the four corners (x, y), (-x, -y), (-x, y), (x, -y)
                DrawStripRef(&outline, outlineOffset, count);
                float nx = -outlineOffset.x;
                DrawStripRef(&outline, Vec2(nx, ny), count);
                outlineOffset.x = nx;
            }
        }
        DrawStripRef(&spr->colour, CVec2(0.0f, 0.0f), count);
        if (0.0f > fields[3])
            return;
        if (fields[3] < krPulseStart) {
            CVec4 tint;
            tint.x = 1.0f;
            tint.y = 1.0f;
            tint.z = 1.0f;
            tint.w = (1.0f - fields[3]) * krPulseAlpha;
            CVec4 smear = spr->colour * tint;
            CVec2 smearOffset = spr->size * CVec2(fields[3], 0.0f);
            DrawStripRef(&smear, smearOffset, count);
            DrawStripRef(&smear, Vec2(-smearOffset.x, -smearOffset.y), count);
            return;
        }
        CVec4 ringStep;
        CVec2 step = spr->size * CVec2(0.0f, (fields[3] - krPulseStart) * 0.25f);
        CVec2 base = spr->size * CVec2(0.0f, -1.0f * 0.0f);     // no offset between the pairs (the game's y is -0.0f)
        ringStep.v = _mm_mul_ps(spr->colour.v, kRingTint.v);
        CVec4 ringColour = ringStep;
        CVec2 ring = step;
        for (int i = 0; i < 4; i++) {
            DrawStripRef(&ringColour, ring + base, count);
            DrawStripRef(&ringColour, Vec2(base.x - ring.x, base.y - ring.y), count);
            ring.x = step.x + ring.x;
            ring.y = step.y + ring.y;
            ringColour += ringStep;
        }
    }
}
