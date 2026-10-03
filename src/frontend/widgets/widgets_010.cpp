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

// FUNCTION: 0x000ed960 ?Slot0@C_vt_003AB590@@ (NONMATCHING the second index sum is loaded as edi=[+0x1c], edx=[+0x18] and the first result's x-2.0 is computed before the sprite/index loads; ours loads [+0x18] into edi; tried: shared/separate out temps, pivot reusing the first out buffer (fixes the frame), operand order, locals for index/sprite)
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

// FUNCTION: 0x000eda80 ?Func_EDA80@C_vt_003AB550@@ (NONMATCHING the original has a dead push ecx/pop ecx alignment pad (offsets +4); the xmm6 load of `unused` now matches (esc3: 0xEDAF0 takes it in XMM6, declared before a9/a10); tried: float param on stand-in callee, two CVec4-aligned driver callers, a CVec2 local in the 0xEDAF0 stand-in)
// Builds a text (0xEDAF0) and a panel sprite behind it.
bool C_vt_003AB550::Func_EDA80(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                               const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int text,
                               float height, bool mode, float unused, int a9, int a10)
{
    int root = g_feTextureId;
    bool ok = Func_EDAF0(mode, text, textPos, textPivot, height, unused, a9, a10);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(m_layer, root);
    Raw<CFeSpriteSetup *>(0x34) = panel;
    panel->SetupPanelEx(anchor, pivot, size, flags | 0x18, 0);
    return ok;
}
