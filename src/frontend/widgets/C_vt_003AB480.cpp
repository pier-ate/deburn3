// Front-end widget C_vt_003AB480 (config/tu_split.csv tu 296, .CRT$XCU segment 281: headers H1
// H2 H3 H5 H4 H6). Split correction: the TU starts at 0xC4620 (Init, which the split puts at the
// end of C_vt_003AB4B0.cpp). Not decompiled yet: 0xC4690, 0xC4AC0, 0xC5670 (Release), 0xC5A20,
// 0xC5AC0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB480.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase

// FUNCTION: 0x000c4620 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: register allocation; the game zeroes with EDX (and EDI for the pair, through a copy of the item pointer in EBX), reads the layer counter before saving registers and keeps g_feWidgets' old value in EAX. Body, loop shape and stores match.
// Called by the widget manager's set-up (0x60A6B). Takes three heap layers.
void C_vt_003AB480::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_feNextLayer;
    g_feNextLayer += 3;
    m_next = g_feWidgets;
    g_feWidgets = this;
    CFeItem480 *item = m_items;
    for (int n = 3; n != 0; n--, item++) {
        item->sprite = 0;
        item->m_0C = 0;
        CFePair480 zero = { 0, 0 };
        item->pair = zero;
        item->m_10 = 0;
    }
    m_48[0] = 0;
    m_48[1] = 0;
    m_48[2] = 0;
    m_48[3] = 0;
    m_48[4] = 0;
    m_48[5] = 0;
    m_60 = 0;
}

// FUNCTION: 0x000c5610
// Slot 0: fade the frame with the screen while it opens or closes.
void C_vt_003AB480::Slot0(int arg)
{
    if (g_feScreenPhase >= 2 && g_feScreenPhase <= 4) {
        CVec4 colour = m_60->colour;
        colour.w = g_fe_557A60;
        m_60->colour = colour;
    }
}
