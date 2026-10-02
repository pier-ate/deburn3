// Front-end widget C_vt_003AB4C0 (config/tu_split.csv tu 299, 0xC9870-0xCAE70, .CRT$XCU segment
// 284: headers H1 H2 H3 H5 H4 H6). 13 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000cad90
// Slot 1: free the sprites and the root node.
void C_vt_003AB4C0::Release()
{
    m_active = false;
    if (m_sprites[0]) {
        g_feTexDict.Free(m_sprites[0], m_layer);
        m_sprites[0] = 0;
    }
    if (m_sprites[1]) {
        g_feTexDict.Free(m_sprites[1], m_layer);
        m_sprites[1] = 0;
    }
    if (m_sprites[3]) {
        g_feTexDict.Free(m_sprites[3], m_layer);
        m_sprites[3] = 0;
    }
    if (m_sprites[2]) {
        g_feTexDict.Free(m_sprites[2], m_layer);
        m_sprites[2] = 0;
    }
    g_feHeapLayers[m_layer].m_0C = 0;
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
}
