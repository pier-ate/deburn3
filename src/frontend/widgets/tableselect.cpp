// The frame around the chosen entry of a table (g_widgetMgr+0x4A10). +0x0C points to the number of the chosen entry, +0x10 to
// the table, +0x14 to the frame; +0x18 is the entry the frame is on, +0x1C the line of the table where the entries begin.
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
#include "frontend/barsprites.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include "frontend/online/terms.h"
#include <float.h>
#include "render/graphicsmgr.h"

const float krWidgetPair = 2.0f;                                        // no reader is known

// Never called: it only keeps the constant in the file, as the game's file has it.
inline float UnplacedConstants321(float r) { return r * krWidgetPair; }

// FUNCTION: 0x000ed960 ?UpdateFrame@CB3TableSelectComponent@@
// Slot 0: once the screen is open, puts the frame on the chosen entry whenever that has changed. FeGridLinePos (0x1C3380) and
// FeGridLineSize (0x1C34A0) give the place and the size of a line; the frame is 2 pixels wider at each side.
void CB3TableSelectComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        unsigned index = m_list->pos;
        if (m_shown != (int)index) {
            int root = g_frontEndShared.m_spritePool.m_rootNode;
            m_shown = index;
            // The second sum must read the members through a pointer: otherwise its order is another.
            CB3TableSelectComponent *v = this;
            CVec2 pivot, tmp2;
            CVec2 pos = *FeGridLinePos(m_table, &pivot, m_firstLine + index);
            pos.x -= 2.0f;
            CVec2 size = *FeGridLineSize(m_table, &tmp2, m_firstLine + v->m_shown);
            size.x += 4.0f;
            if (!m_bar)
                m_bar = g_frontEndShared.m_spritePool.Alloc(root, m_layer);
            pivot.x = 0.0f;
            pivot.y = 0.0f;
            m_bar->SetupText(&pos, &pivot, &size, FEBOX_FLAT_EDGES, 0.0f);
        }
    }
}

// FUNCTION: 0x000eda50
void CB3TableSelectComponent::Release()
{
    CFeSpriteDef *bar = m_bar;
    m_active = false;
    if (bar) {
        g_frontEndShared.m_spritePool.Free(m_layer, bar);
        m_bar = 0;
    }
}
