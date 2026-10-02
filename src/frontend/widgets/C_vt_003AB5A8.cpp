// Front-end widget C_vt_003AB5A8 (config/tu_split.csv tu 307, 0xCD780-0xD0150, .CRT$XCU segment
// 292: headers H1 H2 H3 H5 H4 H6 H7). 28 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/femisc.h"

// FUNCTION: 0x000cdd80
// Slot 1: free the two sprites and flag the music player (0x411C18).
void C_vt_003AB5A8::Release()
{
    m_active = false;
    if (m_48)
        g_feTexDict.Free(m_48, m_layer);
    if (m_4C)
        g_feTexDict.Free(m_4C, m_layer + 1);
    m_48 = 0;
    m_4C = 0;
    g_fe_411C18 = true;
}
