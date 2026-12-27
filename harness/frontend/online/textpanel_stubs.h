// Stubs for the folded arms of CB3TextComponent::ShowTextPanel / BuildText (include/frontend/textpanel.h,
// match_m24). The online screens always call them with mode = true, so the prompt-text and font-text
// arms are dead, but LTCG still resolves their references. Include from exactly one harness file per TU.
#ifndef HARNESS_TEXTPANEL_STUBS_H
#define HARNESS_TEXTPANEL_STUBS_H
#include "frontend/textpanel.h"

static void *volatile g_tpStubSink[4];
static void TextPanelDrawStub(CFeSpriteDef *spr, void *ctx) { g_tpStubSink[0] = spr; }
PFN_FeSpriteDraw const g_2dTextDrawB[] = { TextPanelDrawStub, TextPanelDrawStub };
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float h, const unsigned short *text, int d, float e)
{
    g_tpStubSink[1] = (void *)text;
}
// esc352: convention DIFF (builds regs[eax] caller-pop; game 0x1C1B20 this=ESI font=EAX height=XMM2, ret 0x14)
// but kept: the game body here (leaf 0x1C0F50 + SetupFontText) gave CB3OnlineOptimatchMenuPageStorage 787 -> 759 yet cost its
// 0xAA2F0 MATCH (0 -> 5) and CB3OnlineJoinGamePageStorage 957 -> 971 (0x9CB60 777 -> 791); 6 other includers unchanged.
#ifdef TP_FONTTEXT_REAL
// i6o: the game's convention and effects, for a TU that expands the font-text arm (0x9CB60, the join text)
static __declspec(noinline) float TpMeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
#endif
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
#ifdef TP_FONTTEXT_REAL
    // the body of cg1/render2d/sprites.cpp (MATCH): no volatile sinks, so callers keep loads of other objects
    float w = TpMeasureFontText(font, text);
    CFont **fontSlot = (CFont **)&invSize.x;
    const unsigned short **textSlot = (const unsigned short **)&invSize.y;
    float *invWidth = (float *)&drawData;
    *fontSlot = font;
    *textSlot = text;
    float sw = w * height;
    *invWidth = 1.0f / w;
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = sz;
    this->colour = *colour;
    this->draw = draw;
#else
    g_tpStubSink[2] = (void *)text;
#endif
#ifdef TP_FONTTEXT_CLOB
    // esc418: the game's set (0x1C1B20 writes xmm0,xmm1,xmm3,eax,ecx,edx; xmmclobber FEWER!: ours kept ECX)
    __asm { xorps xmm0, xmm0 } __asm { xorps xmm1, xmm1 } __asm { xorps xmm3, xmm3 }
    __asm { xor ecx, ecx } __asm { xor edx, edx }
#endif
}
#endif
