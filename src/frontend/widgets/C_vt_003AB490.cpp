// Widget C_vt_003AB490 (g_widgetMgr+0xA98), the title text (config/tu_split.csv tu 298,
// 0xC7C60-0xC9870, .CRT$XCU segment 283: headers H1 H2 H3 H5 H4 H6 H7). Only Release so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000c97f0
void C_vt_003AB490::Release()
{
    m_active = false;
    g_feTexDict.Free(m_10, m_layer);
    m_10 = 0;
    if (m_0c) {
        int textLayer = m_layer + 1;
        g_feHeapLayers[textLayer].m_0C = 0;
        FeFreeRootSprite(m_18);
        m_18 = 0;
        g_feTexDict.Free(m_0c, textLayer);
        m_0c = 0;
    }
    if (m_14) {
        g_feTexDict.Free(m_14, m_layer + 2);
        m_14 = 0;
    }
}
