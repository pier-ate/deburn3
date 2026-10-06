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

// FUNCTION: 0x000ed960 ?Slot0@C_vt_003AB590@@ (NONMATCHING esc36: frame now right (harness: ALIGN_NEED in the 0x1C3380/0x1C34A0 stand-ins, called from a non-aligned HarnessEntry); left: the second index sum is loaded as edi=[+0x1c], edx=[+0x18] and the first result's x-2.0 is computed before the sprite/index loads; ours loads [+0x18] into edi; tried: shared/separate out temps, pivot reusing the first out buffer (fixes the frame), operand order, locals for index/sprite)
// Per-frame update: while the screen is in phase 5 and the tracked character index changed,
// re-places the highlight sprite under that character.
void C_vt_003AB590::Slot0(int arg)
{
    if (g_feScreenPhase == 5) {
        unsigned index = *Raw<unsigned short *>(0x0C);
        if (Raw<int>(0x18) != (int)index) {
            int root = g_feTextureId;
            Raw<int>(0x18) = index;
            CVec2 pivot, tmp2;
            CVec2 pos = *FeTextCharPos(Raw<CFeSpriteDef *>(0x10), &pivot, Raw<int>(0x1C) + index);
            pos.x -= 2.0f;
            CVec2 sz = *FeTextCharSize(Raw<CFeSpriteDef *>(0x10), &tmp2, Raw<int>(0x1C) + Raw<int>(0x18));
            sz.x += 4.0f;
            if (!Raw<CFeSpriteDef *>(0x14))
                Raw<CFeSpriteDef *>(0x14) = g_feTexDict.Alloc(m_layer, root);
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
        g_feTexDict.Free(block, m_layer);
        Raw<void *>(0x14) = 0;
    }
}

// FUNCTION: 0x000edd80
void C_vt_003AB550::Release()
{
    void *a = Raw<void *>(0x30);
    m_active = false;
    g_feTexDict.Free(a, m_layer + 1);
    void *b = Raw<void *>(0x34);
    if (b) {
        g_feTexDict.Free(b, m_layer);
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
    int root = g_feTextureId;
    bool ok = Func_EDAF0(mode, textPos, textPivot, (const unsigned short *)text, height, unused, a9, a10);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(m_layer, root);
    Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
    return ok;
}

// FUNCTION: 0x000edaf0 ?Func_EDAF0@C_vt_003AB550@@ (NONMATCHING convention and the caller 0xEDA80 match (esc25); the game hoists the
// three arms' common Alloc set-up (push g_feTextureId, mov ecx,&g_feTexDict) into the entry block and stores g_feTextBoxParams in
// another order; tried: g_feTextBoxParams store orders, Alloc before the stores in the text-box arm. A root local
// (`int root = g_feTextureId;`) hoists the load but swaps the convention (text=EAX, mode=CL) and loses 0xEDA80: see
// ltcg-matching.md "Disabled callees" (esc25))
// Builds the text of the panel: a text box (mode), a prompt text (a10) or a caption text sprite.
bool C_vt_003AB550::Func_EDAF0(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text,
                               float height, float a8, int a9, int a10)
{
    m_active = true;
    m_0B = false;
    if (mode) {
        g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
        g_feTextBoxParams.size = height;
        g_feTextBoxParams.scale = 1.0f;
        g_feTextBoxParams.font = g_font;
        g_feTextBoxParams.a = -1;
        g_feTextBoxParams.b = -1;
        CFeSpriteDef *spr = g_feTexDict.Alloc(m_layer + 1, g_feTextureId);
        Raw<CFeSpriteDef *>(0x30) = spr;
        spr->SetupTextBox(a8, textPos, textPivot, &g_feFade, text,
                          &g_feTextBoxParams, a9, 0);
    } else if ((char)a10) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(m_layer + 1, g_feTextureId);
        Raw<CFeSpriteDef *>(0x30) = spr;
        ((CHudSprite *)spr)->SetPromptText(g_font, (const wchar_t *)text, textPos, textPivot,
                                           (const CVec4 *)g_feCameraTarget, 1, 0, 0, height, 0, FLT_MAX);
    } else {
        CFeSpriteDef *spr = g_feTexDict.Alloc(m_layer + 1, g_feTextureId);
        Raw<CFeSpriteDef *>(0x30) = spr;
        spr->SetupFontText(g_font, textPos, textPivot, &g_feFade.colour, text,
                           g_2dTextDrawB[1], height);
        CVec2 ts(2.0f / spr->size.x, 2.0f / spr->size.y);
        spr->textScale = *(CFeTextScale *)&ts;
    }
    Raw<void *>(0x34) = 0;
    return true;
}

// FUNCTION: 0x000edc70 ?Func_EDC70@C_vt_003AB550@@ (NONMATCHING the byte flag and g_feTextureId swap registers at entry (game: al=flag, ecx=root pushed for Alloc; ours cl/eax) and the three scratch temporaries follow; tried: root local at top / direct arg / after the flag block, sprite local, SetupFontText stand-in clobbering XMM0-3 (needed for the constant 1.0 in XMM4, matches))
// Lays the string out in the (lazily allocated) caption sprite; +0x10..+0x2C is the draw callback's context.
bool C_vt_003AB550::Func_EDC70(const CVec2 *anchor, const CVec2 *pivot, int textId, float height)
{
    int root = g_feTextureId;
    if (!m_active) {
        m_active = true;
        m_0B = false;
    }
    if (!Raw<CFeSpriteDef *>(0x30))
        Raw<CFeSpriteDef *>(0x30) = g_feTexDict.Alloc(m_layer + 1, root);
    CVec4 colour;
    colour.x = 0.0f;
    colour.y = 0.0f;
    colour.z = 0.0f;
    colour.w = 1.0f;
    Raw<CVec4>(0x10) = colour;
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x30);
    Raw<CVec2>(0x20) = CVec2(3.0f, 3.0f);
    Raw<CVec2>(0x28) = CVec2(1.0f, 1.0f);
    spr->SetupFontText(g_font, anchor, pivot, &g_feFade.colour, g_textBank->strings[textId],
                       DrawFeCaptionText, height);
    CVec2 ts(1.0f / spr->size.x, 1.0f / spr->size.y);
    spr->textScale = *(CFeTextScale *)&ts;
    *(int *)&spr->m_2C = (int)&Raw<char>(0x10);
    Raw<void *>(0x34) = 0;
    return true;
}
