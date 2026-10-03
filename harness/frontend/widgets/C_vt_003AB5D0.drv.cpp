// Harness driver for src/frontend/widgets/C_vt_003AB5D0.cpp.
#define FE_WIDGETMGR
#define FE_ALLOC
#include "widget_standins.h"
#include "../../../src/frontend/render/render_001.cpp"      // the real CFeSpriteDef::SetupButton

CFont *g_font;
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
// Real shape (widget_standins.h FE_FONTTEXT) but clobbering XMM0-XMM3 like the original.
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
    __asm xorps xmm3, xmm3
}
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };

CFeTexDict g_feTexDict;
int        g_feTextureId;
CTextBank *g_textBank;
CFeFade    g_feFade;
CVec4      g_feFadeColour2;
CVec4      g_feWhite;
CVec2      g_feButtonSizes[16];
CVec2      g_feLayoutPos[8];
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctx) { g_feSink[2] = (int)spr; }
void DrawFeTextCB(CFeSpriteDef *spr, void *ctx) { g_feSink[3] = (int)spr; }

void C_vt_003AB5D0::Slot0(int arg) { g_feClob(); }
void C_vt_003AB5D0::Release() { g_feClob(); }

// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall FastSink(int a, int b) { g_feSink[6] = a + b; g_feClob(); }
PIN_FUNC(FastSink);
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    FastSink(0, c);
    g_feClob();
    g_feSink[7] = a + b + (int)this;
}

void BuildPromptLabelFlag(C_vt_003AB5D0 *w, bool flag);
void BuildPromptLabelLeft(C_vt_003AB5D0 *w);
void BuildPromptLabelAlt(C_vt_003AB5D0 *w);
void BuildPromptLabelRight(C_vt_003AB5D0 *w);

C_vt_003AB5D0 g_widget;
void *volatile g_feEscape5D0[] = { &g_feTexDict, &g_feTextureId, &g_textBank, &g_feFade, &g_feFadeColour2,
                                   &g_feButtonSizes, &g_feLayoutPos };

extern "C" __declspec(dllexport) void HarnessEntry(int a, int b, int c)
{
    BuildPromptLabelFlag(&g_widget, false);
    BuildPromptLabelLeft(&g_widget);
    BuildPromptLabelAlt(&g_widget);
    BuildPromptLabelRight(&g_widget);
    g_widget.Func_D5DA0(a, b, c);
}
