// Front-end screen C_vt_003ABE2C (g_screenMgr+0x30D0): the per-frame update (config/tu_split.csv
// tu 205, 0x7A1C0-0x7A43F, .CRT$XCU segment 196: headers H1 H2 H3 H5 H4 H6). A menu of up to ten
// items like C_vt_003ABE1C (activation 0x7A030 in screens_012).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

enum { PAD_BUTTON_MENU20 = 20 };        // menu repeat slot 20: pad+0x100

// FUNCTION: 0x0007a1c0
// Re-enables the items that depend on the number of pads when a pad is plugged in or out, then
// handles the menu input while idle. b3x: slot 0 of the game's vtable 0x3ABE2C (it was named Slot1); slot 1 is the empty 0x20CD0.
void C_vt_003ABE2C::Slot0()
{
    char active = 0;
    CPad *pad = g_game.input.pads;
    {
        short n = 4;
        while (n != 0) {
            if (pad->device->port != -1)
                active++;
            n--, pad++;
        }
    }
    bool single = active <= 1;
    if (single != m_singlePad) {
        m_singlePad = single;
        for (int i = 0; i < m_count; i++) {
            if (m_multiOnly[i]) {
                char enabled;
                if (!m_singlePad && !m_alwaysEnabled[i])
                    enabled = 0;
                else
                    enabled = 1;
                g_widgetMgr.m_w0AC4.Items()[i].enabled = enabled;
                g_widgetMgr.m_w0AC4.RefreshItem(i, g_widgetMgr.m_w0AC4.Selected() == i, g_widgetMgr.m_w0AC4.Width());
            }
        }
    }
    if (g_feFade.m_phase == 5) {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            if (pads[i]) {
                if (pads[i]->menu.rep[PAD_BUTTON_MENU20].pressed) {
                    g_feFade.m_result = 0x3E;
                    g_feFade.m_startFlag = false;
                    g_feFade.m_timer = g_fe_557838;
                    g_feFade.m_phase = 3;
                    PlayFeStartSound();
                    return;
                }
            }
        }
        if (g_game.input.MenuAccept(0)) {
            int pos = m_list.pos;
            if (!m_items[pos].enabled) {
                if (!m_items[pos].enabled && (!m_singlePad || !m_multiOnly[pos])) {
                    m_cursor = pos;
                    g_feFade.m_pad = g_game.input.m_b38;
                    g_feFade.m_result = 0;
                    g_feFade.m_startFlag = false;
                    g_feFade.m_timer = g_fe_557838;
                    g_feFade.m_phase = 3;
                    PlayFeStartSound();
                }
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            if (m_list.pos != 0) {
                m_list.pos--;
                return;
            }
        }
        if (g_game.input.MenuDown(0))
            m_list.Next();
        else {
            return;
        }
    }
}
