// Widget C_vt_003AB5C0 (g_widgetMgr+0xF08) (config/tu_split.csv tu 303, 0xCB5F0-0xCBDE0,
// .CRT$XCU segment 288: headers H1 H2 H3 H5 H4 H6). The two CFeListPos helpers at the end
// (0xCBDA0, 0xCBDC0) are defined here; of the widget itself only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000cb9d0
void C_vt_003AB5C0::Release()
{
    int layer = m_layer;
    int textLayer = layer + 1;
    if (m_0c) {
        g_feTexDict.Free(m_0c, textLayer);
        m_0c = 0;
    }
    if (m_10) {
        g_feTexDict.Free(m_10, textLayer);
        m_10 = 0;
    }
    if (m_14) {
        g_feTexDict.Free(m_14, textLayer);
        m_14 = 0;
    }
    if (m_18) {
        g_feTexDict.Free(m_18, layer);
        m_18 = 0;
    }
    if (m_1c) {
        g_feTexDict.Free(m_1c, layer);
        m_1c = 0;
    }
    if (m_20) {
        g_feTexDict.Free(m_20, layer);
        m_20 = 0;
    }
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
    m_active = false;
}

// FUNCTION: 0x000cbda0
bool CFeListPos::Prev()
{
    if (pos == 0)
        return false;
    pos--;
    return true;
}

// FUNCTION: 0x000cbdc0
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
