// The text-with-panel widget CB3TextComponent (g_widgetMgr.m_text, 0x554960) for the online screens, where the game has
// its functions 0xEDA80 and 0xEDAF0 inlined. The plain functions are in src/frontend/widgets/textpanel.cpp; the
// bodies here must stay the same as those.
#ifndef FRONTEND_TEXTPANEL_H
#define FRONTEND_TEXTPANEL_H

#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/fetextpos.h"
#include "frontend/barsprites.h"
#include "hud/hudwidget.h"
#include "frontend/online/terms.h"                  // g_feTextBoxParams
#include <float.h>
#include "render/graphicsmgr.h"

#ifndef FE_STYLED_TEXT_INLINE
#define FE_STYLED_TEXT_INLINE
// CFeSpriteDef::SetupStyledTextB (0x1C4EE0) written out for BuildText's line with a shadow: the text, then the shadow's distance
// (`scale`, in pixels) as a part of the sprite's size.
static __forceinline void SetupStyledTextInline(CFeSpriteDef *sprite, float height, int style, const unsigned short *text,
                                                const CVec2 &scale, const CVec2 *anchor, const CVec2 *pivot,
                                                const CVec4 *colour, CFont *font)
{
    sprite->SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale.x / sprite->size.x, scale.y / sprite->size.y);
    sprite->textScale = *(CFeTextScale *)&ts;
}
#endif

// Builds the text sprite: with `wrap` a text of several lines, at most `wrapWidth` wide, otherwise a text with effects or a
// line with a black shadow. wrapWidth must stay a const reference.
inline bool CB3TextComponent::BuildText(bool wrap, const CVec2 *textPos, const CVec2 *textPivot,
                                     const unsigned short *text, float height, const float &wrapWidth, int boxFlags,
                                     int withEffects)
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
        // Must go through the member, not a local pointer.
        m_text = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_text->SetupTextBox(wrapWidth, textPos, textPivot, &g_frontEndShared, text,
                          &g_feTextBoxParams, boxFlags, 0);
    } else if ((char)withEffects) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_text = spr;
        ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, textPos, textPivot, &g_frontEndShared.m_white, 1, 0, 0, height, (const wchar_t *)text, 0, FLT_MAX);
    } else {
        // Must be stored first and read back from the member.
        m_text = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        SetupStyledTextInline(m_text, height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                              &g_frontEndShared.colour, g_graphicsManager.m_font);
    }
    m_panel = 0;
    return true;
}

// The same as Release 0xEDD80 (textpanel.cpp): frees the text and the panel.
inline void CB3TextComponent::ReleaseInline()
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

// The same as ShowPanelText 0xEDA80 (textpanel.cpp): a text (`text` is its address) and a panel behind it. `flags`: FEPANEL_;
// FEPANEL_LINES is always added.
inline bool CB3TextComponent::ShowTextPanel(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                         const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int text,
                                         float height, bool wrap, const float &wrapWidth, int boxFlags, int withEffects)
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    bool ok = BuildText(wrap, textPos, textPivot, (const unsigned short *)text, height, wrapWidth, boxFlags, withEffects);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    m_panel = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | FEPANEL_LINES, 0);
    return ok;
}

#endif
