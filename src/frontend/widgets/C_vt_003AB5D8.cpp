// Scroll-bar widget C_vt_003AB5D8 (config/tu_split.csv tu 320, 0xE2B50-0xE2D28; no .CRT$XCU
// segment). 0xE2D30 in the same row is C_vt_003AB588's Init (the head of that class's TU).
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"

// FUNCTION: 0x000e2b50  (NONMATCHING: the game converts count to float again for 10/count; the harness reuses the first conversion, which renumbers XMM registers. Frame, stores and blocks match)
void C_vt_003AB5D8::Slot0(int arg)
{
    if (g_feScreenPhase == 5) {
        int count = m_list->count;
        if (count != m_count) {
            float step = (m_height - 32.0f) / count;
            m_count = count;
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
    g_feTexDict.Free(m_up, layer);
    m_up = 0;
    g_feTexDict.Free(m_down, layer);
    m_down = 0;
    g_feTexDict.Free(m_thumb, layer);
    m_thumb = 0;
}
