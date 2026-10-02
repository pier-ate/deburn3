// Widget C_vt_003AB4A0 (g_widgetMgr+0xA7C) (config/tu_split.csv tu 312, 0xD3AF0-0xD3F30,
// .CRT$XCU segment 297: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000d3e40
void C_vt_003AB4A0::Release()
{
    int layer = m_layer;
    int textLayer = layer + 1;
    m_active = false;
    g_feTexDict.Free(m_0c, layer);
    m_0c = 0;
    g_feTexDict.Free(m_14, textLayer);
    m_14 = 0;
    if (m_10) {
        g_feTexDict.Free(m_10, textLayer);
        m_10 = 0;
    }
    FeFreeRootSprite(m_18);
    m_18 = 0;
}
