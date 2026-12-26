// Scroll-bar widget C_vt_003AB5D8 (config/tu_split.csv tu 320, 0xE2880-0xE2D30; no .CRT$XCU
// segment). Init (0xE2880) heads the TU, as the widgets' Inits do (0xE2D30, 0xEF060); it and
// SetupArrow (0xE2A60) were in widgets_006.cpp until consolidation4.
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
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "core/conv.h"


// FUNCTION: 0x000e2880
// (esc224: declared (anchor, pivot, list, height), the register params after the stack one with the EAX one
// last, gives the game's entry (57 -> 12); the clamp then steps back by perEntry * the clamped thumb, which
// re-reads m_step as the game does: MATCH. Earlier: esc49's (pivot, list, ...) gave list=ECX, pivot on the
// stack; sv80_09's (list, pivot, anchor, height) 52.)
// Sets the scroll bar up beside a list: two arrow sprites and a thumb sized to one entry (at
// least 10 pixels high).
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list,
                         float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    int root = g_feFade.m_texDict.m_textureId;
    int layer = m_layer;
    m_list = list;
    m_active = true;
    m_0B = false;
    Size() = CVec2(krThumbWidth, height);
    Origin() = *anchor - *pivot * Size();
    m_pos = -1;
    m_count = list->count;
    m_up = (CFeSprite *)g_feFade.m_texDict.Alloc(root, layer);
    m_down = (CFeSprite *)g_feFade.m_texDict.Alloc(root, layer);
    m_thumb = (CFeSprite *)g_feFade.m_texDict.Alloc(root, layer);
    SetupArrow(0);
    SetupArrow(1);

    float perEntry = 1.0f / m_count;
    float thumb = (m_height - 32.0f) * perEntry;
    m_step = thumb;
    if (thumb < krThumbWidth) {
        thumb = krThumbWidth;                  // clamp first, then step back by perEntry * the clamped size
        m_step -= perEntry * thumb;
    }
    m_thumb->Place(CVec2(m_left, m_list->pos * m_step + m_top + 16.0f), CVec2(0.0f, 0.0f),
                   CVec2(krThumbWidth, thumb), g_feFade.m_highlight, Draw2DSprite);
    return true;
}

// FUNCTION: 0x000e2a60
// An arrow at the top (0) or bottom (1), lit while the list is at that end.
void C_vt_003AB5D8::SetupArrow(int which)
{
    int icon = 15;
    CVec4 colour;
    colour = g_feFade.colour;
    float y;
    if (which == 1) {
        icon = 16;
        if (m_list->pos == m_list->count - 1)
            colour = g_feFade.m_highlight;
        y = m_height + m_top - 8.0f;
    } else {
        if (m_list->pos == 0)
            colour = g_feFade.m_highlight;
        y = m_top + 8.0f;
    }
    CVec2 size(krArrowSize, krArrowSize);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(m_left, y);
    (&m_up)[which]->SetImage(&pos, &pivot, &size, &colour, g_feArrowTexture[0],
                             &g_iconRects[icon].uv0, &g_iconRects[icon].uv1, 0);
}


// FUNCTION: 0x000e2b50
void C_vt_003AB5D8::Slot0(int arg)
{
    if (g_feFade.m_phase == 5) {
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
                m_down->colour = g_feFade.m_highlight;
            else
                m_down->colour = g_feFade.colour;
        }
        int pos = m_list->pos;
        if (pos != m_pos) {
            m_pos = pos;
            if (pos == 0)
                m_up->colour = g_feFade.m_highlight;
            else
                m_up->colour = g_feFade.colour;
            if (m_pos == m_count - 1)
                m_down->colour = g_feFade.m_highlight;
            else
                m_down->colour = g_feFade.colour;
            PlaceThumb();
        }
    }
}

// FUNCTION: 0x000e2ce0
// Frees the three sprites (called directly from many screens' exit code, this in ECX).
void C_vt_003AB5D8::Release()
{
    int layer = m_layer;
    m_active = false;
    g_feFade.m_texDict.Free(layer, m_up);
    m_up = 0;
    g_feFade.m_texDict.Free(layer, m_down);
    m_down = 0;
    g_feFade.m_texDict.Free(layer, m_thumb);
    m_thumb = 0;
}
