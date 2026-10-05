// HUD popup text sprites (config/tu_split.csv, 0x5AA60-0x5E8C0; provisional TU). Only
// CHudSprite::SetPromptText is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hudwidget.h"
#include "core/vec2.h"
#include "core/conv.h"
#include "core/vec4.h"

// The text part of a sprite (CHudSprite +0x20, filled by SetPromptText; CHudSprite names those
// bytes u/v/textScale). Placeholder names.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          m_0c;                // +0x0C
    unsigned char  m_10;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    char           m_12;                // +0x12
    unsigned char  m_13;                // +0x13
    float          tableValue;          // +0x14 g_hudPromptTable[index]
};

struct CUiFadeEntry { float a, b; };
extern float g_hudPromptTable[];        // 0x0054FE20 (placeholder)
extern CUiFadeEntry g_uiFadeTable[];    // 0x0049FAC8 (placeholder; g_uiClock+0x30)

// 0x5DFD0 (scale=EAX, view on the stack): measures the text; returns an index into g_uiFadeTable
// (0 for none). The three draw callbacks: placeholders.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);
void PromptDrawA(CHudSprite *spr, void *ctx);       // 0x5AC20
void PromptDrawB(CHudSprite *spr, void *ctx);       // 0x5B670
void PromptDrawC(CHudSprite *spr, void *ctx);       // 0x5C380

// FUNCTION: 0x0005aa60 ?SetPromptText@CHudSprite@@QAEXPAUCFont@@PBGPBUCVec2@@2PBUCVec4@@HHHMHM@Z (NONMATCHING everything else matches; only the head store order differs: the game stores +0x13 then the floats +8/+0xc and the byte +0x10 last (with dl=a, al=d); ours emits the +0x10 byte before the floats; tried: store orders of the byte fields, CONV_STACK(c), CVec2 declaration order, named result local, f <= 0 compare)
// Sets up a text sprite from a string: positions it by its pivot, shrinks it to fit maxWidth and
// picks the draw callback by `type` (this=EDI, font=EAX, text=ECX, the rest on the stack).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(c);                      // the game keeps it on the stack (byte store first)
    CPromptTextView *view = (CPromptTextView *)((char *)this + 0x20);
    view->font = font;
    view->text = text;
    view->m_10 = (unsigned char)a;
    view->m_13 = (unsigned char)d;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->type = (char)c;
    view->m_12 = 0;
    view->tableValue = g_hudPromptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_uiFadeTable[n].a - (0.5f - g_uiFadeTable[n].b) * 0.4f;
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    HudDrawFn fn;
    switch (c) {
    case 0:
    case 1: fn = PromptDrawA; break;
    case 2: fn = PromptDrawB; break;
    case 3: fn = PromptDrawC; break;
    }
    CVec2 offset = *pivot * size;
    this->pos = *pos - offset;
    this->size = size;
    this->colour = *colour;
    draw = fn;
}

// 0x1C7710 (corners=EAX, colour=ECX, the rest on the stack): queue a textured polygon (hud/hudwidget.h's
// HudDrawPoly; frontend/feicons.h declares the same function).
void Draw2DPoly(const CVec2 *corners, const CVec4 *colour, const CVec2 *origin, int count,
                const CVec2 *uvs);
extern CVec4 g_colourWhite;             // 0x003FFB40 (1, 1, 1, 1)

// HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp, but with the operands named directly in
// the asm, which is how this function's copy comes out (no spill of the two addresses).
static __forceinline CVec4 LerpDirect(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// FUNCTION: 0x0005dd40 ?DrawFadeQuads@@YAXPBUCVec4@@PBUCVec2@@1000HM@Z (NONMATCHING right shape, register params (dir=EAX, span=ECX) and frame size 0x94 vs 0xA4: the game keeps the loop Lerp result in its own slot [esp+0xA0] and the prologue/loop colours in different slots, and schedules the det loads differently; tried: LerpDirect hand-asm, driver caller with a CVec4, declaration order, unsigned do/while, named tint locals)
// Draw a run of quads whose colour fades along an axis: each group of corners takes the colour
// between `to` and `from` (both tinted by `base`, then faded towards white by `fade`) given by
// where the quad's mid-point falls along the axis (dir, span; axisA=EAX, axisB=ECX, the rest on
// the stack).
void DrawFadeQuads(const CVec4 *base, const CVec2 *dir, const CVec2 *span, const CVec4 *from,
                   const CVec4 *to, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs,
                   int count, float fade)
{
    float inv = 1.0f / (span->y * dir->x - span->x * dir->y);
    CVec2 axis(inv * (0.0f - dir->y), dir->x * inv);
    CVec4 colourFrom = LerpDirect(*from, g_colourWhite, fade) * *base;
    CVec4 colourTo = LerpDirect(*to, g_colourWhite, fade) * *base;
    if (count >= 4) {
        const CVec2 *quad = corners;
        unsigned n = (unsigned)(count + 2) / 3;
        do {
            CVec2 sum = quad[0] + quad[3];
            CVec2 mid = sum * 0.5f;
            float s = ClampF(mid.y * axis.y + mid.x * axis.x, 0.0f, 1.0f);
            CVec4 colour = LerpDirect(colourFrom, colourTo, s);
            Draw2DPoly(quad, &colour, origin, 4, uvs);
            quad += 6;
            uvs += 6;
        } while (--n != 0);
    }
}

#include "game/eventrequest.h"

// FUNCTION: 0x0005e6c0 ?Reset@CEventRequest@@QAEXXZ (NONMATCHING all stores and order match; only registers differ: game zero=EDX/one=EAX, ours zero=EAX/one=EDX; tried: one/zero locals, bool field stores)
// Clears the event request to its defaults (this=ECX).
void CEventRequest::Reset()
{
    int *w = (int *)this;
    char *bp = (char *)this;
    const int zero = 0;
    m_state = 0;
    m_mode = 0;
    m_rules[0] = 0;
    m_rules[1] = 0;
    m_rules[2] = 0;
    w[6] = 5;
    NumPlayers() = 0;
    m_numCars = 4;
    w[0x2c / 4] = 0;
    w[0x30 / 4] = 0;
    w[0x34 / 4] = 0;
    *((char *)this + 0x176) = 0;
    w[0x38 / 4] = 0;
    w[8] = 1;
    NumEvents() = 1;
    for (int i = 0; i < 8; i++) {
        w[0x3c / 4 + i] = 0;
        w[0x5c / 4 + i] = 0;
        m_cars[i].lo = 0;
        m_cars[i].hi = 0;
        m_colours[i] = 0;
    }
    w[0xe0 / 4] = 0;
    w[0xe4 / 4] = 0;
    w[0xe8 / 4] = 0;
    w[0xec / 4] = 0;
    w[0x14c / 4] = 0;
    for (int i = 0; i < 5; i++) {
        w[0xf0 / 4 + i * 2] = 0;
        w[0xf4 / 4 + i * 2] = 0;
        w[0x118 / 4 + i] = 0;
        w[0x12c / 4 + i] = 0;
    }
    w[0x140 / 4] = 0;
    w[0x144 / 4] = 0;
    w[0x148 / 4] = 0;
    w[0x150 / 4] = 0;
    w[0x154 / 4] = 2;
    *((unsigned char *)this + 0x170) = 10;
    *((char *)this + 0x172) = 0;
    m_171 = true;
    *((char *)this + 0x173) = 0;
    m_twoPlayers = false;
    m_177 = false;
    float one = 1.0f;
    *(float *)((char *)this + 0x164) = one;
    *(float *)((char *)this + 0x168) = one;
    *(float *)((char *)this + 0x16c) = one;
}
