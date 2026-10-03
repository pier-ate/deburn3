// Front-end widget C_vt_003AB520 (g_widgetMgr+0x5B58, a selectable list) and C_vt_003AB4A8
// (g_widgetMgr+0x49D0, a text box) (config/tu_split.csv, 0xE9DA0-0xED530). Only the small
// helpers so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/fetextfit.h"
#include "cg1/fenode.h"
#include "cg1/wstring.h"
#include "net/fesprites.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"

extern CVec4 g_feBackdropColour;        // 0x00557980

// FUNCTION: 0x000ea950
// One entry up, with the VERTICAL cue (CSfxPlayer::Func_141400 inlined).
void C_vt_003AB520::SelectPrev()
{
    int index = Raw<int>(0x64);
    if (index > 0) {
        Select(index - 1);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
}

// FUNCTION: 0x000ea9b0
// One entry down, with the VERTICAL cue.
void C_vt_003AB520::SelectNext()
{
    int index = Raw<int>(0x64);
    if (index < Raw<int>(0x60) - 1) {
        Select(index + 1);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
}

// FUNCTION: 0x000ec920 ?FeFitText@@YGPBGHPAY08GHPBG@Z (NONMATCHING the trim loop's sum is `addss xmm0,xmm2` (destroys w) where the original copies `movaps xmm1,xmm2; addss xmm1,xmm0`; everything else matches; tried: w + dots, for/break, sum local, do-while, limit < sum, w declared first, WStrLen)
// Copies a menu string into a 9-character table slot; cuts it with "& " when wider than the box.
const unsigned short * __stdcall FeFitText(int row, unsigned short (*table)[9], int narrow, const unsigned short *text)
{
    unsigned short *slot = table[row * 2 + narrow + 15];
    WStrCpy(slot, text);
    float width = HudFontTextWidth(g_font, slot) * 20.0f;
    float limit = g_feTextLimit;
    if (narrow)
        limit = g_feTextLimitNarrow;
    if (width > limit) {
        float dots = HudFontTextWidth(g_font, (const unsigned short *)L"& ") * 20.0f;
        int n = 0;
        while (slot[n])
            n++;
        float w = HudFontTextWidth(g_font, slot) * 20.0f;
        while (n > 0 && dots + w > limit) {
            n--;
            slot[n] = 0;
            w = HudFontTextWidth(g_font, slot) * 20.0f;
        }
        WStrCat(slot, (const unsigned short *)L"& ");
        return slot;
    }
    return text;
}

// FUNCTION: 0x000ed090 ?Func_ED090@C_vt_003AB4A8@@QAE_N_NPBUCVec2@@11PBX0@Z (NONMATCHING g_feTextureId is loaded before the two byte stores (original: after them), so `inc eax`/`push esi` swap; everything else matches; tried: root declared late/first/inlined, dead pad after m_active, if/else vs ternary backSize, CONV_STACK pins)
// Builds the box: a text sprite, and with `panel` a backing panel (the size of the text sprite
// when `panelBox`, else `size`).
bool C_vt_003AB4A8::Func_ED090(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(data);
    CONV_STACK(panelBox);
    CVec2 pad(1.0f, 2.0f);                 // dead: reproduces the original's aligned (ebp) frame
    m_active = true;
    m_0B = false;
    int root = g_feTextureId;
    m_flags = 0;
    if (panel)
        m_flags = 1;
    if (panelBox)
        m_flags |= 2;
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feTexDict.Alloc(m_layer + 1, root);
    m_0c = text;
    text->SetupAnchoredRect(size, pivot, data, anchor, &g_feBackdropColour);
    if (m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feTexDict.Alloc(m_layer, root);
        m_10 = (int)back;
        if (m_flags & 2)
            back->SetupPanelEx(anchor, pivot, &((CFeSpriteDef *)m_0c)->size, 0x1F, 0);
        else
            back->SetupPanelEx(anchor, pivot, size, 0x1F, 0);
    }
    return true;
}
