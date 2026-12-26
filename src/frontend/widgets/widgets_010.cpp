// Front-end widgets C_vt_003AB590 / C_vt_003AB550 (config/tu_split.csv tu 326, 0xED960-0xEDDC0).
// C_vt_003AB590 (g_widgetMgr+0x4A10) is a caret/highlight box under a text sprite; C_vt_003AB550
// (g_widgetMgr+0x4A30) a two-sprite panel.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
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

// FUNCTION: 0x000ed960 ?Slot0@C_vt_003AB590@@ (esc561 MATCH 2 -> 0: the second sum's field offset through an int local `indexField = 0x18` (perm2 dp found `Raw<int>(var)`); history: esc285: 14 -> 2 with the real FeTextCharSize 0x1C34A0 body in widgets_010.textpos.cpp (was an opaque g_tpSink stand-in); left: only the second index sum's loads, game edi=[+0x1c] early and edx=[+0x18] late, ours the other way; tried (all 2): operand order, unsigned/int index local, ((int *)this)[6]/[7] access, a local for either field, index+0x1C in the first call, `pos = ..; pos.x = pos.x - 2` (build/agent_esc285/v_ed960*.txt); earlier esc36: frame now right (harness: ALIGN_NEED in the 0x1C3380/0x1C34A0 stand-ins, called from a non-aligned HarnessEntry); left: the second index sum is loaded as edi=[+0x1c], edx=[+0x18] and the first result's x-2.0 is computed before the sprite/index loads; ours loads [+0x18] into edi; tried: shared/separate out temps, pivot reusing the first out buffer (fixes the frame), operand order, locals for index/sprite; sv51_07: `pos = *f()` vs init, y-first copy, pos.x -= 2 after the second call, Raw(0x18) for the first index, 200 s permuter: all 14 or worse; suspect: the opaque FeTextCharPos/FeTextCharSize stand-ins in widgets_010.textpos.cpp (try the real render2d_005 bodies); best score 14; esc300 (all 2): one index local reused for both sums, `ci = base; ci += ..`, a local struct view of +0x0C..+0x1C (int and unsigned, either operand order); worse: `int &` reference to either field 15/17, `index = Raw(0x18)` re-read 14; the add's operands are canonicalised, no source order reaches the game's; best score 2)
// Per-frame update: while the screen is in phase 5 and the tracked character index changed,
// re-places the highlight sprite under that character.
void C_vt_003AB590::Slot0(int arg)
{
    if (g_feFade.m_phase == 5) {
        unsigned index = *Raw<unsigned short *>(0x0C);
        if (Raw<int>(0x18) != (int)index) {
            int root = g_feFade.m_texDict.m_textureId;
            Raw<int>(0x18) = index;
            // esc561: the offset through a local (folded only after the add's operands are ordered)
            // gives the game's operand order for the second sum; Raw<int>(0x18) directly swaps them.
            int indexField = 0x18;
            CVec2 pivot, tmp2;
            CVec2 pos = *FeTextCharPos(Raw<CFeSpriteDef *>(0x10), &pivot, Raw<int>(0x1C) + index);
            pos.x -= 2.0f;
            CVec2 sz = *FeTextCharSize(Raw<CFeSpriteDef *>(0x10), &tmp2, Raw<int>(0x1C) + Raw<int>(indexField));
            sz.x += 4.0f;
            if (!Raw<CFeSpriteDef *>(0x14))
                Raw<CFeSpriteDef *>(0x14) = g_feFade.m_texDict.Alloc(root, m_layer);
            pivot.x = 0.0f;
            pivot.y = 0.0f;
            Raw<CFeSpriteDef *>(0x14)->SetupText(&pos, &pivot, &sz, 0x20, 0.0f);
        }
    }
}

// FUNCTION: 0x000eda50
void C_vt_003AB590::Release()
{
    void *block = Raw<void *>(0x14);
    m_active = false;
    if (block) {
        g_feFade.m_texDict.Free(m_layer, block);
        Raw<void *>(0x14) = 0;
    }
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CFeTextBoxParams g_feTextBoxParams;                      // 0x00571DA0
// ==== end of data ====
