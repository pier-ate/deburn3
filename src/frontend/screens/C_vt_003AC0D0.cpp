// Controller options screen C_vt_003AC0D0 (g_screenMgr+0x22C0) (config/tu_split.csv tu 226,
// 0x83270-0x834FF, .CRT$XCU segment 215: headers H1 H2 H3 H5 H4 H6). 0x833A0 in the row is the
// middle of 0x83270, not a function.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "frontend/widgetmgr.h"

extern float g_fe_572104[];             // 0x00572104 per item type

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_SELECT = 5, MENU_BACK = 6 };

// FUNCTION: 0x00083270  (NONMATCHING esc523 389 -> 321: the pad index is a named char local reused by the toggle's
// `m_b3b[player] ? padIndex : -1` (char result, `or al,0xff; movsx`), the toggle and SetItem flag re-read padSwitch[slot]
// (the game forwards DL: `sete dl` .. `test dl,dl; sete bl`); left: ours hoists the constant 1 into EBX (the game keeps
// padIndex there) and has this in EDI (game ESI, pad in ECX). Earlier: draft. Register allocation differs throughout (the game keeps this in ESI and the pad in ECX, reloads player for the toggle); the 0xEF600 stand-in (scale in XMM5) is unverified)
void C_vt_003AC0D0::Slot0()
{
    char player = 0;
    if (g_feScreenPhase != 5)
        return;

    if (m_mode == 1 && !g_fe_5A3759)
        player = (char)g_game.feLocalPlayer;
    char padIndex = g_game.input.padOfPlayer[player];   // esc523: kept in BL for the toggle (0x8346F)
    CPad *pad = &g_game.input.pads[padIndex];

    if (pad->menu.rep[MENU_UP].pressed && m_cursor != 0) {
        m_cursor--;
        return;
    }
    if (pad->menu.rep[MENU_DOWN].pressed && m_cursor + 1 < m_count) {
        m_cursor++;
        return;
    }
    if (pad->menu.rep[MENU_LEFT].pressed || pad->menu.rep[MENU_RIGHT].pressed) {
        int slot;
        if (m_mode == 1)
            slot = (char)(g_game.input.m_b3b[player] ? padIndex : -1);
        else
            slot = m_cursor;
        g_game.padSwitch[slot] = !g_game.padSwitch[slot];
        unsigned char type = ((unsigned char *)g_widgetMgr.m_w0B9C.m_10)[m_cursor * 0x14 + 0xD];
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(m_cursor, !g_game.padSwitch[slot], g_fe_572104[type]);
        g_sfx.Func_141400();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, 0x4B, 0);
        return;
    }
    if (pad->menu.rep[MENU_SELECT].pressed) {
        m_accepted = true;
        g_feScreenTimer = g_fe_557838;
        g_fe_557A6C = g_game.input.m_b38;
        g_feScreenPhase = 4;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
    } else if (pad->Button12(true)) {
        g_feScreenPhase = 4;
        g_feScreenTimer = g_fe_557838;
        if (m_mode == 0) {
            g_fe_557A6C = g_game.input.m_b38;
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
        } else {
            g_fe_557A68 = 6;
            g_feFlag_55927F = true;
        }
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        m_accepted = true;
        g_menuFlow.Notify(0x4A, 0);
        g_fe_557A68 = 3;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        g_feFlag_55927F = false;
    } else {
        return;
    }
    PlayFeBackSound();
}

// FUNCTION: 0x000834f0
void C_vt_003AC0D0::Slot1()
{
    if (!m_accepted)
        g_feFlag_55927E = false;
}
