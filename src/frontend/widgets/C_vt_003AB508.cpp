// Widget C_vt_003AB508 (g_widgetMgr+0x5A80) (config/tu_split.csv tu 287, 0xBC4F0-0xBCA70,
// .CRT$XCU segment 272: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000bc9c0
void C_vt_003AB508::Release()
{
    m_active = false;
    if (m_30)
        g_feTexDict.Free(m_30, m_layer);
    if (m_items[0])
        g_feTexDict.Free(m_items[0], m_layer + 1);
    if (m_items[1])
        g_feTexDict.Free(m_items[1], m_layer + 1);
    if (m_items[2])
        g_feTexDict.Free(m_items[2], m_layer + 1);
    if (m_items[3])
        g_feTexDict.Free(m_items[3], m_layer + 1);
    if (m_items[4])
        g_feTexDict.Free(m_items[4], m_layer + 1);
    m_30 = 0;
    m_items[0] = 0;
    m_items[1] = 0;
    m_items[2] = 0;
    m_items[3] = 0;
    m_items[4] = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}
