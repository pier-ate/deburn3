// Widget C_vt_003AB4F8 (g_widgetMgr+0xCE8): a caption showing the selected list entry
// (config/tu_split.csv tu 301, 0xCB380-0xCB468, .CRT$XCU segment 286: headers H1 H2 H3 H5 H4 H6,
// then this file's s_captionX).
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
#include "core/consts/oldnames.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 300 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krEntryTop      = 120.0f;
const float krEntryTextSize = 40.0f;
const float krShadowLeft    = -3.0f;
const float krShadowRight   = 3.0f;

const float krTextX = krMenuTotalWidth * 0.5f;                          // 0x005709D4 320

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants300(float r) { return r * krEntryTop + r * krShadowLeft + r * krShadowRight; }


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
            CVec2 anchor(krTextX, g_k3A1A00);
            spr->SetupFontText(krEntryTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, m_entries[pos].text, g_2dTextDraw[1]);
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
