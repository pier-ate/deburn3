// render_004 (config/tu_split.csv 0xF67B0-0xF8480): front-end text measuring.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/maths.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"          // Vec4Min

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

// The text-sprite fields SetText fills after the common ones (+0x20 .. +0x37).
struct SFeTextTail
{
    const unsigned short *text;         // +0x20
    float                 invWidth;     // +0x24 1 / the string's width (0 when it has none)
    float                 invX;         // +0x28
    float                 invY;         // +0x2C
    unsigned char         colour[3];    // +0x30 colour clamped to 1, as bytes
    unsigned char         flags;        // +0x33
    unsigned char         colour2[3];   // +0x34
    unsigned char         zero;         // +0x37
};

void FeTextDrawA(CFeSprite *spr, void *ctx);            // 0xF7C20 (flags & 0x10)
void FeTextDrawB(CFeSprite *spr, void *ctx);            // 0xF6DC0
void NullFunction();                                    // 0x20CD0

// FUNCTION: 0x000f68e0 ?SetText@CFeSprite@@ (NONMATCHING body, vector math, ftol2 bytes and store order close; differs in the stack layout: the game has this + pos, colour, colour2, height, scale, flags, maxWidth on the stack (ret 0x20) with text=EAX, pivot=ECX, ours puts pos in a register (colour at +0xC) and text at +0x24, and pinning pos/colour/colour2/flags with CONV_STACK moves text to the stack (ret 0x24); MeasureFeText (NONMATCHING callee) also keeps 0.0f in xmm3; tried: CONV_STACK_THIS, CONV_STACK on floats only, on every stack param, invWidth store order)
// Lays a string out in this sprite: its width is measured, scaled by height * scale and limited to
// maxWidth; the sprite is placed at pos - pivot * size and takes the colour(s) and a draw callback.
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    CONV_STACK_THIS();
    CONV_STACK(height);
    CONV_STACK(scale);
    CONV_STACK(maxWidth);
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    float w = MeasureFeText(text, flags);
    float sx;
    float invW = 0.0f;
    PFN_FeSpriteFn fn;
    if (w > 0.0f) {
        sx = MinF(w * height * scale, maxWidth);
        invW = 1.0f / w;
        fn = (flags & 0x10) ? FeTextDrawA : FeTextDrawB;
    } else {
        sx = height;
        fn = (PFN_FeSpriteFn)NullFunction;
    }
    CVec4 c;
    if (flags & 8) {
        c = *colour;
    } else {
        c.x = 1.0f;
        c.y = 1.0f;
        c.z = 1.0f;
        c.w = colour->w;
    }
    Place(*pos, *pivot, CVec2(sx, height), c, fn);
    SFeTextTail *t = (SFeTextTail *)((char *)this + 0x20);
    t->text = text;
    t->invX = 1.0f / sx;
    t->invY = 1.0f / height;
    t->invWidth = invW;
    CVec4 b0 = Vec4Min(*colour, one) * 255.99f;
    t->colour[0] = (unsigned char)b0.x;
    t->colour[1] = (unsigned char)b0.y;
    t->colour[2] = (unsigned char)b0.z;
    CVec4 b1 = Vec4Min(*colour2, one) * 255.99f;
    t->colour2[0] = (unsigned char)b1.x;
    t->colour2[1] = (unsigned char)b1.y;
    t->colour2[2] = (unsigned char)b1.z;
    t->flags = flags;
    t->zero = 0;
}
