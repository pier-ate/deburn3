// Widget C_vt_003AB510 (g_widgetMgr+0x4AD0) (config/tu_split.csv tu 329, 0xEE710-0xEEFD0,
// .CRT$XCU segment 310: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000eeea0
void C_vt_003AB510::Release()
{
    m_active = false;
    if (m_14) {
        g_feTexDict.Free(m_14, m_layer);
        m_14 = 0;
    }
    if (m_18) {
        g_feTexDict.Free(m_18, m_layer);
        m_18 = 0;
    }
    g_feTexDict.Free(m_1c, m_layer + 1);
    g_feTexDict.Free(m_20, m_layer);
    g_feTexDict.Free(m_24, m_layer);
    g_feTexDict.Free(m_28, m_layer);
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    FeFreeRootSprite(m_root1);
    m_root1 = 0;
    FeFreeRootSprite(m_root0);
    m_root0 = 0;
}
