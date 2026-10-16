// Scroll-bar widget C_vt_003AB5D8 (config/tu_split.csv tu 320, 0xE2880-0xE2D30; no .CRT$XCU
// segment). Init (0xE2880) heads the TU, as the widgets' Inits do (0xE2D30, 0xEF060); it and
// SetupArrow (0xE2A60) were in widgets_006.cpp until consolidation4.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "core/conv.h"


// FUNCTION: 0x000e2880  (NONMATCHING: frame, stores and blocks line up; the SetImage stand-in convention is now right (esc15 check); left: the game passes list=EAX, pivot=ECX, anchor at [ebp+0xc]; esc49 (declared (pivot, list, ...) to match the game's call set-up order) gives list=ECX, pivot [ebp+0xc], anchor [ebp+0x10]; tried: `__asm mov edx, this` instead of CONV_STACK_THIS (no change), a second driver call site with different args (no change); sv80_09: declaration (list, pivot, anchor, height) with no pins = 52 (pivot=ECX ok, but this=EDX and list on the stack: only 2 int regs are given and `this` wins over list), +CONV_STACK(anchor) 52, +CONV_STACK_THIS 56 (any dead asm costs EAX, one reg left), m_list store first 56, no CVec2 in InitCaller no change; reorder not kept (callers in ~6 other TUs use the old order); suspect: something in the original body makes `this` lose its register (not found); best score 52 with the reorder, 57 as left)
// Sets the scroll bar up beside a list: two arrow sprites and a thumb sized to one entry (at
// least 10 pixels high).
bool C_vt_003AB5D8::Init(const CVec2 *pivot, const CFeListPos *list, const CVec2 *anchor,
                         float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    int root = g_feTexDict.m_textureId;
    int layer = m_layer;
    m_list = list;
    m_active = true;
    m_0B = false;
    Size() = CVec2(10.0f, height);
    Origin() = *anchor - *pivot * Size();
    m_pos = -1;
    m_count = list->count;
    m_up = (CFeSprite *)g_feTexDict.Alloc(root, layer);
    m_down = (CFeSprite *)g_feTexDict.Alloc(root, layer);
    m_thumb = (CFeSprite *)g_feTexDict.Alloc(root, layer);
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
            colour = g_feColourHighlight;
        y = m_height + m_top - 8.0f;
    } else {
        if (m_list->pos == 0)
            colour = g_feColourHighlight;
        y = m_top + 8.0f;
    }
    CVec2 size(10.0f, 10.0f);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(m_left, y);
    (&m_up)[which]->SetImage(&pos, &pivot, &size, &colour, g_feArrowTexture,
                             &g_feIconUVs[icon].uv0, &g_feIconUVs[icon].uv1, 0);
}


// FUNCTION: 0x000e2b50
void C_vt_003AB5D8::Slot0(int arg)
{
    if (g_feScreenPhase == 5) {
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
                m_down->colour = g_feColourHighlight;
            else
                m_down->colour = g_feFade.colour;
        }
        int pos = m_list->pos;
        if (pos != m_pos) {
            m_pos = pos;
            if (pos == 0)
                m_up->colour = g_feColourHighlight;
            else
                m_up->colour = g_feFade.colour;
            if (m_pos == m_count - 1)
                m_down->colour = g_feColourHighlight;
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
    g_feTexDict.Free(layer, m_up);
    m_up = 0;
    g_feTexDict.Free(layer, m_down);
    m_down = 0;
    g_feTexDict.Free(layer, m_thumb);
    m_thumb = 0;
}
