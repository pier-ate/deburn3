// render_003 (config/tu_split.csv tu 335, 0xF29B0-0xF2E70): the draw callback of the message-box item
// labels (CB3MessageBoxComponent::Func_D1830 installs it through SetupFontText).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "cg1/twodtext.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "render/eatrax.h"

extern CVec4 g_feMenuPulseColour;       // 0x00572470 (0.2, 0.2, 0.2, 0.16: per-ring colour of the pulse)

// FUNCTION: 0x000f29b0 DrawFeMenuText (NONMATCHING h10d 221 -> 198: the shadow colour is `dc` too (one colour per slot). Left: the outline
// offset is built from s through a second temporary in the game. h9c 234 -> 221: the sprite's colour read at each use instead of through a
// pointer and an alpha local; a `const float &` for `f[3] - 2.0f` gives 211, not used. w51q 278 -> 234: the m_2C < 2 colour and the pulse colour are ONE local `dc` (the game's colour at [esp+0x60] in both branches; a separate nested `c` took its own slot at [esp+0x40], which shifted every slot below), the first product written ctx * size (the game loads [ebx+0x10] first); left: our shadow/dc group sits at [esp+0x50] and the outline/loop-colour group at [esp+0x60], the game has them the other way round (VC orders the shared slots by weight: dc has the most references now; a function-level `c` assigned `c = dc` is 312; declaration order of shadow/outline/dc changed nothing), the game's s product goes through a temp at [esp+0x28] then s ([esp+0x20]) while ours stores s directly, the game stores outline.w before the s product; w50f/esc181 history follows: esc181: 602 -> 283. Rewritten in the render2d_005 form: cg1/twodtext.h's DrawTexStrip/DrawStripRef with the offsets as reference temporaries (`s * 3.0f`, `Vec2(nx, ny)` with ny hoisted and nx stored back after the call, CVec2(0, 0)), the font local, CVec2 products through operators (the game copies each result out of a temp) (372); the shadow/outline draws in an inner block, because the game reuses their colour slots for the m branches' colours ([esp+0x60] shadow/c/dc, [esp+0x50] outline/c), and m re-read as f[3] at every use (the game re-loads [ebx+0xc] each time, keeping ctx in EBX and the loop counter on the stack) (frame 0x94 -> 0x64, 283). Left: every slot below [esp+0x60] sits 8 lower than the game's (the game's s product temp is [esp+0x28], ours [esp+0x18], and the 3x temp [0x28] vs ours [0x10]) and the o = s copy comes after the shadow draw's set-up; tried: o = Vec2(s.x, s.y), o copied before the draw, o = s * 1.0f, the ring drawn on s itself (all within 1-10 diff lines of each other); esc429 283 -> 279: the driver keeps D3DDevice_SetPalette __stdcall (address taken, as render_007; ours passed stage 0 in EAX), `CVec2 s; s = ...` (279 vs 280); the shadow/outline colours still sit 16 lower than the game's (outline 0x40 vs 0x50))
// ctx = the text fields at +0x20 (font, text, 1/width, m_2C, textScale). Draws a drop shadow (3x the
// text scale), a four-way black outline and the text; then, with m_2C (+0x2C) >= 0, the selection
// effect: below 2 a horizontal smear fading with m_2C, from 2 on four vertical rings growing with m_2C.
void DrawFeMenuText(CFeSpriteDef *spr, void *ctxp)
{
    CFeTextCtx *ctx = (CFeTextCtx *)ctxp;
    const float *f = (const float *)ctxp;
    CVec4 dc;                           // the pulse colour / the m_2C < 2 colour: one local, at function level, so the branches share the shadow/outline slots
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
      {
        CVec4 outline;
        outline.y = outline.x = 0.0f;
        outline.z = 0.0f;
        dc.w = spr->colour.w * spr->colour.w * 0.75f;       // the shadow: black
        dc.x = 0.0f;
        dc.y = 0.0f;
        dc.z = 0.0f;
        outline.w = spr->colour.w;
        CVec2 s;
        s = spr->size * *(const CVec2 *)(f + 4);
        const CFont *font = ctx->font;
        DrawTexStrip(&dc, s * 3.0f, n, font->texture);
        CVec2 o = s;
        float ny = 0.0f - o.y;
        for (int i = 2; i != 0; i--) {
            DrawStripRef(&outline, o, n);
            float nx = 0.0f - o.x;
            DrawStripRef(&outline, Vec2(nx, ny), n);
            o.x = nx;
        }
      }
        DrawStripRef(&spr->colour, CVec2(0.0f, 0.0f), n);
        if (0.0f > f[3])
            return;
        if (f[3] < 2.0f) {
            dc.x = 1.0f;
            dc.y = 1.0f;
            dc.z = 1.0f;
            dc.w = (1.0f - f[3]) * 0.8f;
            dc.v = _mm_mul_ps(spr->colour.v, dc.v);
            CVec2 d = Vec2(spr->size.x * f[3], spr->size.y * 0.0f);
            DrawStripRef(&dc, d, n);
            DrawStripRef(&dc, Vec2(0.0f - d.x, 0.0f - d.y), n);
            return;
        }
        float k = (f[3] - 2.0f) * 0.25f;
        const CVec2 &size = spr->size;
        CVec2 step = Vec2(size.x * 0.0f, size.y * k);
        CVec2 base = Vec2(spr->size.x * 0.0f, spr->size.y * -0.0f);
        dc.v = _mm_mul_ps(spr->colour.v, g_feMenuPulseColour.v);
        CVec4 c = dc;
        CVec2 r = step;
        for (int i = 4; i != 0; i--) {
            DrawStripRef(&c, Vec2(r.x + base.x, r.y + base.y), n);
            DrawStripRef(&c, Vec2(base.x - r.x, base.y - r.y), n);
            r.x = step.x + r.x;
            r.y = step.y + r.y;
            c.v = _mm_add_ps(c.v, dc.v);
        }
    }
}
