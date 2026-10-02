// Widget C_vt_003AB570 (g_widgetMgr+0x5D20) (config/tu_split.csv tu 315, 0xD6160-0xD6600,
// .CRT$XCU segment 300: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000d65b0
void C_vt_003AB570::Release()
{
    m_active = false;
    if (m_0c) {
        g_feTexDict.Free(m_0c, m_layer + 1);
        m_0c = 0;
    }
    if (m_10) {
        g_feTexDict.Free(m_10, m_layer);
        m_10 = 0;
    }
}
