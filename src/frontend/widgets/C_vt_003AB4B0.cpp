// Front-end widget C_vt_003AB4B0 (config/tu_split.csv tu 295, .CRT$XCU segment 280: headers H1
// H2 H3 H5 H4 H6). Split correction: the TU ends at 0xC4620; 0xC4620 is C_vt_003AB480::Init
// (called from the widget manager at 0x60A6B; it writes fields up to +0x60) and heads
// C_vt_003AB480.cpp. Not decompiled yet: 0xC4170 (set-up) and 0xC4450 (Animate).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB4B0.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase

// FUNCTION: 0x000c43c0
// Slot 0: animate while the screen opens (2) or is idle (5); fade with the screen otherwise.
void C_vt_003AB4B0::Slot0(int arg)
{
    switch (g_feScreenPhase) {
    case 2:
    case 5:
        Animate(arg);
        break;
    case 3:
    case 4: {
        CVec4 colour = g_feWhite;
        colour.w = g_fe_557A60;
        m_root->colour = colour;
        break;
    }
    }
}

// FUNCTION: 0x000c45d0
// Slot 1: free the sprites and the root node.
void C_vt_003AB4B0::Release()
{
    int layer = m_layer;
    m_active = false;
    if (m_spriteA) {
        g_feTexDict.Free(m_spriteA, layer);
        m_spriteA = 0;
    }
    FeFreeRootSprite(m_root);
    m_root = 0;
    if (m_spriteB) {
        g_feTexDict.Free(m_spriteB, layer);
        m_spriteB = 0;
    }
}
