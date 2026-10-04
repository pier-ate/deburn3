// HUD popup text sprites (config/tu_split.csv, 0x5AA60-0x5E8C0; provisional TU). Only
// CHudSprite::SetPromptText is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hudwidget.h"
#include "core/vec2.h"
#include "core/conv.h"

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
