// Front-end widget C_vt_003AB598 (config/tu_split.csv tu 314, 0xD5DD0-0xD6160, .CRT$XCU segment
// 299: headers H1 H2 H3 H5 H4 H6). Not decompiled yet: 0xD5DD0 (set-up, this=EBX), 0xD5F30
// (slides the bars; this=ECX, the phase fraction in XMM4) and 0xD6070 (slot 0, which calls it).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB598.h"
#include "game/raceobj.h"

// FUNCTION: 0x000d60f0
// Slot 1: free the sprites; the bars exist only outside special events.
void C_vt_003AB598::Release()
{
    int layer = m_layer;
    m_active = false;
    g_feTexDict.Free(m_iconA, layer + 1);
    m_iconA = 0;
    g_feTexDict.Free(m_iconB, layer + 1);
    m_iconB = 0;
    if (!(g_race.current && g_race.current == &g_special)) {
        g_feTexDict.Free(m_barA, layer);
        m_barA = 0;
        g_feTexDict.Free(m_barB, layer);
        m_barB = 0;
    }
}
