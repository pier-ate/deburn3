// Front-end widget C_vt_003AB560 (config/tu_split.csv tu 286, 0xBAB00-0xBC4F0, .CRT$XCU segment
// 271: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB560.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000bbb10
// Slot 1: free the sprites (three layers) and the root node.
void C_vt_003AB560::Release()
{
    m_active = false;
    if (m_E70)
        g_feTexDict.Free(m_E70, m_layer);
    if (m_E7C)
        g_feTexDict.Free(m_E7C, m_layer + 1);
    if (m_E6C)
        g_feTexDict.Free(m_E6C, m_layer + 2);
    m_E6C = 0;
    m_E7C = 0;
    m_E70 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}
