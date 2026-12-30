// The name of the chosen entry of a list, large at the top of the screen (g_widgetMgr+0xCE8).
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
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krEntryTop      = 120.0f;
const float krEntryTextSize = 40.0f;
const float krShadowLeft    = -3.0f;
const float krShadowRight   = 3.0f;

const float krTextX = krMenuTotalWidth * 0.5f;                          // 0x005709D4 320

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants300(float r) { return r * krEntryTop + r * krShadowLeft + r * krShadowRight; }


// FUNCTION: 0x000cb380
// Slot 0: shows the name of the chosen entry, centred at (320, 120), whenever the choice has changed.
void CB3ItemNameComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        int pos = m_list->pos;
        if (pos != m_shown) {
            CFeSpriteDef *spr = m_sprite;
            m_shown = pos;
            CVec2 pivot(0.5f, 0.5f);
            CVec2 anchor(krTextX, k120);
            spr->SetupFontText(krEntryTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_caption, m_entries[pos].text, g_2dTextDraw[1]);
            CFeTextScale scale = { 2.0f / spr->size.x, 2.0f / spr->size.y };
            spr->textScale = scale;
        }
    }
}

// FUNCTION: 0x000cb450
void CB3ItemNameComponent::Release()
{
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer, m_sprite);
}
