// Front-end widget C_vt_003AB5B0 (config/tu_split.csv tu 302, 0xCB470-0xCB5F0, .CRT$XCU segment
// 287: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB5B0.h"

// FUNCTION: 0x000cb560
// Slot 1: free the icon sprites.
void C_vt_003AB5B0::Release()
{
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        if (m_sprites[i]) {
            g_feTexDict.Free(m_sprites[i], m_layer);
            m_sprites[i] = 0;
        }
    }
}
