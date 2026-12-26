// Widget C_vt_003AB4F8 (g_widgetMgr+0xCE8): a caption showing the selected list entry
// (config/tu_split.csv tu 301, 0xCB380-0xCB468, .CRT$XCU segment 286: headers H1 H2 H3 H5 H4 H6,
// then this file's s_captionX).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

static float s_captionX = kScreenWidth * 0.5f;          // 0x005709D4


// FUNCTION: 0x000cb380
// When the list moves, lays the selected entry's text out again, centred at (320, 120).
void C_vt_003AB4F8::Slot0(int arg)
{
    if (g_feFade.m_phase == 5) {
        int pos = m_list->pos;
        if (pos != m_shown) {
            CFeSpriteDef *spr = m_sprite;
            m_shown = pos;
            CVec2 pivot(0.5f, 0.5f);
            CVec2 anchor(s_captionX, g_k3A1A00);
            spr->SetupFontText(40.0f, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, m_entries[pos].text, g_2dTextDraw[1]);
            CFeTextScale scale = { 2.0f / spr->size.x, 2.0f / spr->size.y };
            spr->textScale = scale;
        }
    }
}

// FUNCTION: 0x000cb450
void C_vt_003AB4F8::Release()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer, m_sprite);
}
