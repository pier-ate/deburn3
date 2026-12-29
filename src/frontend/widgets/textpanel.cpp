// A single text of the menus (CB3TextComponent, g_widgetMgr+0x4A30), with or without a panel behind it. +0x30 is the text,
// +0x34 the panel.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "frontend/fetextpos.h"
#include "frontend/barsprites.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include "frontend/online/terms.h"
#include <float.h>
#include "render/graphicsmgr.h"

// FUNCTION: 0x000eda80 ?ShowPanelText@CB3TextComponent@@
// Shows a text (see 0xEDAF0) with a panel behind it.
bool CB3TextComponent::ShowPanelText(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                               const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int text,
                               float height, bool wrap, float wrapWidth, int boxFlags, int withEffects)
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    bool ok = ShowText(wrap, textPos, textPivot, (const unsigned short *)text, height, wrapWidth, boxFlags, withEffects);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    m_panel = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | FEPANEL_LINES, 0);
    return ok;
}

// FUNCTION: 0x000edaf0 ?ShowText@CB3TextComponent@@
// Shows a text alone: with `wrap` one of several lines, at most `wrapWidth` wide; with `withEffects` one with effects; else
// a line with a black shadow, 2 pixels to the right and below. The order of the statements must stay.
bool CB3TextComponent::ShowText(bool wrap, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                               float height, float wrapWidth, int boxFlags, int withEffects)
{
    m_active = true;
    m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    if (wrap) {
        g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
        g_feTextBoxParams.lineGap = 1.0f;
        g_feTextBoxParams.font = g_graphicsManager.m_font;
        g_feTextBoxParams.size = height;
        g_feTextBoxParams.firstLine = -1;
        g_feTextBoxParams.lastLine = -1;
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_text = spr;
        spr->SetupTextBox(wrapWidth, textPos, textPivot, &g_frontEndShared, text,
                          &g_feTextBoxParams, boxFlags, 0);
    } else if ((char)withEffects) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_text = spr;
        ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, textPos, textPivot, &g_frontEndShared.m_white, 1, 0, 0, height, (const wchar_t *)text, 0, FLT_MAX);
    } else {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_text = spr;
        spr->SetupFontText(height, g_graphicsManager.m_font, textPos, textPivot, &g_frontEndShared.colour, text, g_2dTextDrawB[1]);
        CVec2 ts(2.0f / spr->size.x, 2.0f / spr->size.y);
        spr->textScale = *(CFeTextScale *)&ts;
    }
    m_panel = 0;
    return true;
}

// FUNCTION: 0x000edc70 ?ShowCaption@CB3TextComponent@@
// Shows text `textId` with a black shadow and a black outline (DrawFeCaptionText), whose colour (+0x10), distance (+0x20)
// and width of the outline (+0x28) are kept here. Can be called again to change the text.
bool CB3TextComponent::ShowCaption(const CVec2 *anchor, const CVec2 *pivot, int textId, float height)
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    if (!m_active) {
        m_active = true;
        m_0B = false;
    }
    if (!m_text)
        m_text = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
    CVec4 colour;
    colour.x = 0.0f;
    colour.y = 0.0f;
    colour.z = 0.0f;
    colour.w = 1.0f;
    m_shadowColour = colour;
    CFeSpriteDef *spr = m_text;
    m_shadowDistance = CVec2(3.0f, 3.0f);
    m_outlineWidth = CVec2(1.0f, 1.0f);
    spr->SetupFontText(height, g_graphicsManager.m_font, anchor, pivot, &g_frontEndShared.colour, g_textBank->strings[textId], DrawFeCaptionText);
    CVec2 ts(1.0f / spr->size.x, 1.0f / spr->size.y);
    spr->textScale = *(CFeTextScale *)&ts;
    *(int *)&spr->drawParam = (int)&m_shadowColour;
    m_panel = 0;
    return true;
}

// FUNCTION: 0x000edd80
void CB3TextComponent::Release()
{
    CFeSpriteDef *text = m_text;
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer + 1, text);
    CFeSpriteDef *panel = m_panel;
    if (panel) {
        g_frontEndShared.m_spritePool.Free(m_layer, panel);
        m_panel = 0;
    }
    m_text = 0;
}

CFeTextBoxParams g_feTextBoxParams;                      // 0x00571DA0
