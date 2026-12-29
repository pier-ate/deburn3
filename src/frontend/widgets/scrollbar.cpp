// The scroll bar beside a list: an arrow at each end and a slider between them.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krThumbWidth = 10.0f;
const float krArrowSize  = 10.0f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "core/conv.h"


// FUNCTION: 0x000e2880
// Opens the scroll bar for `list`, `height` high. The slider is as high as the share of one entry, but at least 10 pixels.
// The order of the parameters must stay.
bool CB3ScrollBarComponent::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list,
                         float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    int layer = m_layer;
    m_list = list;
    m_active = true;
    m_0B = false;
    Size() = CVec2(krThumbWidth, height);
    Origin() = *anchor - *pivot * Size();
    m_pos = -1;
    m_count = list->count;
    m_up = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    m_down = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    m_thumb = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    SetupArrow(0);
    SetupArrow(1);

    float perEntry = 1.0f / m_count;
    float thumb = (m_height - 32.0f) * perEntry;
    m_step = thumb;
    if (thumb < krThumbWidth) {                // 10, here the least height
        thumb = krThumbWidth;                  // the order of the two statements must stay
        m_step -= perEntry * thumb;
    }
    m_thumb->Place(CVec2(m_left, m_list->pos * m_step + m_top + krTilePixels), CVec2(0.0f, 0.0f),
                   CVec2(krThumbWidth, thumb), g_frontEndShared.m_dimmed, Draw2DSprite);
    return true;
}

// FUNCTION: 0x000e2a60
// The arrow at the top (0) or at the bottom (1). It is dim while the list is at that end.
void CB3ScrollBarComponent::SetupArrow(int which)
{
    int icon = 15;
    CVec4 colour;
    colour = g_frontEndShared.colour;
    float y;
    if (which == 1) {
        icon = 16;
        if (m_list->pos == m_list->count - 1)
            colour = g_frontEndShared.m_dimmed;
        y = m_height + m_top - 8.0f;
    } else {
        if (m_list->pos == 0)
            colour = g_frontEndShared.m_dimmed;
        y = m_top + 8.0f;
    }
    CVec2 size(krArrowSize, krArrowSize);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(m_left, y);
    (&m_up)[which]->SetImage(&pos, &pivot, &size, &colour, g_feSharedIconTextures[0],
                             &g_iconRects[icon].uv0, &g_iconRects[icon].uv1, 0);
}


// FUNCTION: 0x000e2b50
// Slot 0: follows the list: another size of the slider when the number of entries has changed, another place and other
// arrow colours when the position has.
void CB3ScrollBarComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        if (m_list->count != m_count) {
            m_count = m_list->count;
            float step = (m_height - 32.0f) / m_count;
            m_step = step;
            if (step < 10.0f) {
                step = 10.0f;
                m_step -= 10.0f / m_count;
            }
            PlaceThumb();
            m_thumb->size = CVec2(m_thumb->size.x, step);
            if (m_pos == m_count - 1)
                m_down->colour = g_frontEndShared.m_dimmed;
            else
                m_down->colour = g_frontEndShared.colour;
        }
        int pos = m_list->pos;
        if (pos != m_pos) {
            m_pos = pos;
            if (pos == 0)
                m_up->colour = g_frontEndShared.m_dimmed;
            else
                m_up->colour = g_frontEndShared.colour;
            if (m_pos == m_count - 1)
                m_down->colour = g_frontEndShared.m_dimmed;
            else
                m_down->colour = g_frontEndShared.colour;
            PlaceThumb();
        }
    }
}

// FUNCTION: 0x000e2ce0
// Slot 1: closes the scroll bar.
void CB3ScrollBarComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    g_frontEndShared.m_spritePool.Free(layer, m_up);
    m_up = 0;
    g_frontEndShared.m_spritePool.Free(layer, m_down);
    m_down = 0;
    g_frontEndShared.m_spritePool.Free(layer, m_thumb);
    m_thumb = 0;
}
