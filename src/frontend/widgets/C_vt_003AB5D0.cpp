// Front-end widgets / presentation (config/tu_split.csv tu 313, 0xD3F30-0xD5DD0: headers H1 H2 H3 H5 H4 H6).
// The button-prompt widget's label builders (this=EDI) and its Func_D5DA0 wrapper.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "core/textbank.h"

extern CVec2 g_feLayoutPos[];           // 0x00407EB0 (.data pairs: anchors of the prompt row)
extern CVec4 g_feFadeColour2;           // 0x00557950 (g_feFade+0xD0)
void DrawFeTextCB(CFeSpriteDef *spr, void *ctx);    // 0x001C51A0 (2D library text draw callback)

typedef CFeSpriteDef *CFeSpritePtr;

// Prompt labels: a text sprite and a button glyph beside it, each allocated on first use in the
// layer of the widget. Only called from Func_D4700 (this=EDI).

// FUNCTION: 0x000d4080 BuildPromptLabelAlt (NONMATCHING xmm register assignment only: the game keeps the anchor x in xmm1 with a copy in xmm6 for the button anchor, we get xmm6=x and the copy in xmm0, and builds the button anchor from xmm6/xmm5 into [ebp-0x10]; tried: CVec2 anchor copy, float locals ax/ay, ay-first, x in place, -half+ax; esc11: also tried ax loaded first, x = ax; x -= half, textPos(ax - half), CVec2 anchor copy of g_feLayoutPos[6], re-reading the global for the anchor, x declared at its use)
void BuildPromptLabelAlt(C_vt_003AB5D0 *w)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    float half = g_feButtonSizes[3].x * 0.5f + 5.0f;
    float ax = g_feLayoutPos[6].x;
    float ay = g_feLayoutPos[6].y;
    float x = ax - half;
    if (!w->Raw<CFeSpritePtr>(0x28))
        w->Raw<CFeSpritePtr>(0x28) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[0xBFA];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, ay);
    w->Raw<CFeSpritePtr>(0x28)->SetupFontText(g_font, &textPos, &pivot, &g_feFadeColour2, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x54))
        w->Raw<CFeSpritePtr>(0x54) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    CVec2 anchor(ax, ay);
    w->Raw<CFeSpritePtr>(0x54)->SetupButton(&anchor, &btnPivot, 3);
}

// FUNCTION: 0x000d42e0
void BuildPromptLabelLeft(C_vt_003AB5D0 *w)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    float x = g_feButtonSizes[3].x * 0.5f + 5.0f;
    x += g_feLayoutPos[2].x;
    if (!w->Raw<CFeSpritePtr>(0x7C))
        w->Raw<CFeSpritePtr>(0x7C) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[0x147];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[2].y);
    w->Raw<CFeSpritePtr>(0x7C)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x90))
        w->Raw<CFeSpritePtr>(0x90) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x90)->SetupButton(&g_feLayoutPos[2], &btnPivot, 3);
}

// FUNCTION: 0x000d43d0
void BuildPromptLabelRight(C_vt_003AB5D0 *w)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    float x = g_feLayoutPos[4].x - (g_feButtonSizes[3].x * 0.5f + 5.0f);
    if (!w->Raw<CFeSpritePtr>(0x84))
        w->Raw<CFeSpritePtr>(0x84) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[0x1C7];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[4].y);
    w->Raw<CFeSpritePtr>(0x84)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x98))
        w->Raw<CFeSpritePtr>(0x98) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x98)->SetupButton(&g_feLayoutPos[4], &btnPivot, 3);
}

// FUNCTION: 0x000d44d0
void BuildPromptLabelFlag(C_vt_003AB5D0 *w, bool flag)
{
    int layer = w->m_layer;
    int texId = g_feTextureId;
    int textId = flag ? 0x1C5 : 0x1C6;
    float x = g_feLayoutPos[3].x - (g_feButtonSizes[8].x * 0.5f + 5.0f);
    if (!w->Raw<CFeSpritePtr>(0x80))
        w->Raw<CFeSpritePtr>(0x80) = g_feTexDict.Alloc(layer, texId);
    const unsigned short *text = g_textBank->strings[textId];
    CVec2 pivot(1.0f, 0.5f);
    CVec2 textPos(x, g_feLayoutPos[3].y);
    w->Raw<CFeSpritePtr>(0x80)->SetupFontText(g_font, &textPos, &pivot, &g_feFade.colour, text,
                                              DrawFeTextCB, 24.0f);
    if (!w->Raw<CFeSpritePtr>(0x94))
        w->Raw<CFeSpritePtr>(0x94) = g_feTexDict.Alloc(layer, texId);
    CVec2 btnPivot(0.5f, 0.5f);
    w->Raw<CFeSpritePtr>(0x94)->SetupButton(&g_feLayoutPos[3], &btnPivot, 8);
}

// FUNCTION: 0x000d5da0
void C_vt_003AB5D0::Func_D5DA0(int a, int b, int c)
{
    if (m_active)
        Release();
    Func_D4700(a, b, c);
}
