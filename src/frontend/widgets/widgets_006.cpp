// Event / vehicle picker helpers (C_vt_003AB4D0, g_widgetMgr+0x70) and the scroll bar's set-up
// (config/tu_split.csv tu 319, 0xE2780-0xE2B50, .CRT$XCU segment 302: headers H1 H2 H3 H5 H4 H6).
// 0xE2880 is C_vt_003AB5D8::Init, which by the "Init heads its widget's TU" pattern starts the
// scroll bar's TU (src/frontend/widgets/C_vt_003AB5D8.cpp); see wave3-frontend-1.md.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/randomunlock.h"
#include "core/conv.h"

// FUNCTION: 0x000e2780  (NONMATCHING: the game tests the flag before loading m_index and keeps the event id lo/hi in EAX/ECX; here m_index is hoisted and the halves swap)
// The track of the current event (or vehicle) entry.
CgsID C_vt_003AB4D0::CurrentTrack()
{
    if (!m_isVehicle)
        return GetEventTrack(EventFirstId(m_index));
    return GetEventTrack(g_vehicleIds[m_index]);
}

// FUNCTION: 0x000e27e0
CgsID C_vt_003AB4D0::SelectedId()
{
    unsigned long index = m_entries[g_widgetMgr.m_w0070.m_sel].index;
    return m_isVehicle ? g_vehicleIds[index] : EventFirstId(index);
}

// FUNCTION: 0x000e2840
bool C_vt_003AB4D0::IsSelectedLocked()
{
    int index = m_entries[g_widgetMgr.m_w0070.m_sel].index;
    if (index == -1) {
        return false;
    }
    if (!m_isVehicle) {
        if (g_eventUnlocked[index] == 0) {
            return true;
        } else {
            return false;
        }
    }
    if (g_unlocked[index]) {
        return false;
    } else {
        return true;
    }
}

// FUNCTION: 0x000e2880  (NONMATCHING: frame, stores and blocks line up; the SetImage stand-in convention is now right (esc15 check); left: the game passes `list` in EAX, this build loads it from the stack ([ebp+0xc]), probably the R7d caller-context effect)
// Sets the scroll bar up beside a list: two arrow sprites and a thumb sized to one entry (at
// least 10 pixels high).
bool C_vt_003AB5D8::Init(const CFeListPos *list, const CVec2 *pivot, const CVec2 *anchor,
                         float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    int root = g_feTextureId;
    int layer = m_layer;
    m_list = list;
    m_active = true;
    m_0B = false;
    Size() = CVec2(10.0f, height);
    Origin() = *anchor - *pivot * Size();
    m_pos = -1;
    m_count = list->count;
    m_up = (CFeSprite *)g_feTexDict.Alloc(layer, root);
    m_down = (CFeSprite *)g_feTexDict.Alloc(layer, root);
    m_thumb = (CFeSprite *)g_feTexDict.Alloc(layer, root);
    SetupArrow(0);
    SetupArrow(1);

    float perEntry = 1.0f / m_count;
    float thumb = (m_height - 32.0f) * perEntry;
    m_step = thumb;
    if (thumb < 10.0f) {
        m_step -= perEntry * 10.0f;
        thumb = 10.0f;
    }
    m_thumb->Place(CVec2(m_left, m_list->pos * m_step + m_top + 16.0f), CVec2(0.0f, 0.0f),
                   CVec2(10.0f, thumb), g_feColourHighlight, Draw2DSprite);
    return true;
}

// FUNCTION: 0x000e2a60  (NONMATCHING: conventions now right (esc15 check: `which` arrives in ESI, SetImage via fe_setimage.h takes size=ECX/pivot=EDI/uv1=EDX as in the game); left: the arrow's pos/size stores are scheduled differently (y kept in XMM0, the size constant in XMM1))
// An arrow at the top (0) or bottom (1), lit while the list is at that end.
void C_vt_003AB5D8::SetupArrow(int which)
{
    CVec4 colour;
    colour = g_feFade.colour;
    int icon = 15;
    float y;
    if (which == 1) {
        icon = 16;
        if (m_list->pos == m_list->count - 1)
            colour = g_feColourHighlight;
        y = m_height + m_top - 8.0f;
    } else {
        if (m_list->pos == 0)
            colour = g_feColourHighlight;
        y = m_top + 8.0f;
    }
    CVec2 pos(m_left, y);
    CVec2 size(10.0f, 10.0f);
    CVec2 pivot(0.0f, 0.5f);
    (&m_up)[which]->SetImage(&pos, &pivot, &size, &colour, g_feArrowTexture,
                             &g_feIconUVs[icon].uv0, &g_feIconUVs[icon].uv1, 0);
}
