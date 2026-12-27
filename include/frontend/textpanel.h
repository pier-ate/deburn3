// The text-with-panel widget CB3TextComponent (g_widgetMgr.m_w4A30, 0x554960) for the online screens, where the game has
// its functions 0xEDA80 and 0xEDAF0 inlined. The plain functions are in src/frontend/widgets/textpanel.cpp; the
// bodies here must stay the same as those.
#ifndef FRONTEND_TEXTPANEL_H
#define FRONTEND_TEXTPANEL_H

#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "hud/hudwidget.h"
#include "frontend/online/terms.h"                  // g_feTextBoxParams
#include <float.h>
#include "render/graphicsmgr.h"

#ifndef FE_STYLED_TEXT_INLINE
#define FE_STYLED_TEXT_INLINE
// CFeSpriteDef::SetupStyledTextB (0x1C4EE0) as the caption arm expands it: the text, then textScale = scale / size.
static __forceinline void SetupStyledTextInline(CFeSpriteDef *sprite, float height, int style, const unsigned short *text,
                                                const CVec2 &scale, const CVec2 *anchor, const CVec2 *pivot,
                                                const CVec4 *colour, CFont *font)
{
    sprite->SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale.x / sprite->size.x, scale.y / sprite->size.y);
    sprite->textScale = *(CFeTextScale *)&ts;
}
#endif

// Builds the text sprite; `mode` picks a text box, otherwise a prompt or a styled text. a8 is the height of the text
// box (ShowTextPanel's `unused`); it must stay a const reference.
inline bool CB3TextComponent::BuildText(bool mode, const CVec2 *textPos, const CVec2 *textPivot,
                                     const unsigned short *text, float height, const float &a8, int a9, int a10)
{
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    if (mode) {
        g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
        g_feTextBoxParams.scale = 1.0f;
        g_feTextBoxParams.font = g_graphicsManager.m_font;
        g_feTextBoxParams.size = height;
        g_feTextBoxParams.a = -1;
        g_feTextBoxParams.b = -1;
        // Must go through the member, not a local pointer.
        Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30)->SetupTextBox(a8, textPos, textPivot, &g_feFade, text,
                          &g_feTextBoxParams, a9, 0);
    } else if ((char)a10) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30) = spr;
        ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, textPos, textPivot, &g_feFade.m_white, 1, 0, 0, height, (const wchar_t *)text, 0, FLT_MAX);
    } else {
        // Must be stored first and read back from the member.
        Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        SetupStyledTextInline(Raw<CFeSpriteDef *>(0x30), height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                              &g_feFade.colour, g_graphicsManager.m_font);
    }
    Raw<void *>(0x34) = 0;
    return true;
}

// The same as Release 0xEDD80 (textpanel.cpp): frees the text and the panel.
inline void CB3TextComponent::ReleaseInline()
{
    void *a = Raw<void *>(0x30);
    m_active = false;
    g_feFade.m_texDict.Free(m_layer + 1, a);
    void *b = Raw<void *>(0x34);
    if (b) {
        g_feFade.m_texDict.Free(m_layer, b);
        Raw<void *>(0x34) = 0;
    }
    Raw<void *>(0x30) = 0;
}

inline bool CB3TextComponent::ShowTextPanel(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                         const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int text,
                                         float height, bool mode, const float &unused, int a9, int a10)
{
    int root = g_feFade.m_texDict.m_textureId;
    bool ok = BuildText(mode, textPos, textPivot, (const unsigned short *)text, height, unused, a9, a10);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
    Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
    return ok;
}

#endif
