// Front-end widget C_vt_003AB540 (config/tu_split.csv tu 291, 0xC1630-0xC2360, .CRT$XCU segment
// 276: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far; 0xC1630 (a 6-way style
// switch, this=EDI, style=EAX), 0xC1970, 0xC1BD0 (set-up), 0xC1ED0 and 0xC21F0 are not.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB540.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000c1e60
// Slot 1: free the two sprites and the clip node.
void C_vt_003AB540::Release()
{
    m_active = false;
    g_feTexDict.Free(m_860, m_layer + 1);
    g_feTexDict.Free(m_864, m_layer);
    g_feHeapLayers[m_layer + 1].m_0C = 0;
    m_860 = 0;
    m_864 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}
