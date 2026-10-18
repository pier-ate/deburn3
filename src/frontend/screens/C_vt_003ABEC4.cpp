// Front-end screen C_vt_003ABEC4 (g_screenMgr+0xF98): a simple pick list (config/tu_split.csv
// tu 211, 0x7BC60-0x7BDCA, .CRT$XCU segment 201: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"

enum { MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };

// FUNCTION: 0x0007bc60
// While idle: accept picks the highlighted entry (unless locked), back leaves, up/down move.
void C_vt_003ABEC4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (pad->menu.rep[MENU_ACCEPT].pressed && !m_items[m_list.pos].locked) {
        m_result = m_list.pos;
        g_fe_557A6C = g_game.input.m_b38;
        g_fe_557A68 = 0;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
    } else if (pad->menu.rep[MENU_UP].pressed && m_list.pos != 0) {
        m_list.pos--;
    } else if (pad->menu.rep[MENU_DOWN].pressed)
        m_list.Next();
}
