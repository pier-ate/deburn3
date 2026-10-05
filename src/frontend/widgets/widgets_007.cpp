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
#include "core/conv.h"
#include "frontend/fetextpos.h"

extern CVec4 g_feBackdropColour;        // 0x00557980

extern int g_feArrowsEnabled;           // 0x004A1D70 (widgets_009)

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

// FUNCTION: 0x000eca20 ?Func_ECA20@C_vt_003AB4A8@@QAE_NPBX000@Z (NONMATCHING g_feTextureId loaded before the byte stores (as 0xED090) and the anchor pointer is reloaded from its stack slot instead of kept in EDI after SetupAnchoredRect; frame size, stack slots, call args and return match; tried: separate vs scoped locals, head.x before the CharPos call, back = *size, bool return)
// Builds the text box: a text sprite plus two panels (a backdrop below the first character row
// and a one-row strip), sized from the laid-out text.
bool C_vt_003AB4A8::Func_ECA20(const void *a, const void *b, const void *c, const void *d)
{
    const CVec2 *anchor = (const CVec2 *)a;
    const CVec2 *pivot = (const CVec2 *)b;
    const CVec2 *size = (const CVec2 *)c;
    m_active = true;
    m_0B = false;
    int root = g_feTextureId;
    m_flags = 5;
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feTexDict.Alloc(m_layer + 1, root);
    m_0c = text;
    text->SetupAnchoredRect(size, pivot, d, anchor, &g_feBackdropColour);
    {
        CVec2 head;
        head.x = anchor->x;
        CVec2 pos;
        FeTextCharPos(text, &pos, 1);
        head.y = pos.y;
        CVec2 back = *size;
        back.y = back.y - (pos.y - anchor->y);
        CVec2 zero(0.0f, 0.0f);
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(m_layer, root);
        m_10 = (int)panel;
        panel->SetupPanelEx(&head, &zero, &back, 0x1E, 0);
    }
    {
        CVec2 row = *size;
        CVec2 cs;
        row.y = FeTextCharSize((CFeSpriteDef *)m_0c, &cs, 0)->y;
        CFeSpriteSetup *strip = (CFeSpriteSetup *)g_feTexDict.Alloc(m_layer, root);
        Raw<CFeSpriteSetup *>(0x14) = strip;
        CVec2 zero(0.0f, 0.0f);
        strip->SetupPanelEx(anchor, &zero, &row, 0x1D, 0);
    }
    return true;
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

// FUNCTION: 0x000ed140 ?Func_ED140@C_vt_003AB4A8@@ (NONMATCHING only the second loop's start index differs: the game does not cl; movzx edi,cl; shr edi,4; and edi,1 with the row count already loaded in ECX, ours folds to shr ecx,4; and ecx,1 and compares against memory; tried: unsigned char flags, byte inv local, (flags&0x10)==0, ?: form)
// Frees the box's sprites (this is also the widget's Release, vtable slot 1): the text sprite and
// the panel, then the optional extra sprites picked by the m_flags bits (4: one more, 8: a row
// of sprites), then the two arrow sprites while the arrows are enabled.
void C_vt_003AB4A8::Func_ED140()
{
    m_active = false;
    g_feTexDict.Free(m_0c, m_layer + 1);
    m_0c = 0;
    if (m_10)
        g_feTexDict.Free((void *)m_10, m_layer);
    m_10 = 0;
    if (m_flags & 4) {
        if (Raw<void *>(0x14))
            g_feTexDict.Free(Raw<void *>(0x14), m_layer);
        Raw<void *>(0x14) = 0;
    }
    unsigned flags = m_flags;
    if (flags & 8) {
        if (Raw<void *>(0x1C)) {
            g_feTexDict.Free(Raw<void *>(0x1C), m_layer);
            for (int i = 0; i < ((int *)m_20)[2] - 1; i++) {
                if (m_18[i])
                    g_feTexDict.Free(m_18[i], m_layer);
                m_18[i] = 0;
            }
        } else {
            unsigned char inv = ~flags;
            for (int i = (inv >> 4) & 1; i < ((int *)m_20)[2]; i++) {
                if (m_18[i])
                    g_feTexDict.Free(m_18[i], m_layer);
                m_18[i] = 0;
            }
        }
    }
    if (g_feArrowsEnabled) {
        if (m_arrow0) {
            g_feTexDict.Free(m_arrow0, m_layer + 1);
            m_arrow0 = 0;
        }
        if (m_arrow1) {
            g_feTexDict.Free(m_arrow1, m_layer + 1);
            m_arrow1 = 0;
        }
        g_feArrowsEnabled = 0;
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_feTextLimit;                                     // 0x00571bc8
float g_feTextLimitNarrow;                               // 0x00571b6c
// ==== end datadefs ====
