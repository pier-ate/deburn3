// Front-end widget C_vt_003AB580 (config/tu_split.csv tu 306, .CRT$XCU segment 291: headers
// H1 H2 H3 H5 H4 H6). Split correction: the TU starts at 0xCD350 (the set-up, this=ESI, called
// from 0x7A1A9); 0xCD2A0 is C_vt_003AB5A0's prompt poll (this = g_widgetMgr+0xE70) and belongs
// to C_vt_003AB5A0.cpp. 0xCD350 and 0xCD5E0 (the layout it calls) are not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB580.h"

// FUNCTION: 0x000cd560 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: the game hoists only layer*16 out of the loop and adds the block-list offset in the loop (`lea edx,[edi+ecx+4]`); here LTCG hoists layer*16+4 (the same difference as 0xEEFD0). The rest matches.
// Slot 1: free the six sprites (FeFree inlined).
void C_vt_003AB580::Release()
{
    int layer = m_layer;
    m_active = false;
    for (int i = 0; i < 6; i++) {
        g_feTexDict.Free(m_sprites[i], layer);
        m_sprites[i] = 0;
    }
}
