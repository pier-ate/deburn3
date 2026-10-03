// Front-end widget C_vt_003AB588 (config/tu_split.csv tu 321, 0xE2D30-0xE3AF0, .CRT$XCU segment 303:
// headers H1 H2 H3 H5 H4 H6). A list of menu entries (up to m_count rows); Init heads the TU
// (called with this=EAX from 0x60779 on g_widgetMgr+0xC8C).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"

// FUNCTION: 0x000e2d30 ?Init@C_vt_003AB588@@QAEXXZ
void C_vt_003AB588::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_feNextLayer;
    g_feNextLayer += 2;
    m_next = g_feWidgets;
    g_feWidgets = this;
    int i = 0;
    if (Raw<char>(0x58) > 0) {
        int *row = &Raw<int>(0x14);             // per-row sprite slots
        do {
            *row = 0;
            i++;
            row++;
        } while (i < Raw<char>(0x58));          // m_count
    }
}
