// Front-end widgets C_vt_003AB590 / C_vt_003AB550 (config/tu_split.csv tu 326, 0xED960-0xEDDC0).
// C_vt_003AB590 (g_widgetMgr+0x4A10) is a caret/highlight box under a text sprite; C_vt_003AB550
// (g_widgetMgr+0x4A30) a two-sprite panel.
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
#include "net/fesprites.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include <float.h>
#include "render/graphicsmgr.h"

// FUNCTION: 0x000eda80 ?Func_EDA80@C_vt_003AB550@@
// (esc5: the dead push ecx is the R7b alignment pad; the harness needs ALIGN_PROVIDER() in HarnessEntry)
// Builds a text (0xEDAF0) and a panel sprite behind it.
bool C_vt_003AB550::Func_EDA80(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                               const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int text,
                               float height, bool mode, float unused, int a9, int a10)
{
    int root = g_feFade.m_texDict.m_textureId;
    bool ok = Func_EDAF0(mode, textPos, textPivot, (const unsigned short *)text, height, unused, a9, a10);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
    Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
    return ok;
}

// FUNCTION: 0x000edaf0 ?Func_EDAF0@C_vt_003AB550@@
// (match_m24: needs CFeTexDict::Alloc declared (parent, layer) (feheap.h), the root local after the flag stores
// (the game loads it once into ECX and pushes it in the entry block for all three arms), the stores in the
// order offset, scale, font, size (also right for the inline copies in frontend/textpanel.h), and g_graphicsManager.m_font
// escaped in the harness (it is g_graphicsManager+0x10))
// Builds the text of the panel: a text box (mode), a prompt text (a10) or a caption text sprite.
bool C_vt_003AB550::Func_EDAF0(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                               float height, float a8, int a9, int a10)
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
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30) = spr;
        spr->SetupTextBox(a8, textPos, textPivot, &g_feFade, text,
                          &g_feTextBoxParams, a9, 0);
    } else if ((char)a10) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30) = spr;
        ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, textPos, textPivot, &g_feFade.m_white, 1, 0, 0, height, (const wchar_t *)text, 0, FLT_MAX);
    } else {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        Raw<CFeSpriteDef *>(0x30) = spr;
        spr->SetupFontText(height, g_graphicsManager.m_font, textPos, textPivot, &g_feFade.colour, text, g_2dTextDrawB[1]);
        CVec2 ts(2.0f / spr->size.x, 2.0f / spr->size.y);
        spr->textScale = *(CFeTextScale *)&ts;
    }
    Raw<void *>(0x34) = 0;
    return true;
}

// FUNCTION: 0x000edc70 ?Func_EDC70@C_vt_003AB550@@
// (match_m24: the flag/root register swap at entry was CFeTexDict::Alloc's parameter order, see feheap.h;
// the SetupFontText stand-in must clobber XMM0-3, the constant 1.0 stays in XMM4)
// Lays the string out in the (lazily allocated) caption sprite; +0x10..+0x2C is the draw callback's context.
bool C_vt_003AB550::Func_EDC70(const CVec2 *anchor, const CVec2 *pivot, int textId, float height)
{
    int root = g_feFade.m_texDict.m_textureId;
    if (!m_active) {
        m_active = true;
        m_0B = false;
    }
    if (!Raw<CFeSpriteDef *>(0x30))
        Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    CVec4 colour;
    colour.x = 0.0f;
    colour.y = 0.0f;
    colour.z = 0.0f;
    colour.w = 1.0f;
    Raw<CVec4>(0x10) = colour;
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x30);
    Raw<CVec2>(0x20) = CVec2(3.0f, 3.0f);
    Raw<CVec2>(0x28) = CVec2(1.0f, 1.0f);
    spr->SetupFontText(height, g_graphicsManager.m_font, anchor, pivot, &g_feFade.colour, g_textBank->strings[textId], DrawFeCaptionText);
    CVec2 ts(1.0f / spr->size.x, 1.0f / spr->size.y);
    spr->textScale = *(CFeTextScale *)&ts;
    *(int *)&spr->m_2C = (int)&Raw<char>(0x10);
    Raw<void *>(0x34) = 0;
    return true;
}

// FUNCTION: 0x000edd80
void C_vt_003AB550::Release()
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CFeTextBoxParams g_feTextBoxParams;                      // 0x00571DA0
// ==== end of data ====
