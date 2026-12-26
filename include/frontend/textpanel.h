// Header-inline twin of C_vt_003AB550::Func_EDA80 (0xEDA80) and Func_EDAF0 (0xEDAF0) (match_m21, match_m24).
//
// The online screens expand "build a text box and a panel sprite behind it" inline on
// g_widgetMgr.m_w4A30 (0x554960), with EDAF0 expanded inside EDA80, while 0xEDA80 itself calls 0xEDAF0
// out of line. One definition can't give both (an inlined EDA80 would call EDAF0 too), so these are
// the inline copies (R6e); the plain functions stay in src/frontend/widgets/widgets_010.cpp. Keep the
// two bodies identical to the plain ones.
//
// Harness note: LTCG still resolves the references of the arms that the constant `mode` folds away,
// so a driver using these needs SetPromptText, SetupFontText, g_feFade.m_white and g_2dTextDrawB.
#ifndef FRONTEND_TEXTPANEL_H
#define FRONTEND_TEXTPANEL_H

#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "hud/hudwidget.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"  // g_feTextBoxParams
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

// esc153: the box height a8 (ShowTextPanel's `unused`) is a const reference: the game reads a global height
// (g_fe_56F024 in 0xAA2F0, 0x98E80, 0x9C360) after the text sprite's Alloc, right at the SetupTextBox call
// (`movss xmm6,[..]` after `call 0x1C6850`); a by-value float loaded it before the Alloc. Computed heights
// (`size.x - 16`, 0x98BC0 MATCH kept) are temporaries and still load early. 0xAA2F0 72 -> 64, 0x98E80 64,
// 0x9C360 181 -> 173, 0xA9590 201 -> 193; no MATCH lost in frontend/online.
inline bool C_vt_003AB550::BuildText(bool mode, const CVec2 *textPos, const CVec2 *textPivot,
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
        // esc151: through the member, not a `spr` local: the sprite then takes ESI for the whole range and the
        // text/texture EDI/EBX, as in every online caller (0xA5EE0, 0x98BC0, 0x962C0, 0xB3840 MATCH); with the
        // local the text took ESI and a spare EBX cached 0 (the cluster `push edi` vs `push esi` at 0x1C2790).
        Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30)->SetupTextBox(a8, textPos, textPivot, &g_feFade, text,
                          &g_feTextBoxParams, a9, 0);
    } else if ((char)a10) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30) = spr;
        ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, textPos, textPivot, &g_feFade.m_white, 1, 0, 0, height, (const wchar_t *)text, 0, FLT_MAX);
    } else {
        // i9s / i9o: the sprite is stored first and re-read from its member for the inline SetupStyledTextB. The game
        // then keeps a second copy of the pointer (`mov edi,esi`); a local pointer loses it (0xB4770, 0x9CB60).
        Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        SetupStyledTextInline(Raw<CFeSpriteDef *>(0x30), height, 1, text, CVec2(2.0f, 2.0f), textPos, textPivot,
                              &g_feFade.colour, g_graphicsManager.m_font);
    }
    Raw<void *>(0x34) = 0;
    return true;
}

// The same body as the plain Release 0xEDD80 (widgets_010), expanded by the online screens (0x98BC0).
inline void C_vt_003AB550::ReleaseInline()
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

inline bool C_vt_003AB550::ShowTextPanel(int flags, const CVec2 *textPos, const CVec2 *textPivot,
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
